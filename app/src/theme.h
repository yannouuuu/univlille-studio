#ifndef ULILLE_THEME_H
#define ULILLE_THEME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
  UL_PRESET_INSTITUTIONNEL = 0,
  UL_PRESET_SOBRE = 1,
  UL_PRESET_CONTRASTE = 2,
  UL_PRESET_PERSONNALISE = 3,
  UL_PRESET_COUNT = 4
} UlPresetId;

typedef enum {
  UL_LOGO_NOIR = 0,
  UL_LOGO_BLEU_HORIZON = 1,
  UL_LOGO_INDIGO = 2,
  UL_LOGO_ROUGE_ACTION = 3,
  UL_LOGO_BEIGE_SEREIN = 4,
  UL_LOGO_COUNT = 5
} UlLogoVariant;

typedef enum {
  UL_BEAMER_PROJET = 0,
  UL_BEAMER_INST_CLAIR = 1,
  UL_BEAMER_INST_FONCE = 2,
  UL_BEAMER_COUNT = 3
} UlBeamerTheme;

typedef enum {
  UL_FONT_MARIANNE = 0,
  UL_FONT_SPECTRAL = 1,
  UL_FONT_COUNT = 2
} UlFontChoice;

typedef struct {
  const char *name;
  const char *hex; /* "#RRGGBB" */
  uint32_t rgb;
} UlNamedColor;

typedef struct {
  UlPresetId preset;
  char fond[8];
  char texte[8];
  char structure[8];
  char accent[8];
  char surligneur[8];
  char liens[8];
  char cover_fond[8];
  char cover_bloc[8];
  char cover_texte[8];
  UlLogoVariant logo_variant;
  UlLogoVariant cover_logo_variant;
  float logo_height_cm;
  UlFontChoice main_font;
  UlFontChoice sans_font;
  int font_size_pt;    /* 8..12 */
  float linespread;    /* 1.0..1.8 */
  bool twoside;
  UlBeamerTheme beamer_theme;
} UlStyleConfig;

const UlNamedColor *ul_palette_colors(size_t *out_count);
const char *ul_preset_label(UlPresetId id);
const char *ul_logo_label(UlLogoVariant v);
const char *ul_logo_filename(UlLogoVariant v, bool no_border);
const char *ul_beamer_theme_label(UlBeamerTheme t);
const char *ul_beamer_theme_option(UlBeamerTheme t);
const char *ul_font_name(UlFontChoice f);

void ul_style_apply_preset(UlStyleConfig *s, UlPresetId preset, int doc_type);
bool ul_hex_is_valid(const char *hex);
bool ul_hex_parse(const char *hex, uint32_t *out_rgb);
bool ul_hex_normalize(const char *in, char out[8]);

#endif
