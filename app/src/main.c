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
}

void ul_app_set_step(UlApp *app, UlStep step, civue_ui *ui) {
  if (!app || app->core.step == step) return;
  app->core.step = step;
  app->step_changed_at = ui ? ui->now : civue_now();
  if (ui) civue_request_repaint(ui);
}

/* Stubs Phase 4 (remplaces en Phase 6 par export_ui.c) */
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

int main(int argc, char **argv) {
  const char *snapshot_dir = nullptr;
  const char *assets_override = nullptr;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--snapshot-dir") == 0 && i + 1 < argc) {
      snapshot_dir = argv[++i];
    } else if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
      assets_override = argv[++i];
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
  } else {
    civue_window_options opts = {
      .title = ULILLE_STUDIO_NAME " — Université de Lille",
      .width = 1240.0f,
      .height = 800.0f,
      .min_width = 960.0f,
      .min_height = 640.0f,
      .app_id = "fr.univ-lille.ulille-studio",
    };
    civue_window_run(&opts, make_app, &app);
  }

  free(app.compiler_log);
  ul_studio_core_free(&app.core);
  return rc;
}
