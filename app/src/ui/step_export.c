#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"
#include "io/paths.h"

#include <civue/dsl.h>
#include <stdio.h>

void ul_step_export_draw(civue_ui *ui, UlApp *app, [[maybe_unused]] float content_w) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;
  UlValidationResult vr = ul_project_validate(p);

  ul_section_heading(ui, d, "Exporter votre document",
                     "Générez un projet LaTeX autonome, une archive Overleaf ou le PDF final.");

  if (!vr.valid) {
    ul_alert_banner(ui, d, UL_ALERT_DANGER,
                    "Document incomplet", vr.errors[0].message);
  }

  if (ul_labeled_field(ui, app, id("exp-slug"), "Nom de base du projet",
                       "Utilisé pour le nom du dossier ou de l'archive ZIP.",
                       nullptr, &p->slug, "document-ulille")) {
    app->dirty_persist = true;
  }

  /* Resume du projet */
  div(flex, flex_col, gap(2), w(full), p(4), rounded(lg),
      bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
    text("Contenu du projet autonome", text_size(px(UL_TEXT_SM)),
         font_weight(semibold), text_color(d->fg_default));
    text("• main.tex (aucun chemin absolu, \\graphicspath{{img/}}, fontdir=fonts)\n"
         "• Styles officiels ulille-*.sty + ulille-config.sty\n"
         "• img/ (logos et fonds) & fonts/ (Marianne + Spectral)\n"
         "• Makefile, latexmkrc (compatible Overleaf), README.md, LICENSES/",
         text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
  }

  /* Actions secondaires (l'action primaire "Exporter ZIP" est dans la TopBar) */
  div(flex, flex_col, gap(2p5), w(full)) {
    if (ul_btn(ui, app, id("exp-dir"), "Exporter en dossier LaTeX",
               CIVUE_ICON(lucide, folder), UL_BTN_SECONDARY, !vr.valid)) {
      ul_export_action_dir(app);
    }

    if (ul_btn(ui, app, id("exp-pdf"),
               app->export_in_progress ? "Export PDF en cours…" : "Exporter en PDF",
               CIVUE_ICON(lucide, file_text), UL_BTN_OUTLINE,
               !vr.valid || app->compiler_missing || app->export_in_progress)) {
      ul_export_action_pdf(app);
    }

    if (ul_btn(ui, app, id("exp-copy"), "Copier le code LaTeX (main.tex)",
               CIVUE_ICON(lucide, copy), UL_BTN_OUTLINE, false)) {
      ul_export_action_copy_latex(app);
    }
  }

  if (app->last_export_path[0]) {
    div(flex, flex_col, gap(2), w(full), p(4), rounded(lg),
        bg(d->success_bg), border(1), border_color(d->success_border)) {
      text("Dernier export réussi", text_size(px(UL_TEXT_SM)),
           font_weight(semibold), text_color(d->success_fg));
      text(app->last_export_path, text_size(px(UL_TEXT_XS)),
           font_mono, text_color(d->fg_default));
      div(flex, flex_row, gap(2)) {
        if (ul_btn(ui, app, id("exp-open"), "Ouvrir le dossier",
                   CIVUE_ICON(lucide, external_link), UL_BTN_OUTLINE, false)) {
          ul_export_action_open_folder(app);
        }
      }
    }
  }
}
