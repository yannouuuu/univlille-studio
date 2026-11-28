#include "ui/design.h"
#include "platform/platform.h"
#include "theme.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

UlDesign ul_design_of(bool dark) {
  UlDesign d = {
    .brand_bleu_horizon = civue_hex(0x000037),
    .brand_indigo       = civue_hex(0x5862ED),
    .brand_rouge_action = civue_hex(0xFC535C),
    .brand_beige_serein = civue_hex(0xFAF0E1),
    .brand_white        = civue_hex(0xFFFFFF),
    .dark               = dark,
  };

  if (!dark) {
    d.bg_canvas      = civue_hex(0xF7F5F2);
    d.bg_surface     = civue_hex(0xFFFFFF);
    d.bg_subtle      = civue_hex(0xEFECE7);
    d.bg_muted       = civue_hex(0xE5E1DA);
    d.bg_hover       = civue_hexa(0x0000370A);

    d.fg_default     = civue_hex(0x1E1E1E);
    d.fg_muted       = civue_hex(0x5B5751);
    d.fg_subtle      = civue_hex(0x746F68);

    d.border_subtle  = civue_hexa(0x00000012);
    d.border_default = civue_hexa(0x0000001A); /* rgba(0,0,0,0.10) */
    d.border_focus   = civue_hex(0x5862ED);

    d.accent_default = civue_hex(0x5862ED);
    d.accent_hover   = civue_hex(0x4751D6);
    d.accent_active  = civue_hex(0x3A43BF);
    d.accent_subtle  = civue_hexa(0x5862ED1A);
    d.accent_fg      = civue_hex(0xFFFFFF);

    d.success_bg     = civue_hex(0xF1FEF6);
    d.success_border = civue_hex(0xA6F4C5);
    d.success_fg     = civue_hex(0x027A48);

    d.warning_bg     = civue_hex(0xFFFBF0);
    d.warning_border = civue_hex(0xFEDF89);
    d.warning_fg     = civue_hex(0x93370D);

    d.danger_bg      = civue_hex(0xFEF3F2);
    d.danger_border  = civue_hex(0xFECDCA);
    d.danger_fg      = civue_hex(0xB42318);
    d.danger_solid   = civue_hex(0xD92D20);

    d.info_bg        = civue_hex(0xEFF8FF);
    d.info_border    = civue_hex(0xB2DDFF);
    d.info_fg        = civue_hex(0x175CD3);

    d.shadow_xs      = civue_hexa(0x100F0C0D);
    d.shadow_sm      = civue_hexa(0x100F0C14);
    d.shadow_md      = civue_hexa(0x100F0C1A);
    d.shadow_lg      = civue_hexa(0x100F0C24);
  } else {
    d.bg_canvas      = civue_hex(0x000037);
    d.bg_surface     = civue_hex(0x0B0B4A);
    d.bg_subtle      = civue_hex(0x060640);
    d.bg_muted       = civue_hex(0x16165E);
    d.bg_hover       = civue_hexa(0xFAF0E112);

    d.fg_default     = civue_hex(0xFAF0E1);
    d.fg_muted       = civue_hex(0xD5CCBE);
    d.fg_subtle      = civue_hex(0xA69F95);

    d.border_subtle  = civue_hexa(0xFAF0E114);
    d.border_default = civue_hexa(0xFAF0E124); /* rgba(250,240,225,0.14) */
    d.border_focus   = civue_hex(0x8D95FF);

    d.accent_default = civue_hex(0x5862ED);
    d.accent_hover   = civue_hex(0x6D76F2);
    d.accent_active  = civue_hex(0x7F87F5);
    d.accent_subtle  = civue_hexa(0x5862ED38);
    d.accent_fg      = civue_hex(0xFFFFFF);

    d.success_bg     = civue_hex(0x053322);
    d.success_border = civue_hex(0x085D3A);
    d.success_fg     = civue_hex(0x5CE1A0);

    d.warning_bg     = civue_hex(0x3B1D08);
    d.warning_border = civue_hex(0x7A3D0C);
    d.warning_fg     = civue_hex(0xFDC055);

    d.danger_bg      = civue_hex(0x421218);
    d.danger_border  = civue_hex(0x8C232D);
    d.danger_fg      = civue_hex(0xFF8A90);
    d.danger_solid   = civue_hex(0xFC535C);

    d.info_bg        = civue_hex(0x0F2557);
    d.info_border    = civue_hex(0x21489C);
    d.info_fg        = civue_hex(0x85BFFF);

    d.shadow_xs      = civue_hexa(0x00001028);
    d.shadow_sm      = civue_hexa(0x00001038);
    d.shadow_md      = civue_hexa(0x00001048);
    d.shadow_lg      = civue_hexa(0x00001060);
  }
  return d;
}

civue_text_style ul_ts(float size, float weight) {
  return (civue_text_style){
    .size = size,
    .weight = weight,
    .line_height = roundf(size * UL_LINE_HEIGHT_RATIO),
  };
}

civue_text_style ul_ts_display(float size, float weight) {
  civue_text_style s = ul_ts(size, weight);
  s.display = UL_DISPLAY_FACE_MARIANNE;
  return s;
}

civue_text_style ul_ts_mono(float size) {
  civue_text_style s = ul_ts(size, UL_WEIGHT_REGULAR);
  s.mono = true;
  return s;
}

civue_field_look ul_field_look(const UlDesign *d, bool has_error) {
  civue_field_box idle = {
    .bg = d->bg_surface,
    .border = has_error ? d->danger_solid : d->border_default,
    .border_width = 1.0f,
    .radius = UL_RADIUS_MD,
    .text = d->fg_default,
  };
  civue_field_box hovered = idle;
  hovered.border = has_error ? d->danger_solid : d->fg_subtle;

  civue_field_box editing = idle;
  editing.border = has_error ? d->danger_solid : d->border_focus;
  editing.border_width = 1.5f;

  return (civue_field_look){
    .pad = UL_SPACE_12,
    .editing = editing,
    .idle = idle,
    .hovered = hovered,
    .placeholder = d->fg_subtle,
    .selection = d->accent_subtle,
  };
}

static void paint_scrollbar_bar(civue_ui *ui, const civue_scrollbar *bar,
                                civue_color color, float show) {
  if (!bar->shown || show <= 0.01f) return;
  float alpha = (bar->lit ? 0.55f : 0.30f) * show;
  civue_fill(ui, bar->thumb, civue_alpha(color, alpha), 3.0f);
}

static void paint_scrollbars(civue_ui *ui, [[maybe_unused]] void *ctx,
                             const civue_scroll_state *s) {
  civue_color c = ui->dark ? civue_hex(0xFAF0E1) : civue_hex(0x1E1E1E);
  paint_scrollbar_bar(ui, &s->vertical, c, s->show);
  paint_scrollbar_bar(ui, &s->horizontal, c, s->show);
}

static const civue_scrollbar_look UL_SCROLLBAR_LOOK = {
  .size = 8.0f,
  .inset = 2.0f,
  .min_thumb = 28.0f,
  .linger = 0.9f,
  .fade = 0.2f,
  .ctx = nullptr,
  .paint = paint_scrollbars,
};

const civue_scrollbar_look *ul_scrollbar_look(void) {
  return &UL_SCROLLBAR_LOOK;
}

civue_color ul_mix_color(civue_color a, civue_color b, float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  return (civue_color){
    a.r + (b.r - a.r) * t,
    a.g + (b.g - a.g) * t,
    a.b + (b.b - a.b) * t,
    a.a + (b.a - a.a) * t,
  };
}

civue_color ul_color_from_hex_str(const char *hex, civue_color fallback) {
  uint32_t rgb = 0;
  if (!ul_hex_parse(hex, &rgb)) return fallback;
  return civue_hex(rgb);
}

void ul_draw_shadow_xs(civue_ui *ui, const UlDesign *d, civue_rect r, float radius) {
  civue_shadow(ui, r, radius, 2.0f, civue_v2(0, 1), d->shadow_xs);
}

void ul_draw_shadow_sm(civue_ui *ui, const UlDesign *d, civue_rect r, float radius) {
  civue_shadow(ui, r, radius, 4.0f, civue_v2(0, 1.5), d->shadow_sm);
}

void ul_draw_shadow_md(civue_ui *ui, const UlDesign *d, civue_rect r, float radius) {
  civue_shadow(ui, r, radius, 12.0f, civue_v2(0, 4), d->shadow_md);
}

void ul_draw_focus_ring(civue_ui *ui, const UlDesign *d, civue_rect r, float radius) {
  civue_rect outer = civue_rect_inflate(r, 2.0, 2.0);
  civue_stroke(ui, outer, d->border_focus, 2.0f, radius + 2.0f);
}

typedef struct {
  float from;
  float to;
  float duration;
  double start;
  bool initialized;
} UlAnimState;

static float eval_anim(const UlAnimState *s, double now) {
  if (s->duration <= 0.0f) return s->to;
  double elapsed = now - s->start;
  if (elapsed >= (double)s->duration) return s->to;
  if (elapsed <= 0.0) return s->from;
  float t = (float)(elapsed / (double)s->duration);
  float eased = civue_cubic_bezier(0.22f, 1.0f, 0.36f, 1.0f, t);
  return s->from + (s->to - s->from) * eased;
}

float ul_anim_ease_out(civue_ui *ui, civue_id id, float target, float duration_s) {
  if (!ui) return target;
  UlAnimState *s = civue_memory(ui, id, sizeof(UlAnimState), nullptr);
  if (ui->reduce_motion || duration_s <= 0.0f) {
    *s = (UlAnimState){.from = target, .to = target, .duration = 0.0f, .start = ui->now, .initialized = true};
    return target;
  }
  if (!s->initialized) {
    *s = (UlAnimState){.from = target, .to = target, .duration = duration_s, .start = ui->now - duration_s, .initialized = true};
    return target;
  }
  float cur = eval_anim(s, ui->now);
  if (fabsf(s->to - target) > 1e-4f) {
    s->from = cur;
    s->to = target;
    s->duration = duration_s;
    s->start = ui->now;
  }
  float val = eval_anim(s, ui->now);
  if (ui->now - s->start < (double)s->duration) {
    civue_request_repaint(ui);
  }
  return val;
}

float ul_anim_ease_out_from(civue_ui *ui, civue_id id, float from, float target, float duration_s) {
  if (!ui) return target;
  UlAnimState *s = civue_memory(ui, id, sizeof(UlAnimState), nullptr);
  if (ui->reduce_motion || duration_s <= 0.0f) {
    *s = (UlAnimState){.from = target, .to = target, .duration = 0.0f, .start = ui->now, .initialized = true};
    return target;
  }
  if (!s->initialized) {
    *s = (UlAnimState){.from = from, .to = target, .duration = duration_s, .start = ui->now, .initialized = true};
    civue_request_repaint(ui);
    return from;
  }
  return ul_anim_ease_out(ui, id, target, duration_s);
}

void ul_design_register_fonts(civue_ui *ui, const char *assets_root) {
  if (!ui || !ui->text || !assets_root || !assets_root[0]) return;
  char path[4096];
  snprintf(path, sizeof(path), "%s/fonts/Marianne/fontes desktop/Marianne-Bold.otf", assets_root);
  if (!ul_file_exists(path)) {
    snprintf(path, sizeof(path), "%s/fonts/Marianne-Bold.otf", assets_root);
  }
  uint8_t *data = nullptr;
  size_t len = 0;
  if (ul_read_file(path, &data, &len)) {
    civue_text_register_display(ui->text, UL_DISPLAY_FACE_MARIANNE, data, len);
    free(data);
  }
}
