#include "ui/snapshot.h"
#include "miniz.h"
#include "platform/platform.h"

#include <civue/civue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool write_premul_rgba_as_png(const char *path, const uint8_t *rgba,
                                     uint32_t w, uint32_t h) {
  size_t npix = (size_t)w * (size_t)h;
  uint8_t *straight = malloc(npix * 4);
  if (!straight) return false;
  for (size_t i = 0; i < npix; i++) {
    uint8_t r = rgba[i * 4 + 0];
    uint8_t g = rgba[i * 4 + 1];
    uint8_t b = rgba[i * 4 + 2];
    uint8_t a = rgba[i * 4 + 3];
    if (a == 0) {
      straight[i * 4 + 0] = 0;
      straight[i * 4 + 1] = 0;
      straight[i * 4 + 2] = 0;
      straight[i * 4 + 3] = 0;
    } else if (a == 255) {
      straight[i * 4 + 0] = r;
      straight[i * 4 + 1] = g;
      straight[i * 4 + 2] = b;
      straight[i * 4 + 3] = 255;
    } else {
      uint32_t sr = ((uint32_t)r * 255u + a / 2u) / a;
      uint32_t sg = ((uint32_t)g * 255u + a / 2u) / a;
      uint32_t sb = ((uint32_t)b * 255u + a / 2u) / a;
      straight[i * 4 + 0] = (uint8_t)(sr > 255u ? 255u : sr);
      straight[i * 4 + 1] = (uint8_t)(sg > 255u ? 255u : sg);
      straight[i * 4 + 2] = (uint8_t)(sb > 255u ? 255u : sb);
      straight[i * 4 + 3] = a;
    }
  }
  size_t png_len = 0;
  void *png = tdefl_write_image_to_png_file_in_memory(straight, (int)w, (int)h, 4, &png_len);
  free(straight);
  if (!png) return false;
  bool ok = ul_write_file(path, png, png_len);
  mz_free(png);
  return ok;
}

static bool capture_frame(civue_ui *ui, UlApp *app, const char *out_dir,
                          const char *name, float width, float height, float scale) {
  civue_input in = {0};
  civue_vec2 sz = civue_v2(width, height);
  /* 2 passes pour stabiliser le layout civue */
  for (int pass = 0; pass < 2; pass++) {
    civue_begin_frame(ui, sz, scale, &in);
    ul_shell_draw(ui, app);
    (void)civue_end_frame(ui);
  }
  const civue_draw_list *dl = civue_frame_list(ui);
  uint32_t pw = (uint32_t)(width * scale);
  uint32_t ph = (uint32_t)(height * scale);
  civue_bytes rgba = {0};
  civue_color clear = ul_design_of(app->core.dark_mode).bg_canvas;

  bool snapped = civue_gfx_snapshot(ui->gfx, dl, pw, ph, clear, &rgba);
  if (!snapped) {
    /* Fallback CPU rasterizer (BGRA8 -> RGBA8) si aucun GPU headless n'est disponible */
    rgba.len = (uint32_t)((size_t)pw * (size_t)ph * 4u);
    rgba.v = calloc(1, rgba.len);
    if (!rgba.v) return false;
    civue_damage dmg = {.all = true};
    civue_surface surf = {
      .pixels = rgba.v,
      .width = pw,
      .height = ph,
      .stride = (size_t)pw * 4u,
    };
    civue_raster(&surf, dl, clear, &dmg,
                 civue_gfx_atlas(ui->gfx), civue_gfx_color_atlas(ui->gfx), nullptr);
    for (size_t i = 0; i + 3 < rgba.len; i += 4) {
      uint8_t b = rgba.v[i];
      rgba.v[i] = rgba.v[i + 2];
      rgba.v[i + 2] = b;
    }
  }

  char path[4096];
  snprintf(path, sizeof(path), "%s/%s.png", out_dir, name);
  bool ok = write_premul_rgba_as_png(path, rgba.v, pw, ph);
  free(rgba.v);
  return ok;
}

int ul_run_snapshot_mode(UlApp *app, const char *out_dir) {
  if (!app || !out_dir || !ul_mkdir_p(out_dir)) return 1;

  float scale = 2.0f;
  civue_gfx *gfx = civue_gfx_new(nullptr);
  civue_ui *ui = civue_ui_new(gfx, scale);
  if (!ui) {
    if (gfx) civue_gfx_free(gfx);
    return 1;
  }
  ui->reduce_motion = true;
  ul_design_register_fonts(ui, app->core.assets_root);

  struct {
    const char *name;
    UlStep step;
    UlDocType type;
    bool dark;
    bool collapsed;
  } shots[] = {
    {"step-document",     UL_STEP_DOCUMENT, UL_DOC_RAPPORT,      false, false},
    {"step-style",        UL_STEP_STYLE,    UL_DOC_RAPPORT,      false, false},
    {"step-content",      UL_STEP_CONTENT,  UL_DOC_COMPTE_RENDU, false, false},
    {"step-export",       UL_STEP_EXPORT,   UL_DOC_RAPPORT,      false, false},
    {"dark-style",        UL_STEP_STYLE,    UL_DOC_PRESENTATION, true,  false},
    {"sidebar-collapsed", UL_STEP_DOCUMENT, UL_DOC_LETTRE,       false, true},
  };

  int rc = 0;
  for (size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); i++) {
    app->core.step = shots[i].step;
    app->core.dark_mode = shots[i].dark;
    app->core.sidebar_collapsed = shots[i].collapsed;
    if (app->core.project.doc_type != shots[i].type) {
      ul_project_reset_content(&app->core.project, shots[i].type, UL_LANG_FR);
      ul_style_apply_preset(&app->core.project.style, UL_PRESET_INSTITUTIONNEL, (int)shots[i].type);
    }
    if (!capture_frame(ui, app, out_dir, shots[i].name, 1240.0f, 800.0f, scale)) {
      fprintf(stderr, "Snapshot failed: %s\n", shots[i].name);
      rc = 1;
    } else {
      printf("Snapshot: %s/%s.png\n", out_dir, shots[i].name);
    }
  }

  civue_ui_free(ui);
  if (gfx) civue_gfx_free(gfx);
  return rc;
}
