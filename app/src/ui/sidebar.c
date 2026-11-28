#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"
#include "version.h"

#include <civue/dsl.h>
#include <stdio.h>

static void draw_step_item(civue_ui *ui, UlApp *app, int index, bool collapsed,
                           float label_alpha, bool is_last) {
  const UlDesign *d = &app->design;
  UlStep st = (UlStep)index;
  bool active = ((int)app->core.step == index);
  bool completed = ((int)app->core.step > index);
  civue_id sid = id_at(id("sidebar-step"), (uint64_t)index);
  ul_register_focusable(app, sid);

  const char *title = ul_step_title(st);
  civue_rect row_r = {0};
  civue_response resp = {0};

  div(flex, flex_col, w(full)) {
    div(key(sid), flex, flex_row, items_center,
        style(.justify = collapsed ? CIVUE_PLACE_CENTER : CIVUE_PLACE_START),
        gap(3), w(full), h(px(40)), px(px(collapsed ? 8.0f : 12.0f)), rounded(md),
        cursor_pointer, relative) {
      row_r = here();
      civue_button_state bs = civue_button(ui, sid, row_r);
      resp = bs.response;

      float hov_t = ul_anim_ease_out(ui, id_in(sid, "hov"),
          (!active && bs.response.hovered) ? 1.0f : 0.0f, UL_MOTION_FAST);
      float act_t = ul_anim_ease_out(ui, id_in(sid, "act"),
          active ? 1.0f : 0.0f, UL_MOTION_BASE);

      if (act_t > 0.02f) {
        if (active) ul_draw_shadow_xs(ui, d, row_r, UL_RADIUS_MD);
        civue_color pill = d->dark ? d->bg_muted : d->bg_surface;
        civue_fill(ui, row_r, civue_alpha(pill, act_t), UL_RADIUS_MD);
        /* Barre d'accent verticale a gauche */
        civue_rect bar = civue_rect_xywh(row_r.x0 + 1.0, row_r.y0 + 8.0,
                                         3.0, civue_rect_h(row_r) - 16.0);
        civue_fill(ui, bar, civue_alpha(d->accent_default, act_t), UL_RADIUS_FULL);
      } else if (hov_t > 0.02f) {
        civue_fill(ui, row_r, civue_alpha(d->bg_hover, hov_t), UL_RADIUS_MD);
      }

      if (bs.ring) {
        ul_draw_focus_ring(ui, d, row_r, UL_RADIUS_MD);
      }

      /* Cercle numero / coche */
      civue_color badge_bg = active ? d->accent_default
          : (completed ? d->success_fg : d->bg_muted);
      civue_color badge_fg = (active || completed) ? d->accent_fg : d->fg_muted;

      div(flex, items_center, justify_center, size(px(22)), rounded(full), bg(badge_bg)) {
        if (completed) {
          icon(lucide, check, size(3), text_color(badge_fg));
        } else {
          char num[4];
          snprintf(num, sizeof(num), "%d", index + 1);
          text(num, text_size(px(UL_TEXT_XS)), font_weight(semibold),
               text_color(badge_fg), tabular_nums);
        }
      }

      if (!collapsed && label_alpha > 0.05f) {
        faded(label_alpha) {
          civue_color tc = active ? d->fg_default
              : (completed ? d->fg_default : d->fg_muted);
          text(title, text_size(px(UL_TEXT_SM)),
               style(.font_weight = active ? UL_WEIGHT_SEMIBOLD : UL_WEIGHT_MEDIUM),
               text_color(tc), whitespace_nowrap, truncate);
        }
      }

      if (bs.activated) {
        ul_app_set_step(app, st, ui);
      }
    }

    /* Ligne de progression verticale entre les etapes */
    if (!is_last) {
      civue_color line_c = completed ? d->accent_default : d->border_default;
      float line_x = collapsed ? 31.0f : 22.0f;
      div(w(full), h(px(12)), relative) {
        civue_rect lr = here();
        civue_rect vr = civue_rect_xywh(lr.x0 + line_x, lr.y0 + 1.0, 2.0, 10.0);
        civue_fill(ui, vr, line_c, UL_RADIUS_FULL);
      }
    }
  }

  if (collapsed && civue_tooltip(ui, id_in(sid, "tip"), &resp)) {
    ul_draw_tooltip_overlay(ui, d, row_r, title);
  }
}

void ul_sidebar_draw(civue_ui *ui, UlApp *app, civue_rect r) {
  const UlDesign *d = &app->design;
  bool collapsed = app->core.sidebar_collapsed;

  float target_w = collapsed ? UL_SIDEBAR_COLLAPSED_W : UL_SIDEBAR_EXPANDED_W;
  float anim_w = ul_anim_ease_out(ui, id("sidebar-w"), target_w, UL_MOTION_BASE);
  float label_alpha = (anim_w - UL_SIDEBAR_COLLAPSED_W) /
                      (UL_SIDEBAR_EXPANDED_W - UL_SIDEBAR_COLLAPSED_W);
  if (label_alpha < 0.0f) label_alpha = 0.0f;
  if (label_alpha > 1.0f) label_alpha = 1.0f;

  div(flex, flex_col, justify_between, w(px(anim_w)), h(full),
      bg(d->bg_subtle), border_r(1), border_color(d->border_subtle),
      px(px(collapsed ? 8.0f : 16.0f)), py(4), overflow_hidden) {

    /* Haut : Wordmark + Universite + 4 etapes */
    div(flex, flex_col, gap(4), w(full)) {
      /* Header brand + bouton collapse */
      div(flex, flex_row, items_center,
          style(.justify = collapsed ? CIVUE_PLACE_CENTER : CIVUE_PLACE_BETWEEN),
          w(full), min_h(px(36))) {
        if (!collapsed && label_alpha > 0.1f) {
          faded(label_alpha) {
            div(flex, flex_col, gap(0p5)) {
              div(flex, flex_row, items_center, gap(1p5)) {
                text("ULille", text_size(px(UL_TEXT_LG)),
                     style(.display = UL_DISPLAY_FACE_MARIANNE,
                           .font_weight = UL_WEIGHT_SEMIBOLD),
                     text_color(d->fg_default), whitespace_nowrap);
                text("Studio", text_size(px(UL_TEXT_LG)),
                     font_weight(medium),
                     text_color(d->accent_default), whitespace_nowrap);
              }
              text("outil non officiel", text_size(px(UL_TEXT_XS)),
                   text_color(d->fg_subtle), whitespace_nowrap);
            }
          }
        }

        if (ul_icon_btn(ui, app, id("sb-toggle"), CIVUE_ICON(lucide, panel_left),
                        collapsed ? "Déplier la barre latérale" : "Replier la barre latérale",
                        false, false)) {
          app->core.sidebar_collapsed = !app->core.sidebar_collapsed;
          app->dirty_persist = true;
        }
      }

      /* Selecteur d'universite compact */
      if (!collapsed && label_alpha > 0.1f) {
        const UlUniversity *u = ul_university_find(app->core.project.university_id);
        faded(label_alpha) {
          div(flex, flex_col, gap(1), w(full), px(3), py(2), rounded(md),
              bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
            text("Établissement", text_size(px(UL_TEXT_XS)), text_color(d->fg_subtle));
            text(u->name, text_size(px(UL_TEXT_SM)), font_weight(medium),
                 text_color(d->fg_default), truncate);
          }
        }
      }

      /* Separateur leger */
      div(w(full), h(px(1)), bg(d->border_subtle)) {}

      /* Etapes du parcours */
      div(flex, flex_col, w(full)) {
        if (!collapsed && label_alpha > 0.1f) {
          faded(label_alpha) {
            div(mb(2), px(1)) {
              text("PARCOURS", text_size(px(UL_TEXT_XS)), font_weight(semibold),
                   text_color(d->fg_subtle));
            }
          }
        }
        for (int i = 0; i < UL_STEP_COUNT; i++) {
          draw_step_item(ui, app, i, collapsed || label_alpha < 0.35f,
                         label_alpha, i == UL_STEP_COUNT - 1);
        }
      }
    }

    /* Footer : theme clair/sombre, aide, version */
    div(flex, flex_col, gap(2), w(full)) {
      div(w(full), h(px(1)), bg(d->border_subtle)) {}

      div(flex,
          style(.direction = collapsed ? CIVUE_COL : CIVUE_ROW,
                .justify = collapsed ? CIVUE_PLACE_CENTER : CIVUE_PLACE_BETWEEN),
          items_center, gap(2), w(full)) {
        div(flex,
            style(.direction = collapsed ? CIVUE_COL : CIVUE_ROW),
            items_center, gap(1)) {
          civue_icon theme_ic = app->core.dark_mode
              ? CIVUE_ICON(lucide, sun)
              : CIVUE_ICON(lucide, moon);
          if (ul_icon_btn(ui, app, id("sb-theme"), theme_ic,
                          app->core.dark_mode ? "Passer en thème clair" : "Passer en thème sombre",
                          false, false)) {
            app->core.dark_mode = !app->core.dark_mode;
            app->dirty_persist = true;
          }
          if (ul_icon_btn(ui, app, id("sb-help"), CIVUE_ICON(lucide, circle_question_mark),
                          "Aide et raccourcis", app->help_open, false)) {
            app->help_open = !app->help_open;
          }
        }

        if (!collapsed && label_alpha > 0.2f) {
          faded(label_alpha) {
            text("v" ULILLE_STUDIO_VERSION, text_size(px(UL_TEXT_XS)),
                 text_color(d->fg_subtle), tabular_nums);
          }
        }
      }
    }
  }
  (void)r;
}
