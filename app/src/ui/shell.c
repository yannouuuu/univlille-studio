#include "io/persist.h"
#include "platform/platform.h"
#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"
#include "version.h"

#include <civue/dsl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void handle_keyboard_navigation(civue_ui *ui, UlApp *app) {
  if (civue_key_pressed(ui, CIVUE_KEY_ESCAPE)) {
    if (app->help_open) {
      app->help_open = false;
      return;
    }
    if (app->log_drawer_open) {
      app->log_drawer_open = false;
      return;
    }
  }

  /* Tab / Shift+Tab sur la liste des controles focusables */
  bool tab_pressed = false;
  bool shift = false;
  for (uint32_t i = 0; i < ui->input.keys.len; i++) {
    if (ui->input.keys.v[i].key == CIVUE_KEY_TAB) {
      tab_pressed = true;
      shift = (ui->input.keys.v[i].mods & CIVUE_MOD_SHIFT) != 0;
      break;
    }
  }
  if (tab_pressed && app->focus_ring_count > 0) {
    size_t cur = 0;
    bool found = false;
    for (size_t i = 0; i < app->focus_ring_count; i++) {
      if (app->focus_ring_ids[i] == ui->ring) {
        cur = i;
        found = true;
        break;
      }
    }
    if (!found) {
      ui->ring = app->focus_ring_ids[shift ? app->focus_ring_count - 1 : 0];
    } else if (shift) {
      ui->ring = app->focus_ring_ids[(cur == 0) ? (app->focus_ring_count - 1) : (cur - 1)];
    } else {
      ui->ring = app->focus_ring_ids[(cur + 1) % app->focus_ring_count];
    }
    ui->has_ring_rect = false;
    civue_request_repaint(ui);
  }
}

static void draw_help_modal(civue_ui *ui, UlApp *app) {
  if (!app->help_open) return;
  const UlDesign *d = &app->design;
  float alpha = ul_anim_ease_out_from(ui, id("help-alpha"), 0.0f, 1.0f, UL_MOTION_SLOW);

  overlay() {
    faded(alpha) {
      div(key(id("help-backdrop")), absolute, inset(0), flex, items_center, justify_center,
          bg(civue_hexa(0x00000066))) {
        civue_button_state bd = button();
        if (bd.activated) app->help_open = false;

        div(key(id("help-card")), flex, flex_col, gap(4), w(px(460)), p(6),
            rounded(xl), bg(d->bg_surface), border(1), border_color(d->border_default),
            shadow(lg)) {
          /* Consomme les clics dans la carte */
          (void)civue_interact(ui, id("help-card-box"), here(), CIVUE_SENSE_CLICK);

          div(flex, flex_row, items_center, justify_between, w(full)) {
            div(flex, flex_col, gap(0p5)) {
              text("À propos d'ULille Studio", text_size(px(UL_TEXT_LG)),
                   font_weight(semibold), text_color(d->fg_default));
              text("Version " ULILLE_STUDIO_VERSION " — " ULILLE_STUDIO_DISCLAIMER,
                   text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
            }
            if (ul_icon_btn(ui, app, id("help-close"), CIVUE_ICON(lucide, x),
                            "Fermer (Échap)", false, false)) {
              app->help_open = false;
            }
          }

          div(w(full), h(px(1)), bg(d->border_subtle)) {}

          div(flex, flex_col, gap(2)) {
            text("Parcours en 4 étapes", text_size(px(UL_TEXT_SM)),
                 font_weight(semibold), text_color(d->fg_default));
            text("1. Document : choisissez le format (rapport, lettre, compte-rendu, présentation) et la langue FR/EN.\n"
                 "2. Style : appliquez un preset ou personnalisez les 6 couleurs, la couverture, le logo et la police.\n"
                 "3. Contenu : rédigez les métadonnées, sections, participants ou diapositives.\n"
                 "4. Export : téléchargez un ZIP prêt pour Overleaf, un dossier LaTeX ou le PDF compilé.",
                 text_size(px(UL_TEXT_SM)), text_color(d->fg_muted));
          }

          div(flex, flex_col, gap(1)) {
            text("Crédits et licence", text_size(px(UL_TEXT_SM)),
                 font_weight(semibold), text_color(d->fg_default));
            text("Styles LaTeX originaux par Pierre Boulet (GPLv3). Icônes Lucide (MIT/ISC).",
                 text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
          }

          div(flex, flex_row, justify_end, w(full)) {
            if (ul_btn(ui, app, id("help-ok"), "Fermer", UINT16_MAX,
                       UL_BTN_PRIMARY, false)) {
              app->help_open = false;
            }
          }
        }
      }
    }
  }
}

static void draw_topbar(civue_ui *ui, UlApp *app) {
  const UlDesign *d = &app->design;
  UlStep step = app->core.step;

  div(flex, flex_row, items_center, justify_between, w(full), h(px(UL_TOPBAR_H)),
      px(6), bg(d->bg_canvas), border_b(1), border_color(d->border_subtle)) {
    /* Gauche : fil d'Ariane ShadCN + badge document */
    div(flex, flex_row, items_center, gap(2)) {
      text("ULille Studio", text_size(px(UL_TEXT_SM)), text_color(d->fg_muted));
      icon(lucide, chevron_right, size(3p5), text_color(d->fg_subtle));
      text(ul_step_title(step), text_size(px(UL_TEXT_LG)),
           font_weight(semibold), text_color(d->fg_default));
      div(px(2), py(0p5), rounded(md), bg(d->bg_muted),
          border(1), border_color(d->border_subtle)) {
        text(ul_doc_type_label(app->core.project.doc_type),
             text_size(px(UL_TEXT_XS)), font_weight(medium), text_color(d->fg_muted));
      }
    }

    /* Droite : action secondaire + UNIQUE action primaire de la vue */
    div(flex, flex_row, items_center, gap(2)) {
      if (step > UL_STEP_DOCUMENT) {
        if (ul_btn(ui, app, id("tb-prev"), "Précédent",
                   CIVUE_ICON(lucide, chevron_left), UL_BTN_OUTLINE, false)) {
          ul_app_set_step(app, (UlStep)(step - 1), ui);
        }
      } else {
        if (ul_btn(ui, app, id("tb-reset"), "Réinitialiser",
                   CIVUE_ICON(lucide, refresh_cw), UL_BTN_GHOST, false)) {
          ul_project_reset_content(&app->core.project,
                                   app->core.project.doc_type,
                                   app->core.project.language);
          ul_app_mark_dirty(app);
          ul_app_toast(app, "Contenu réinitialisé avec les exemples par défaut.", false);
        }
      }

      if (step < UL_STEP_EXPORT) {
        if (ul_btn(ui, app, id("tb-next"), "Continuer",
                   CIVUE_ICON(lucide, chevron_right), UL_BTN_PRIMARY, false)) {
          ul_app_set_step(app, (UlStep)(step + 1), ui);
        }
      } else {
        UlValidationResult vr = ul_project_validate(&app->core.project);
        if (ul_btn(ui, app, id("tb-export-zip"), "Exporter ZIP",
                   CIVUE_ICON(lucide, download), UL_BTN_PRIMARY, !vr.valid)) {
          ul_export_action_zip(app);
        }
      }
    }
  }
}

void ul_shell_draw(civue_ui *ui, UlApp *app) {
  /* Synchronisation non bloquante des workers build & PDFium */
  if (app->builder) {
    UlBuildSnapshot bs = ul_build_manager_poll(app->builder);
    app->build_status = bs.status;
    app->compiler_missing = (bs.status == UL_BUILD_NO_COMPILER);
    if (bs.summary[0]) {
      snprintf(app->compiler_summary, sizeof(app->compiler_summary), "%s", bs.summary);
    }
    if (bs.log) {
      free(app->compiler_log);
      app->compiler_log = bs.log;
    }
    if (bs.pdf_path[0]) {
      snprintf(app->current_pdf_path, sizeof(app->current_pdf_path), "%s", bs.pdf_path);
    }
    if (bs.pdf_updated && bs.pdf_bytes && bs.pdf_len > 0) {
      free(app->current_pdf_bytes);
      app->current_pdf_bytes = bs.pdf_bytes;
      app->current_pdf_len = bs.pdf_len;
      if (app->pdf && ul_pdf_viewer_is_available(app->pdf)) {
        ul_pdf_viewer_set_pdf(app->pdf, app->current_pdf_bytes, app->current_pdf_len,
                              app->preview_page, 1400);
      }
    } else {
      free(bs.pdf_bytes);
    }
  }
  if (app->pdf) {
    app->pdf_view = ul_pdf_viewer_poll(app->pdf, ui);
    app->pdfium_missing = !app->pdf_view.available;
    if (app->pdf_view.page_count > 0 && app->preview_page >= app->pdf_view.page_count) {
      app->preview_page = app->pdf_view.page_count - 1;
    }
  }
  if (app->export_in_progress && app->pdf_export_done) {
    if (app->pdf_export_thread) {
      ul_thread_join((UlThread *)app->pdf_export_thread);
      app->pdf_export_thread = nullptr;
    }
    app->export_in_progress = false;
    app->pdf_export_done = false;
    if (app->pdf_export_ok) {
      snprintf(app->last_export_path, sizeof(app->last_export_path), "%s", app->pdf_export_dst);
      ul_path_dirname(app->pdf_export_dst, app->last_export_dir, sizeof(app->last_export_dir));
    }
    ul_app_toast(app, app->pdf_export_msg, !app->pdf_export_ok);
  }
  if (!app->disable_persist && app->dirty_persist &&
      (ui->now - app->last_edit_time) >= 1.0) {
    ul_persist_save(&app->core);
    app->dirty_persist = false;
  }

  app->design = ul_design_of(app->core.dark_mode);
  ui->appearance = app->core.dark_mode ? CIVUE_APPEARANCE_DARK : CIVUE_APPEARANCE_LIGHT;
  ui->scrollbars = ul_scrollbar_look();

  const UlDesign *d = &app->design;
  app->focus_ring_count = 0;

  /* Transition douce d'etape : fondu + translation <= 8 px en 220 ms */
  float step_t = 1.0f;
  if (!ui->reduce_motion && app->step_changed_at > 0.0) {
    double elapsed = ui->now - app->step_changed_at;
    if (elapsed < UL_MOTION_BASE) {
      step_t = civue_cubic_bezier(0.22f, 1.0f, 0.36f, 1.0f,
                                  (float)(elapsed / UL_MOTION_BASE));
      civue_request_repaint(ui);
    }
  }
  float step_dy = (1.0f - step_t) * UL_STEP_TRANSITION_DY;

  div(size(full), flex, flex_row, bg(d->bg_frame), text_color(d->fg_default),
      text_size(px(UL_TEXT_SM)), line_height(px(20))) {
    /* 1) Sidebar dans le cadre frame */
    ul_sidebar_draw(ui, app, here());

    /* 2) Panneau principal arrondi facon ShadCN / Quarrel */
    div(flex, flex_col, flex_1, h(full), pt(2), pr(2), pb(2), overflow_hidden) {
      div(flex, flex_col, flex_1, size(full), rounded(xl), bg(d->bg_canvas),
          border(1), border_color(d->border_subtle), overflow_hidden) {
        draw_topbar(ui, app);

        div(flex, flex_row, flex_1, w(full), overflow_hidden) {
          /* Panneau central scrollable (460-520 px) */
          float pane_w = UL_CENTER_PANE_W;
          if (ui->size.x < 1040.0) pane_w = 460.0f;

          div(key(id("center-scroll")), flex, flex_col, w(px(pane_w)), h(full),
              overflow_y_scroll, border_r(1), border_color(d->border_subtle),
              bg(d->bg_canvas)) {
            float inner_w = pane_w - UL_SPACE_24 * 2.0f;
            div(flex, flex_col, gap(5), w(full), px(6), py(6),
                style(.padding[0] = civue_px(UL_SPACE_24 + step_dy))) {
              faded(step_t) {
                switch (app->core.step) {
                  case UL_STEP_DOCUMENT: ul_step_document_draw(ui, app, inner_w); break;
                  case UL_STEP_STYLE:    ul_step_style_draw(ui, app, inner_w); break;
                  case UL_STEP_CONTENT:  ul_step_content_draw(ui, app, inner_w); break;
                  case UL_STEP_EXPORT:   ul_step_export_draw(ui, app, inner_w); break;
                  default: break;
                }
              }
            }
          }

          /* Panneau apercu flexible a droite */
          div(flex, flex_col, flex_1, h(full), bg(d->bg_subtle), overflow_hidden) {
            ul_preview_draw(ui, app, here());
          }
        }
      }
    }
  }

  draw_help_modal(ui, app);
  if (app->log_drawer_open) {
    float alpha = ul_anim_ease_out_from(ui, id("log-alpha"), 0.0f, 1.0f, UL_MOTION_BASE);
    overlay() {
      faded(alpha) {
        div(key(id("log-backdrop")), absolute, inset(0), flex, items_center, justify_center,
            bg(civue_hexa(0x00000066))) {
          if (button().activated) app->log_drawer_open = false;
          div(key(id("log-card")), flex, flex_col, gap(3), w(px(680)), h(px(460)),
              p(5), rounded(xl), bg(d->bg_surface), border(1), border_color(d->border_default),
              shadow(lg)) {
            (void)civue_interact(ui, id("log-card-box"), here(), CIVUE_SENSE_CLICK);
            div(flex, flex_row, items_center, justify_between, w(full)) {
              text("Journal de compilation LaTeX", text_size(px(UL_TEXT_LG)),
                   font_weight(semibold), text_color(d->fg_default));
              if (ul_icon_btn(ui, app, id("log-close"), CIVUE_ICON(lucide, x),
                              "Fermer (Échap)", false, false)) {
                app->log_drawer_open = false;
              }
            }
            div(key(id("log-scroll")), flex, flex_col, flex_1, w(full), p(3),
                rounded(md), bg(d->bg_subtle), overflow_y_scroll) {
              text(app->compiler_log ? app->compiler_log : "Aucun journal disponible.",
                   text_size(px(UL_TEXT_XS)), font_mono, text_color(d->fg_default));
            }
            div(flex, flex_row, justify_end, gap(2), w(full)) {
              if (ul_btn(ui, app, id("log-ok"), "Fermer", UINT16_MAX,
                         UL_BTN_PRIMARY, false)) {
                app->log_drawer_open = false;
              }
            }
          }
        }
      }
    }
  }
  ul_toast_draw(ui, app);
  handle_keyboard_navigation(ui, app);
}
