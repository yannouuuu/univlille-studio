#ifndef ULILLE_UI_DESIGN_H
#define ULILLE_UI_DESIGN_H

#include <civue/civue.h>
#include <stdbool.h>

/* ========================================================================== */
/* Tokens de design traduits de SakaniUI avec l'identite ULille               */
/* Aucun hex en dur dans le reste des fichiers UI.                            */
/* ========================================================================== */

/* Espacements (echelle SakaniUI : 4..48 px) */
static constexpr float UL_SPACE_4  = 4.0f;
static constexpr float UL_SPACE_8  = 8.0f;
static constexpr float UL_SPACE_12 = 12.0f;
static constexpr float UL_SPACE_16 = 16.0f;
static constexpr float UL_SPACE_24 = 24.0f;
static constexpr float UL_SPACE_32 = 32.0f;
static constexpr float UL_SPACE_40 = 40.0f;
static constexpr float UL_SPACE_48 = 48.0f;

/* Rayons (ShadCN Neutral) */
static constexpr float UL_RADIUS_SM   = 4.0f;
static constexpr float UL_RADIUS_MD   = 6.0f;
static constexpr float UL_RADIUS_LG   = 8.0f;
static constexpr float UL_RADIUS_XL   = 10.0f;
static constexpr float UL_RADIUS_2XL  = 12.0f;
static constexpr float UL_RADIUS_FULL = 999.0f;

/* Dimensions structurelles */
static constexpr float UL_SIDEBAR_EXPANDED_W  = 232.0f;
static constexpr float UL_SIDEBAR_COLLAPSED_W = 64.0f;
static constexpr float UL_TOPBAR_H            = 56.0f;
static constexpr float UL_CENTER_PANE_W       = 520.0f;
static constexpr float UL_STEP_TRANSITION_DY  = 8.0f;

/* Typographie (12 / 13 / 15 / 17 / 20 / 28, interligne 1.4, poids 400/500/600) */
static constexpr float UL_TEXT_XS   = 12.0f;
static constexpr float UL_TEXT_SM   = 13.0f;
static constexpr float UL_TEXT_BASE = 15.0f;
static constexpr float UL_TEXT_LG   = 17.0f;
static constexpr float UL_TEXT_XL   = 20.0f;
static constexpr float UL_TEXT_2XL  = 28.0f;
static constexpr float UL_LINE_HEIGHT_RATIO = 1.4f;
static constexpr float UL_WEIGHT_REGULAR  = 400.0f;
static constexpr float UL_WEIGHT_MEDIUM   = 500.0f;
static constexpr float UL_WEIGHT_SEMIBOLD = 600.0f;
static constexpr uint8_t UL_DISPLAY_FACE_MARIANNE = 1;

/* Durees d'animation (secondes) */
static constexpr float UL_MOTION_PRESS = 0.10f;
static constexpr float UL_MOTION_FAST  = 0.15f;
static constexpr float UL_MOTION_BASE  = 0.22f;
static constexpr float UL_MOTION_SLOW  = 0.32f;

typedef struct {
  /* Surfaces (cadre + surface principale facon ShadCN / Quarrel) */
  civue_color bg_frame;
  civue_color bg_canvas;
  civue_color bg_surface;
  civue_color bg_subtle;
  civue_color bg_muted;
  civue_color bg_hover;

  /* Textes */
  civue_color fg_default;
  civue_color fg_muted;
  civue_color fg_subtle;

  /* Bordures */
  civue_color border_subtle;
  civue_color border_default;
  civue_color border_focus;

  /* Accent */
  civue_color accent_default;
  civue_color accent_hover;
  civue_color accent_active;
  civue_color accent_subtle;
  civue_color accent_fg;

  /* Statuts */
  civue_color success_bg;
  civue_color success_border;
  civue_color success_fg;
  civue_color warning_bg;
  civue_color warning_border;
  civue_color warning_fg;
  civue_color danger_bg;
  civue_color danger_border;
  civue_color danger_fg;
  civue_color danger_solid;
  civue_color info_bg;
  civue_color info_border;
  civue_color info_fg;

  /* Ombres */
  civue_color shadow_xs;
  civue_color shadow_sm;
  civue_color shadow_md;
  civue_color shadow_lg;

  /* Identite visuelle ULille (wordmark et apercu) */
  civue_color brand_bleu_horizon;
  civue_color brand_indigo;
  civue_color brand_rouge_action;
  civue_color brand_beige_serein;
  civue_color brand_white;

  bool dark;
} UlDesign;

UlDesign ul_design_of(bool dark);

/* Styles texte preconfigures */
civue_text_style ul_ts(float size, float weight);
civue_text_style ul_ts_display(float size, float weight);
civue_text_style ul_ts_mono(float size);

/* Look de champ texte et barre de defilement */
civue_field_look ul_field_look(const UlDesign *d, bool has_error);
const civue_scrollbar_look *ul_scrollbar_look(void);

/* Helpers couleur / ombre */
civue_color ul_mix_color(civue_color a, civue_color b, float t);
civue_color ul_color_from_hex_str(const char *hex, civue_color fallback);
void ul_draw_shadow_xs(civue_ui *ui, const UlDesign *d, civue_rect r, float radius);
void ul_draw_shadow_sm(civue_ui *ui, const UlDesign *d, civue_rect r, float radius);
void ul_draw_shadow_md(civue_ui *ui, const UlDesign *d, civue_rect r, float radius);
void ul_draw_focus_ring(civue_ui *ui, const UlDesign *d, civue_rect r, float radius);

/* Animations fluides ease-out cubic-bezier(0.22, 1, 0.36, 1) respectant reduce_motion */
float ul_anim_ease_out(civue_ui *ui, civue_id id, float target, float duration_s);
float ul_anim_ease_out_from(civue_ui *ui, civue_id id, float from, float target, float duration_s);

/* Enregistre Marianne-Bold.otf dans civue pour le wordmark et l'apercu couverture */
void ul_design_register_fonts(civue_ui *ui, const char *assets_root);

#endif
