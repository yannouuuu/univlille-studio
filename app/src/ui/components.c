#include "ui/components.h"
#include "theme.h"

#include <civue/dsl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ul_register_focusable(UlApp *app, civue_id id) {
  if (!app || id == 0) return;
  if (app->focus_ring_count < 128) {
    app->focus_ring_ids[app->focus_ring_count++] = id;
  }
}

void ul_draw_tooltip_overlay(civue_ui *ui, const UlDesign *d, civue_rect anchor,
                             const char *tip_text) {
  if (!tip_text || !tip_text[0]) return;
  civue_text_style st = ul_ts(UL_TEXT_XS, UL_WEIGHT_MEDIUM);
  const civue_text_block *b = civue_layout(ui, tip_text, st, 260.0f);
  float w = b->width + 16.0f;
  float h = b->height + 10.0f;
  civue_tooltip_place pl = civue_tooltip_at(ui, anchor, civue_v2(w, h), CIVUE_TOOLTIP_BELOW, 6.0f);

  overlay() {
    ul_draw_shadow_sm(ui, d, pl.rect, UL_RADIUS_SM);
    civue_fill_stroke(ui, pl.rect,
                      d->dark ? d->bg_muted : d->brand_bleu_horizon,
                      d->border_default, 1.0f, UL_RADIUS_SM);
    civue_draw_text(ui, b, civue_v2(pl.rect.x0 + 8.0, pl.rect.y0 + 5.0),
                    d->brand_beige_serein);
  }
}

bool ul_btn(civue_ui *ui, UlApp *app, civue_id id, const char *lbl,
            civue_icon icon_id, UlBtnVariant variant, bool disabled) {
  const UlDesign *d = &app->design;
  if (!disabled) ul_register_focusable(app, id);

  bool activated = false;
  civue_text_style st = ul_ts(UL_TEXT_SM, UL_WEIGHT_MEDIUM);
  const civue_text_block *tb = civue_layout(ui, lbl, st, 0.0f);
  float icon_w = (icon_id != UINT16_MAX) ? 16.0f + UL_SPACE_8 : 0.0f;
  float min_w = tb->width + icon_w + UL_SPACE_16 * 2.0f;

  div(key(id), flex, flex_row, items_center, justify_center, gap(2),
      h(px(36)), min_w(px(min_w)), px(4), rounded(lg),
      style(.cursor = disabled ? CIVUE_CURSOR_DEFAULT : CIVUE_CURSOR_POINTER,
            .has_cursor = true)) {
    civue_rect r = here();
    civue_button_state bs = disabled
        ? (civue_button_state){0}
        : civue_button(ui, id, r);

    float hover_t = ul_anim_ease_out(ui, id_in(id, "hov"),
        (!disabled && bs.response.hovered) ? 1.0f : 0.0f, UL_MOTION_FAST);
    float press_t = ul_anim_ease_out(ui, id_in(id, "prs"),
        (!disabled && bs.held) ? 1.0f : 0.0f, UL_MOTION_PRESS);

    civue_color bg_base = d->bg_surface;
    civue_color bg_hov = d->bg_subtle;
    civue_color bg_act = d->bg_muted;
    civue_color fg = d->fg_default;
    civue_color border = d->border_default;
    bool has_border = false;

    if (variant == UL_BTN_PRIMARY) {
      bg_base = d->accent_default;
      bg_hov = d->accent_hover;
      bg_act = d->accent_active;
      fg = d->accent_fg;
    } else if (variant == UL_BTN_SECONDARY) {
      bg_base = d->bg_subtle;
      bg_hov = d->bg_muted;
      bg_act = d->border_default;
      fg = d->fg_default;
    } else if (variant == UL_BTN_OUTLINE) {
      bg_base = d->bg_surface;
      bg_hov = d->bg_subtle;
      bg_act = d->bg_muted;
      fg = d->fg_default;
      has_border = true;
    } else if (variant == UL_BTN_GHOST) {
      bg_base = CIVUE_CLEAR;
      bg_hov = d->bg_hover;
      bg_act = d->bg_muted;
      fg = d->fg_muted;
    } else if (variant == UL_BTN_DANGER) {
      bg_base = d->danger_solid;
      bg_hov = ul_mix_color(d->danger_solid, CIVUE_BLACK, 0.12f);
      bg_act = ul_mix_color(d->danger_solid, CIVUE_BLACK, 0.22f);
      fg = d->accent_fg;
    }

    civue_color bg = ul_mix_color(bg_base, bg_hov, hover_t);
    bg = ul_mix_color(bg, bg_act, press_t);

    if (disabled) {
      bg = (variant == UL_BTN_GHOST) ? CIVUE_CLEAR : d->bg_subtle;
      fg = d->fg_subtle;
      border = d->border_subtle;
    }

    if (variant == UL_BTN_PRIMARY && !disabled) {
      ul_draw_shadow_xs(ui, d, r, UL_RADIUS_LG);
    }
    if (has_border) {
      civue_fill_stroke(ui, r, bg, border, 1.0f, UL_RADIUS_LG);
    } else {
      civue_fill(ui, r, bg, UL_RADIUS_LG);
    }
    if (!disabled && bs.ring) {
      ul_draw_focus_ring(ui, d, r, UL_RADIUS_LG);
    }

    if (icon_id != UINT16_MAX) {
      icon_of(icon_id, size(4), text_color(fg));
    }
    text(lbl, text_size(px(UL_TEXT_SM)), font_weight(medium), text_color(fg),
         whitespace_nowrap);
    activated = bs.activated;
  }
  return activated;
}

bool ul_icon_btn(civue_ui *ui, UlApp *app, civue_id id, civue_icon icon_id,
                 const char *tooltip_label, bool active, bool disabled) {
  const UlDesign *d = &app->design;
  if (!disabled) ul_register_focusable(app, id);

  bool activated = false;
  civue_rect r_out = {0};
  civue_response resp = {0};

  div(key(id), flex, items_center, justify_center, size(8), rounded(md),
      style(.cursor = disabled ? CIVUE_CURSOR_DEFAULT : CIVUE_CURSOR_POINTER,
            .has_cursor = true)) {
    r_out = here();
    civue_button_state bs = disabled
        ? (civue_button_state){0}
        : civue_button(ui, id, r_out);
    resp = bs.response;

    float hover_t = ul_anim_ease_out(ui, id_in(id, "hov"),
        (!disabled && bs.response.hovered) ? 1.0f : 0.0f, UL_MOTION_FAST);
    float press_t = ul_anim_ease_out(ui, id_in(id, "prs"),
        (!disabled && bs.held) ? 1.0f : 0.0f, UL_MOTION_PRESS);

    civue_color bg_base = active ? civue_alpha(d->brand_indigo, 0.14f) : CIVUE_CLEAR;
    civue_color bg = ul_mix_color(bg_base, d->bg_hover, hover_t);
    bg = ul_mix_color(bg, d->bg_muted, press_t);

    civue_color fg = disabled ? d->fg_subtle
        : (active ? d->brand_indigo : d->fg_muted);

    civue_fill(ui, r_out, bg, UL_RADIUS_MD);
    if (!disabled && bs.ring) {
      ul_draw_focus_ring(ui, d, r_out, UL_RADIUS_MD);
    }
    icon_of(icon_id, size(4), text_color(fg));
    activated = bs.activated;
  }

  if (tooltip_label && tooltip_label[0] && civue_tooltip(ui, id_in(id, "tip"), &resp)) {
    ul_draw_tooltip_overlay(ui, d, r_out, tooltip_label);
  }
  return activated;
}

void ul_section_heading(civue_ui *ui, const UlDesign *d, const char *title,
                        const char *subtitle) {
  div(flex, flex_col, gap(1), mb(1)) {
    text(title, text_size(px(UL_TEXT_LG)), font_weight(semibold),
         text_color(d->fg_default));
    if (subtitle && subtitle[0]) {
      text(subtitle, text_size(px(UL_TEXT_SM)), text_color(d->fg_muted));
    }
  }
}

bool ul_labeled_field(civue_ui *ui, UlApp *app, civue_id id, const char *lbl,
                      const char *help, const char *error, char **value,
                      const char *placeholder) {
  const UlDesign *d = &app->design;
  ul_register_focusable(app, id);
  bool changed = false;
  bool has_err = (error && error[0]);

  div(flex, flex_col, gap(1p5), w(full)) {
    text(lbl, text_size(px(UL_TEXT_SM)), font_weight(medium),
         text_color(d->fg_default));
    div(key(id), w(full), h(px(36))) {
      civue_rect r = here();
      civue_field_response fr = civue_text_field(
          ui, id, r, value, placeholder ? placeholder : "",
          ul_ts(UL_TEXT_SM, UL_WEIGHT_REGULAR), ul_field_look(d, has_err));
      if (fr.focused || ui->ring == id) {
        ul_draw_focus_ring(ui, d, r, UL_RADIUS_MD);
      }
      changed = fr.changed;
    }
    if (has_err) {
      text(error, text_size(px(UL_TEXT_XS)), text_color(d->danger_fg));
    } else if (help && help[0]) {
      text(help, text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
    }
  }
  return changed;
}

bool ul_labeled_textarea(civue_ui *ui, UlApp *app, civue_id id, const char *lbl,
                         const char *help, const char *error, char **value,
                         const char *placeholder, float min_height) {
  const UlDesign *d = &app->design;
  ul_register_focusable(app, id);
  bool changed = false;
  bool has_err = (error && error[0]);
  civue_text_style st = ul_ts(UL_TEXT_SM, UL_WEIGHT_REGULAR);
  float h_px = min_height > 64.0f ? min_height : 88.0f;

  div(flex, flex_col, gap(1p5), w(full)) {
    text(lbl, text_size(px(UL_TEXT_SM)), font_weight(medium),
         text_color(d->fg_default));
    div(key(id), w(full), h(px(h_px))) {
      civue_rect r = here();
      civue_field_response fr = civue_text_area(
          ui, id, r, value, placeholder ? placeholder : "", st,
          ul_field_look(d, has_err));
      if (fr.focused || ui->ring == id) {
        ul_draw_focus_ring(ui, d, r, UL_RADIUS_MD);
      }
      changed = fr.changed;
    }
    if (has_err) {
      text(error, text_size(px(UL_TEXT_XS)), text_color(d->danger_fg));
    } else if (help && help[0]) {
      text(help, text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
    }
  }
  return changed;
}

int ul_segmented(civue_ui *ui, UlApp *app, civue_id id,
                 const char *const *labels, size_t count, int selected) {
  const UlDesign *d = &app->design;
  int next = selected;

  div(key(id), flex, flex_row, w(full), p(1), gap(1), rounded(lg), bg(d->bg_subtle)) {
    for (size_t i = 0; i < count; i++) {
      civue_id cid = id_at(id, (uint64_t)i);
      ul_register_focusable(app, cid);
      bool is_sel = ((int)i == selected);

      div(key(cid), flex, flex_1, items_center, justify_center, h(px(30)),
          px(3), rounded(md), cursor_pointer) {
        civue_rect r = here();
        civue_button_state bs = civue_button(ui, cid, r);
        float active_t = ul_anim_ease_out(ui, id_in(cid, "sel"),
            is_sel ? 1.0f : 0.0f, UL_MOTION_FAST);
        float hov_t = ul_anim_ease_out(ui, id_in(cid, "hov"),
            (!is_sel && bs.response.hovered) ? 1.0f : 0.0f, UL_MOTION_FAST);

        if (active_t > 0.02f) {
          if (is_sel) ul_draw_shadow_xs(ui, d, r, UL_RADIUS_SM);
          civue_fill(ui, r, civue_alpha(d->bg_surface, active_t), UL_RADIUS_SM);
        } else if (hov_t > 0.02f) {
          civue_fill(ui, r, civue_alpha(d->bg_hover, hov_t), UL_RADIUS_SM);
        }
        if (bs.ring) {
          ul_draw_focus_ring(ui, d, r, UL_RADIUS_SM);
        }

        civue_color tc = is_sel ? d->fg_default : d->fg_muted;
        text(labels[i], text_size(px(UL_TEXT_SM)),
             style(.font_weight = is_sel ? UL_WEIGHT_SEMIBOLD : UL_WEIGHT_MEDIUM),
             text_color(tc), whitespace_nowrap, truncate);

        if (bs.activated) {
          next = (int)i;
        }
      }
    }
  }
  return next;
}

bool ul_toggle_row(civue_ui *ui, UlApp *app, civue_id id, const char *lbl,
                   const char *help, bool *value) {
  const UlDesign *d = &app->design;
  ul_register_focusable(app, id);
  bool changed = false;

  div(key(id), flex, flex_row, items_center, justify_between, gap(3),
      w(full), py(2), px(3), rounded(md), bg(d->bg_surface),
      border(1), border_color(d->border_subtle), cursor_pointer) {
    civue_rect row_r = here();
    civue_toggle_state ts = toggle(*value);
    if (ts.button.ring) {
      ul_draw_focus_ring(ui, d, row_r, UL_RADIUS_MD);
    }

    div(flex, flex_col, flex_1, gap(0p5)) {
      text(lbl, text_size(px(UL_TEXT_SM)), font_weight(medium),
           text_color(d->fg_default));
      if (help && help[0]) {
        text(help, text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
      }
    }

    /* Switch ShadCN / Quarrel : piste 32x18 px, curseur 16 px sur 300 ms */
    float t = ul_anim_ease_out(ui, id_in(id, "knob"), ts.on ? 1.0f : 0.0f, 0.30f);
    civue_color track = ul_mix_color(d->bg_muted, d->brand_indigo, t);
    div(w(px(32)), h(px(18)), rounded(full), bg(track), relative) {
      civue_rect tr = here();
      float knob_d = 14.0f;
      float kx = (float)tr.x0 + 2.0f + t * ((float)civue_rect_w(tr) - knob_d - 4.0f);
      float ky = (float)tr.y0 + 2.0f;
      civue_rect kr = civue_rect_xywh(kx, ky, knob_d, knob_d);
      ul_draw_shadow_xs(ui, d, kr, UL_RADIUS_FULL);
      civue_fill(ui, kr, d->brand_white, UL_RADIUS_FULL);
    }

    if (ts.changed) {
      *value = ts.on;
      changed = true;
    }
  }
  return changed;
}

typedef struct {
  char *draft;
  char synced[8];
} ColorDraft;

static void drop_color_draft(void *ptr) {
  ColorDraft *dptr = ptr;
  if (dptr) free(dptr->draft);
}

bool ul_color_picker(civue_ui *ui, UlApp *app, civue_id id, const char *lbl,
                     char hex_buf[8]) {
  const UlDesign *d = &app->design;
  bool changed = false;

  ColorDraft *cd = civue_memory(ui, id_in(id, "mem"), sizeof(ColorDraft), drop_color_draft);
  if (!cd->draft || strcmp(cd->synced, hex_buf) != 0) {
    free(cd->draft);
    cd->draft = strdup(hex_buf);
    snprintf(cd->synced, sizeof(cd->synced), "%s", hex_buf);
  }

  static const uint32_t SWATCHES[] = {
    0x000037, 0x5862ED, 0xFC535C, 0xFAF0E1,
    0xFFFFFF, 0x000000, 0xFFD24B, 0x63656A,
  };

  bool valid = ul_hex_is_valid(cd->draft);
  civue_color swatch_c = ul_color_from_hex_str(hex_buf, d->accent_default);

  div(flex, flex_col, gap(1p5), w(full), p(3), rounded(lg), bg(d->bg_surface),
      border(1), border_color(d->border_subtle)) {
    div(flex, flex_row, items_center, justify_between, gap(3), w(full)) {
      div(flex, flex_row, items_center, gap(2)) {
        div(size(px(22)), rounded(sm), bg(swatch_c),
            border(1), border_color(d->border_default)) {}
        text(lbl, text_size(px(UL_TEXT_SM)), font_weight(medium),
             text_color(d->fg_default));
      }

      div(key(id), w(px(108)), h(px(32))) {
        civue_rect fr_r = here();
        civue_field_response fr = civue_text_field(
            ui, id, fr_r, &cd->draft, "#000037",
            ul_ts_mono(UL_TEXT_XS), ul_field_look(d, !valid));
        if (fr.focused || ui->ring == id) {
          ul_draw_focus_ring(ui, d, fr_r, UL_RADIUS_MD);
        }
        if (fr.changed && cd->draft) {
          char norm[8];
          if (ul_hex_normalize(cd->draft, norm)) {
            snprintf(hex_buf, 8, "%s", norm);
            snprintf(cd->synced, sizeof(cd->synced), "%s", norm);
            changed = true;
          }
        }
      }
    }

    div(flex, flex_row, items_center, gap(1p5), w(full)) {
      for (size_t i = 0; i < sizeof(SWATCHES) / sizeof(SWATCHES[0]); i++) {
        civue_id sid = id_at(id_in(id, "sw"), (uint64_t)i);
        civue_color sc = civue_hex(SWATCHES[i]);
        char sw_hex[8];
        snprintf(sw_hex, sizeof(sw_hex), "#%06X", SWATCHES[i]);
        bool is_cur = (strcmp(hex_buf, sw_hex) == 0);

        div(key(sid), size(px(20)), rounded(full), bg(sc),
            border(is_cur ? 2.0f : 1.0f),
            border_color(is_cur ? d->border_focus : d->border_default),
            cursor_pointer) {
          civue_button_state bs = button();
          if (bs.ring) ul_draw_focus_ring(ui, d, here(), UL_RADIUS_FULL);
          if (bs.activated) {
            snprintf(hex_buf, 8, "%s", sw_hex);
            free(cd->draft);
            cd->draft = strdup(sw_hex);
            snprintf(cd->synced, sizeof(cd->synced), "%s", sw_hex);
            changed = true;
          }
        }
      }
    }
  }
  return changed;
}

void ul_alert_banner(civue_ui *ui, const UlDesign *d, UlAlertKind kind,
                     const char *title, const char *body) {
  civue_color bg = d->info_bg;
  civue_color brd = d->info_border;
  civue_color fg = d->info_fg;
  civue_icon ic = CIVUE_ICON(lucide, info);

  if (kind == UL_ALERT_SUCCESS) {
    bg = d->success_bg; brd = d->success_border; fg = d->success_fg;
    ic = CIVUE_ICON(lucide, check);
  } else if (kind == UL_ALERT_WARNING) {
    bg = d->warning_bg; brd = d->warning_border; fg = d->warning_fg;
    ic = CIVUE_ICON(lucide, triangle_exclamation_point);
  } else if (kind == UL_ALERT_DANGER) {
    bg = d->danger_bg; brd = d->danger_border; fg = d->danger_fg;
    ic = CIVUE_ICON(lucide, triangle_exclamation_point);
  }

  div(flex, flex_row, items_start, gap(2p5), w(full), p(3), rounded(lg),
      bg(bg), border(1), border_color(brd)) {
    div(pt(0p5)) {
      icon_of(ic, size(4), text_color(fg));
    }
    div(flex, flex_col, flex_1, gap(0p5)) {
      if (title && title[0]) {
        text(title, text_size(px(UL_TEXT_SM)), font_weight(semibold), text_color(fg));
      }
      if (body && body[0]) {
        text(body, text_size(px(UL_TEXT_XS)), text_color(d->fg_default));
      }
    }
  }
}

void ul_toast_draw(civue_ui *ui, UlApp *app) {
  const UlDesign *d = &app->design;
  UlToast *t = &app->toast;
  if (!t->visible) return;

  double elapsed = ui->now - t->shown_at;
  float total = t->duration_s > 0.5f ? t->duration_s : 3.2f;
  if (elapsed >= (double)(total + UL_MOTION_FAST)) {
    t->visible = false;
    return;
  }

  float alpha = 1.0f;
  float dy = 0.0f;
  if (!ui->reduce_motion) {
    if (elapsed < UL_MOTION_BASE) {
      float p = civue_cubic_bezier(0.22f, 1.0f, 0.36f, 1.0f,
                                   (float)(elapsed / UL_MOTION_BASE));
      alpha = p;
      dy = (1.0f - p) * 8.0f;
    } else if (elapsed > total) {
      float p = (float)((elapsed - total) / UL_MOTION_FAST);
      if (p > 1.0f) p = 1.0f;
      alpha = 1.0f - p;
    }
    civue_request_repaint(ui);
  }

  civue_color bg = t->is_error ? d->danger_bg : d->bg_surface;
  civue_color brd = t->is_error ? d->danger_border : d->border_default;
  civue_color fg = t->is_error ? d->danger_fg : d->success_fg;
  civue_icon ic = t->is_error ? CIVUE_ICON(lucide, triangle_exclamation_point)
                              : CIVUE_ICON(lucide, check);

  overlay() {
    faded(alpha) {
      div(absolute, right(6), style(.inset[2] = civue_px(24.0f - dy)),
          flex, flex_row, items_center, gap(2p5), px(4), py(2p5),
          rounded(lg), bg(bg), border(1), border_color(brd), shadow(md)) {
        icon_of(ic, size(4), text_color(fg));
        text(t->message, text_size(px(UL_TEXT_SM)), font_weight(medium),
             text_color(d->fg_default));
      }
    }
  }
}
