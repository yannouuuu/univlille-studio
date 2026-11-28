#include "build/tectonic.h"
#include "export/zip.h"
#include "io/paths.h"
#include "latex/generate.h"
#include "latex/project.h"
#include "platform/platform.h"
#include "ui/app.h"

#include <civue/civue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_last_export(UlApp *app, const char *path, bool is_dir) {
  snprintf(app->last_export_path, sizeof(app->last_export_path), "%s", path);
  if (is_dir) {
    snprintf(app->last_export_dir, sizeof(app->last_export_dir), "%s", path);
  } else {
    ul_path_dirname(path, app->last_export_dir, sizeof(app->last_export_dir));
  }
}

void ul_export_action_zip(UlApp *app) {
  if (!app) return;
  UlValidationResult vr = ul_project_validate(&app->core.project);
  if (!vr.valid) {
    ul_app_toast(app, vr.errors[0].message, true);
    return;
  }

  char slug[128];
  const char *raw_slug = ul_str_or(app->core.project.slug, "");
  if (raw_slug[0]) snprintf(slug, sizeof(slug), "%s", raw_slug);
  else ul_slugify(app->core.project.title, slug, sizeof(slug));

  char def_name[160];
  snprintf(def_name, sizeof(def_name), "%s.zip", slug);

  char *dst = civue_file_panel_save(def_name);
  if (!dst) return;

  if (ul_project_export_zip(&app->core.project, app->core.assets_root, dst)) {
    set_last_export(app, dst, false);
    ul_app_toast(app, "Archive ZIP exportée avec succès.", false);
  } else {
    ul_app_toast(app, "Échec de l'export ZIP.", true);
  }
  free(dst);
}

void ul_export_action_dir(UlApp *app) {
  if (!app) return;
  UlValidationResult vr = ul_project_validate(&app->core.project);
  if (!vr.valid) {
    ul_app_toast(app, vr.errors[0].message, true);
    return;
  }

  char slug[128];
  const char *raw_slug = ul_str_or(app->core.project.slug, "");
  if (raw_slug[0]) snprintf(slug, sizeof(slug), "%s", raw_slug);
  else ul_slugify(app->core.project.title, slug, sizeof(slug));

  char *dst = civue_file_panel_save(slug);
  if (!dst) return;

  if (ul_project_export_dir(&app->core.project, app->core.assets_root, dst)) {
    set_last_export(app, dst, true);
    ul_app_toast(app, "Dossier LaTeX exporté avec succès.", false);
  } else {
    ul_app_toast(app, "Échec de l'export du dossier LaTeX.", true);
  }
  free(dst);
}

typedef struct {
  UlApp *app;
  UlProject project;
  char assets_root[4096];
  char dst_pdf[4096];
} PdfExportJob;

static void pdf_export_worker(void *arg) {
  PdfExportJob *job = arg;
  char tmp[4096];
  bool ok = false;
  char msg[256] = "Échec de l'export PDF.";

  if (ul_make_temp_dir("ulille-pdf-exp", tmp, sizeof(tmp))) {
    if (ul_project_stage_build_dir(&job->project, job->assets_root, tmp)) {
      UlCompileResult cr = {0};
      if (ul_compile_project_dir(tmp, false, 120000, nullptr, &cr)) {
        /* Verifier que le projet n'est pas devenu invalide entre temps */
        if (ul_project_validate(&job->project).valid &&
            ul_copy_file(cr.pdf_path, job->dst_pdf)) {
          ok = true;
          snprintf(msg, sizeof(msg), "PDF exporté avec succès.");
        } else {
          snprintf(msg, sizeof(msg), "Impossible d'écrire le fichier PDF de destination.");
        }
      } else {
        snprintf(msg, sizeof(msg), "%s", cr.summary[0] ? cr.summary : "Erreur de compilation.");
      }
      ul_compile_result_free(&cr);
    }
    ul_remove_tree(tmp);
  }

  UlApp *app = job->app;
  app->pdf_export_ok = ok;
  snprintf(app->pdf_export_msg, sizeof(app->pdf_export_msg), "%s", msg);
  snprintf(app->pdf_export_dst, sizeof(app->pdf_export_dst), "%s", job->dst_pdf);
  app->pdf_export_done = true;

  ul_project_free(&job->project);
  free(job);
  civue_window_wake();
}

void ul_export_action_pdf(UlApp *app) {
  if (!app || app->export_in_progress) return;
  UlValidationResult vr = ul_project_validate(&app->core.project);
  if (!vr.valid) {
    ul_app_toast(app, vr.errors[0].message, true);
    return;
  }

  char slug[128];
  const char *raw_slug = ul_str_or(app->core.project.slug, "");
  if (raw_slug[0]) snprintf(slug, sizeof(slug), "%s", raw_slug);
  else ul_slugify(app->core.project.title, slug, sizeof(slug));

  char def_name[160];
  snprintf(def_name, sizeof(def_name), "%s.pdf", slug);

  char *dst = civue_file_panel_save(def_name);
  if (!dst) return;

  if (app->build_status == UL_BUILD_OK && app->current_pdf_bytes &&
      app->current_pdf_len > 0 && !app->dirty_build) {
    if (ul_write_file(dst, app->current_pdf_bytes, app->current_pdf_len)) {
      set_last_export(app, dst, false);
      ul_app_toast(app, "PDF exporté avec succès.", false);
    } else {
      ul_app_toast(app, "Impossible d'écrire le fichier PDF.", true);
    }
    free(dst);
    return;
  }

  PdfExportJob *job = calloc(1, sizeof(*job));
  if (!job) {
    free(dst);
    return;
  }
  job->app = app;
  ul_project_copy(&job->project, &app->core.project);
  snprintf(job->assets_root, sizeof(job->assets_root), "%s", app->core.assets_root);
  snprintf(job->dst_pdf, sizeof(job->dst_pdf), "%s", dst);
  free(dst);

  app->export_in_progress = true;
  app->pdf_export_done = false;
  ul_app_toast(app, "Compilation du PDF en cours…", false);
  UlThread *t = ul_thread_start(pdf_export_worker, job);
  if (!t) {
    app->export_in_progress = false;
    ul_project_free(&job->project);
    free(job);
    ul_app_toast(app, "Impossible de démarrer l'export PDF.", true);
    return;
  }
  app->pdf_export_thread = t;
}

void ul_export_action_copy_latex(UlApp *app) {
  if (!app) return;
  char *tex = ul_generate_main_tex(&app->core.project);
  if (!tex) {
    ul_app_toast(app, "Impossible de générer le code LaTeX.", true);
    return;
  }
  civue_clipboard_set_text(tex, strlen(tex));
  free(tex);
  ul_app_toast(app, "Code LaTeX copié dans le presse-papiers.", false);
}

void ul_export_action_open_folder(UlApp *app) {
  if (!app || !app->last_export_dir[0]) return;
  if (!ul_open_folder(app->last_export_dir)) {
    ul_app_toast(app, "Impossible d'ouvrir le dossier.", true);
  }
}
