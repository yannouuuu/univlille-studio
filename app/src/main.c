#include "build/job.h"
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

/* Stubs Phase 5 (remplaces en Phase 6 par export_ui.c) */
void ul_export_action_zip(UlApp *app) {
  ul_app_toast(app, "Export ZIP prêt (connecté à l'étape 6).", false);
}
void ul_export_action_dir(UlApp *app) {
  ul_app_toast(app, "Export dossier prêt (connecté à l'étape 6).", false);
}
void ul_export_action_pdf(UlApp *app) {
  ul_app_toast(app, "Export PDF prêt (connecté à l'étape 6).", false);
}
void ul_export_action_copy_latex(UlApp *app) {
  ul_app_toast(app, "Copie LaTeX prête (connectée à l'étape 6).", false);
}
void ul_export_action_open_folder(UlApp *app) { (void)app; }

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
    /* Force une erreur LaTeX en injectant une commande non echappee dans un test d'integration ?
       L'echappement protege normalement contre ca; on teste une erreur de compilation via un
       repertoire temporaire contenant une commande inconnue, ou via un hook sur un fichier invalide. */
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

int main(int argc, char **argv) {
  const char *snapshot_dir = nullptr;
  const char *assets_override = nullptr;
  bool build_test = false;
  bool build_error_test = false;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--snapshot-dir") == 0 && i + 1 < argc) {
      snapshot_dir = argv[++i];
    } else if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
      assets_override = argv[++i];
    } else if (strcmp(argv[i], "--build-test") == 0) {
      build_test = true;
    } else if (strcmp(argv[i], "--build-error-test") == 0) {
      build_error_test = true;
    } else if (strcmp(argv[i], "--version") == 0) {
      printf("ulille-studio %s\n", ULILLE_STUDIO_VERSION);
      return 0;
    }
  }

  UlApp app = {0};
  app.preview_fit = true;
  app.preview_zoom = 1.0f;
  ul_studio_core_init(&app.core, assets_override);

  int rc = 0;
  if (snapshot_dir) {
    rc = ul_run_snapshot_mode(&app, snapshot_dir);
  } else if (build_test) {
    rc = run_build_test(&app, false);
  } else if (build_error_test) {
    rc = run_build_test(&app, true);
  } else {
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

    ul_pdf_viewer_free(app.pdf, nullptr);
    ul_build_manager_free(app.builder);
  }

  free(app.compiler_log);
  free(app.current_pdf_bytes);
  ul_studio_core_free(&app.core);
  return rc;
}
