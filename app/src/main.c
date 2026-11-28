#include "build/job.h"
#include "build/tectonic.h"
#include "export/zip.h"
#include "io/persist.h"
#include "latex/generate.h"
#include "latex/project.h"
#include "miniz.h"
#include "platform/platform.h"
#include "preview/pdfium.h"
#include "ui/app.h"
#include "ui/design.h"
#include "ui/snapshot.h"
#include "version.h"

#include <civue/civue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ul_app_toast(UlApp *app, const char *msg, bool is_error) {
  if (!app || !msg) return;
  snprintf(app->toast.message, sizeof(app->toast.message), "%s", msg);
  app->toast.is_error = is_error;
  app->toast.visible = true;
  app->toast.shown_at = civue_now();
  app->toast.duration_s = is_error ? 4.0f : 3.0f;
}

void ul_app_mark_dirty(UlApp *app) {
  if (!app) return;
  app->revision++;
  app->dirty_build = true;
  app->dirty_persist = true;
  app->last_edit_time = civue_now();
  if (app->builder) {
    ul_build_manager_request(app->builder, &app->core.project, app->revision, false);
  }
}

void ul_app_set_step(UlApp *app, UlStep step, civue_ui *ui) {
  if (!app || app->core.step == step) return;
  app->core.step = step;
  app->step_changed_at = ui ? ui->now : civue_now();
  if (ui) civue_request_repaint(ui);
}

static void app_frame(void *ctx, civue_ui *ui) {
  UlApp *app = ctx;
  ul_shell_draw(ui, app);
}

static civue_color app_bg(void *ctx) {
  UlApp *app = ctx;
  return ul_design_of(app->core.dark_mode).bg_canvas;
}

static civue_app make_app(civue_ui *ui, void *arg) {
  UlApp *app = arg;
  ul_design_register_fonts(ui, app->core.assets_root);
  return (civue_app){app, app_frame, app_bg};
}

static int run_build_test(UlApp *app, bool test_error) {
  civue_gfx *gfx = civue_gfx_new(nullptr);
  civue_ui *ui = civue_ui_new(gfx, 2.0f);
  if (!ui) {
    if (gfx) civue_gfx_free(gfx);
    return 1;
  }
  ui->reduce_motion = true;
  ul_design_register_fonts(ui, app->core.assets_root);

  app->builder = ul_build_manager_new(app->core.assets_root);
  app->pdf = ul_pdf_viewer_new();

  if (test_error) {
    char tmp[4096];
    if (!ul_make_temp_dir("ulille-errtest", tmp, sizeof(tmp))) return 1;
    const char *bad_tex = "\\documentclass{article}\\begin{document}\\commandeInexistanteTest\\end{document}\n";
    char main_tex[4096];
    ul_path_join(main_tex, sizeof(main_tex), tmp, "main.tex");
    ul_write_file(main_tex, bad_tex, strlen(bad_tex));
    UlCompileResult cr = {0};
    bool ok = ul_compile_project_dir(tmp, false, 60000, nullptr, &cr);
    ul_remove_tree(tmp);
    printf("build-error-test: ok=%d summary=\"%s\" log_len=%zu\n",
           ok ? 1 : 0, cr.summary, cr.log ? strlen(cr.log) : 0);
    int rc = (!ok && cr.log && cr.log[0] != '\0') ? 0 : 1;
    ul_compile_result_free(&cr);
    ul_pdf_viewer_free(app->pdf, gfx);
    ul_build_manager_free(app->builder);
    app->pdf = nullptr;
    app->builder = nullptr;
    civue_ui_free(ui);
    if (gfx) civue_gfx_free(gfx);
    return rc;
  }

  app->revision++;
  ul_build_manager_request(app->builder, &app->core.project, app->revision, true);

  uint64_t t0 = ul_now_ms();
  int frames = 0;
  bool done = false;
  while (ul_now_ms() - t0 < 60000) {
    civue_input in = {0};
    civue_begin_frame(ui, civue_v2(1240.0, 800.0), 2.0f, &in);
    ul_shell_draw(ui, app);
    (void)civue_end_frame(ui);
    frames++;
    if (app->build_status == UL_BUILD_OK &&
        (!app->pdf_view.available || (app->pdf_view.has_document && app->pdf_view.current_tex != 0))) {
      done = true;
      break;
    }
    if (app->build_status == UL_BUILD_ERROR || app->build_status == UL_BUILD_NO_COMPILER) {
      break;
    }
    ul_sleep_ms(16);
  }

  printf("build-test: done=%d frames=%d status=%d pages=%d tex=%llu alloc=%u freed=%u\n",
         done ? 1 : 0, frames, (int)app->build_status, app->pdf_view.page_count,
         (unsigned long long)app->pdf_view.current_tex,
         app->pdf_view.textures_allocated, app->pdf_view.textures_freed);

  const char *shot_path = getenv("ULILLE_BUILD_SHOT");
  if (done && shot_path && shot_path[0]) {
    civue_input in = {0};
    civue_begin_frame(ui, civue_v2(1240.0, 800.0), 2.0f, &in);
    ul_shell_draw(ui, app);
    (void)civue_end_frame(ui);
    const civue_draw_list *dl = civue_frame_list(ui);
    civue_bytes rgba = {0};
    if (civue_gfx_snapshot(ui->gfx, dl, 2480, 1600,
                           ul_design_of(app->core.dark_mode).bg_canvas, &rgba)) {
      for (size_t i = 0; i + 3 < rgba.len; i += 4) {
        uint8_t a = rgba.v[i + 3];
        if (a > 0 && a < 255) {
          rgba.v[i + 0] = (uint8_t)(((uint32_t)rgba.v[i + 0] * 255u + a / 2u) / a);
          rgba.v[i + 1] = (uint8_t)(((uint32_t)rgba.v[i + 1] * 255u + a / 2u) / a);
          rgba.v[i + 2] = (uint8_t)(((uint32_t)rgba.v[i + 2] * 255u + a / 2u) / a);
        }
      }
      size_t plen = 0;
      void *png = tdefl_write_image_to_png_file_in_memory(rgba.v, 2480, 1600, 4, &plen);
      if (png) {
        ul_write_file(shot_path, png, plen);
        mz_free(png);
      }
      free(rgba.v);
    }
  }

  ul_pdf_viewer_free(app->pdf, gfx);
  app->pdf = nullptr;
  ul_build_manager_free(app->builder);
  app->builder = nullptr;
  civue_ui_free(ui);
  if (gfx) civue_gfx_free(gfx);
  return done ? 0 : 1;
}

static bool extract_zip_for_test(const char *zip_path, const char *dst_dir) {
  mz_zip_archive zip;
  memset(&zip, 0, sizeof(zip));
  if (!mz_zip_reader_init_file(&zip, zip_path, 0)) return false;
  mz_uint n = mz_zip_reader_get_num_files(&zip);
  bool ok = true;
  for (mz_uint i = 0; i < n; i++) {
    mz_zip_archive_file_stat st;
    if (!mz_zip_reader_file_stat(&zip, i, &st)) { ok = false; break; }
    if (mz_zip_reader_is_file_a_directory(&zip, i)) continue;
    char out_path[4096], dir[4096];
    if (!ul_path_join(out_path, sizeof(out_path), dst_dir, st.m_filename)) { ok = false; break; }
    if (ul_path_dirname(out_path, dir, sizeof(dir))) ul_mkdir_p(dir);
    if (!mz_zip_reader_extract_to_file(&zip, i, out_path, 0)) { ok = false; break; }
  }
  mz_zip_reader_end(&zip);
  return ok;
}

static int run_export_test(UlApp *app) {
  char tmp[4096];
  if (!ul_make_temp_dir("ulille-exptest", tmp, sizeof(tmp))) return 1;
  int rc = 0;

  char exp_dir[4096], zip_path[4096], unzip_dir[4096], persist_path[4096];
  ul_path_join(exp_dir, sizeof(exp_dir), tmp, "projet-dossier");
  ul_path_join(zip_path, sizeof(zip_path), tmp, "projet-archive.zip");
  ul_path_join(unzip_dir, sizeof(unzip_dir), tmp, "projet-unzip");
  ul_path_join(persist_path, sizeof(persist_path), tmp, "last-project.json");

  /* 1) Export dossier + export ZIP */
  if (!ul_project_export_dir(&app->core.project, app->core.assets_root, exp_dir) ||
      !ul_project_export_zip(&app->core.project, app->core.assets_root, zip_path) ||
      !extract_zip_for_test(zip_path, unzip_dir)) {
    fprintf(stderr, "export-test: export dir/zip failed\n");
    rc = 1;
  }

  /* 2) Recompilation Tectonic & LuaLaTeX du ZIP extrait */
  if (rc == 0) {
    UlCompilerInfo tec = ul_detect_tectonic_only();
    if (tec.kind == UL_COMPILER_TECTONIC) {
      UlCompileResult cr = {0};
      if (!ul_compile_project_dir(unzip_dir, false, 120000, nullptr, &cr)) {
        fprintf(stderr, "export-test: tectonic recompile failed: %s\n", cr.summary);
        rc = 1;
      } else {
        char pdf_copy[4096];
        ul_path_join(pdf_copy, sizeof(pdf_copy), tmp, "exported.pdf");
        if (!ul_copy_file(cr.pdf_path, pdf_copy) || !ul_file_exists(pdf_copy)) rc = 1;
        printf("export-test: tectonic=PASS pdf=%s\n", pdf_copy);
      }
      ul_compile_result_free(&cr);
    } else {
      printf("export-test: tectonic=SKIPPED\n");
    }

    UlCompilerInfo lua = ul_detect_lualatex_only();
    if (rc == 0 && lua.kind == UL_COMPILER_LUALATEX) {
      UlCompileResult cr = {0};
      if (!ul_compile_project_dir(exp_dir, true, 120000, nullptr, &cr)) {
        fprintf(stderr, "export-test: lualatex recompile failed: %s\n", cr.summary);
        rc = 1;
      } else {
        printf("export-test: lualatex=PASS\n");
      }
      ul_compile_result_free(&cr);
    } else if (rc == 0) {
      printf("export-test: lualatex=SKIPPED\n");
    }
  }

  /* 3) Persistance JSON */
  if (rc == 0) {
    app->core.dark_mode = true;
    app->core.sidebar_collapsed = true;
    ul_str_set(&app->core.project.title, "Rapport Persisté été ✓");
    if (!ul_persist_save_to(&app->core, persist_path)) {
      rc = 1;
    } else {
      UlStudioCore loaded = {0};
      ul_studio_core_init(&loaded, app->core.assets_root);
      if (!ul_persist_load_from(&loaded, persist_path) ||
          !loaded.dark_mode || !loaded.sidebar_collapsed ||
          strcmp(loaded.project.title, "Rapport Persisté été ✓") != 0) {
        fprintf(stderr, "export-test: persistence roundtrip failed\n");
        rc = 1;
      } else {
        printf("export-test: persist=PASS\n");
      }
      ul_studio_core_free(&loaded);
    }
  }

  /* 4) Generation LaTeX non vide sans chemins absolus */
  if (rc == 0) {
    char *tex = ul_generate_main_tex(&app->core.project);
    if (!tex || strlen(tex) < 100 || strstr(tex, "/Users/") != nullptr) {
      rc = 1;
    }
    free(tex);
  }

  ul_remove_tree(tmp);
  return rc;
}

int main(int argc, char **argv) {
  const char *snapshot_dir = nullptr;
  const char *assets_override = nullptr;
  bool build_test = false;
  bool build_error_test = false;
  bool export_test = false;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--snapshot-dir") == 0 && i + 1 < argc) {
      snapshot_dir = argv[++i];
    } else if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
      assets_override = argv[++i];
    } else if (strcmp(argv[i], "--build-test") == 0) {
      build_test = true;
    } else if (strcmp(argv[i], "--build-error-test") == 0) {
      build_error_test = true;
    } else if (strcmp(argv[i], "--export-test") == 0) {
      export_test = true;
    } else if (strcmp(argv[i], "--version") == 0) {
      printf("ulille-studio %s\n", ULILLE_STUDIO_VERSION);
      return 0;
    }
  }

  UlApp app = {0};
  app.preview_fit = true;
  app.preview_zoom = 1.0f;
  app.disable_persist = (snapshot_dir || build_test || build_error_test || export_test);
  ul_studio_core_init(&app.core, assets_override);

  int rc = 0;
  if (snapshot_dir) {
    rc = ul_run_snapshot_mode(&app, snapshot_dir);
  } else if (build_test) {
    rc = run_build_test(&app, false);
  } else if (build_error_test) {
    rc = run_build_test(&app, true);
  } else if (export_test) {
    rc = run_export_test(&app);
  } else {
    ul_persist_load(&app.core);
    app.builder = ul_build_manager_new(app.core.assets_root);
    app.pdf = ul_pdf_viewer_new();
    app.revision = 1;
    if (app.builder) {
      ul_build_manager_request(app.builder, &app.core.project, app.revision, true);
    }

    civue_window_options opts = {
      .title = ULILLE_STUDIO_NAME " — Université de Lille",
      .width = 1240.0f,
      .height = 800.0f,
      .min_width = 960.0f,
      .min_height = 640.0f,
      .app_id = "fr.univ-lille.ulille-studio",
    };
    civue_window_run(&opts, make_app, &app);

    if (app.pdf_export_thread) {
      ul_thread_join((UlThread *)app.pdf_export_thread);
      app.pdf_export_thread = nullptr;
    }
    ul_persist_save(&app.core);
    ul_pdf_viewer_free(app.pdf, nullptr);
    ul_build_manager_free(app.builder);
  }

  free(app.compiler_log);
  free(app.current_pdf_bytes);
  ul_studio_core_free(&app.core);
  return rc;
}
