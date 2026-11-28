#include "theme.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const UlNamedColor ULILLE_PALETTE[] = {
  {"Bleu Horizon",     "#000037", 0x000037},
  {"Indigo Inclusif",  "#5862ED", 0x5862ED},
  {"Rouge Action",     "#FC535C", 0xFC535C},
  {"Beige Serein",     "#FAF0E1", 0xFAF0E1},
  {"Blanc",            "#FFFFFF", 0xFFFFFF},
  {"Noir",             "#000000", 0x000000},
  {"Vert Avenir",      "#32A68C", 0x32A68C},
  {"Orange Chaleureux","#FF6941", 0xFF6941},
  {"Bleu Évasion",     "#7ABAFF", 0x7ABAFF},
  {"Jaune Déterminé",  "#FFD24B", 0xFFD24B},
  {"Gris Statutaire",  "#63656A", 0x63656A},
  {"Gris Clair",       "#EDEDED", 0xEDEDED},
  {"Vert Nature",      "#002D04", 0x002D04},
  {"Marron Durable",   "#2D0505", 0x2D0505},
};

const UlNamedColor *ul_palette_colors(size_t *out_count) {
  if (out_count) *out_count = sizeof(ULILLE_PALETTE) / sizeof(ULILLE_PALETTE[0]);
  return ULILLE_PALETTE;
}

const char *ul_preset_label(UlPresetId id) {
  switch (id) {
    case UL_PRESET_INSTITUTIONNEL: return "Institutionnel";
    case UL_PRESET_SOBRE: return "Sobre";
    case UL_PRESET_CONTRASTE: return "Contrasté";
    case UL_PRESET_PERSONNALISE: return "Personnalisé";
    default: return "Institutionnel";
  }
}

const char *ul_logo_label(UlLogoVariant v) {
  switch (v) {
    case UL_LOGO_NOIR: return "Noir";
    case UL_LOGO_BLEU_HORIZON: return "Bleu Horizon";
    case UL_LOGO_INDIGO: return "Indigo Inclusif";
    case UL_LOGO_ROUGE_ACTION: return "Rouge Action";
    case UL_LOGO_BEIGE_SEREIN: return "Beige Serein";
    default: return "Noir";
  }
}

const char *ul_logo_filename(UlLogoVariant v, bool no_border) {
  switch (v) {
    case UL_LOGO_NOIR:
      return no_border
          ? "Logo.sans.baseline-Horizontal-RVB-Noir-sans.bordure.pdf"
          : "Logo.sans.baseline-Horizontal-RVB-Noir.pdf";
    case UL_LOGO_BLEU_HORIZON:
      return "Logo.sans.baseline-Horizontal-RVB-BleuHorizon.pdf";
    case UL_LOGO_INDIGO:
      return "Logo.sans.baseline-Horizontal-RVB-IndigoInclusif.pdf";
    case UL_LOGO_ROUGE_ACTION:
      return "Logo.sans.baseline-Horizontal-RVB-RougeAction.pdf";
    case UL_LOGO_BEIGE_SEREIN:
      return "Logo.sans.baseline-Horizontal-RVB-BeigeSerein.pdf";
    default:
      return "Logo.sans.baseline-Horizontal-RVB-Noir.pdf";
  }
}

const char *ul_beamer_theme_label(UlBeamerTheme t) {
  switch (t) {
    case UL_BEAMER_PROJET: return "Projet";
    case UL_BEAMER_INST_CLAIR: return "Institutionnel clair";
    case UL_BEAMER_INST_FONCE: return "Institutionnel foncé";
    default: return "Projet";
  }
}

const char *ul_beamer_theme_option(UlBeamerTheme t) {
  switch (t) {
    case UL_BEAMER_PROJET: return "projet";
    case UL_BEAMER_INST_CLAIR: return "institutionnelClair";
    case UL_BEAMER_INST_FONCE: return "institutionnelFonce";
    default: return "projet";
  }
}

const char *ul_font_name(UlFontChoice f) {
  switch (f) {
    case UL_FONT_MARIANNE: return "Marianne";
    case UL_FONT_SPECTRAL: return "Spectral";
    default: return "Marianne";
  }
}

bool ul_hex_parse(const char *hex, uint32_t *out_rgb) {
  if (!hex) return false;
  const char *p = hex;
  if (*p == '#') p++;
  if (strlen(p) != 6) return false;
  uint32_t val = 0;
  for (int i = 0; i < 6; i++) {
    unsigned char c = (unsigned char)p[i];
    if (!isxdigit(c)) return false;
    uint32_t d = 0;
    if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
    else if (c >= 'a' && c <= 'f') d = (uint32_t)(c - 'a' + 10);
    else d = (uint32_t)(c - 'A' + 10);
    val = (val << 4) | d;
  }
  if (out_rgb) *out_rgb = val;
  return true;
}

bool ul_hex_is_valid(const char *hex) {
  return ul_hex_parse(hex, nullptr);
}

bool ul_hex_normalize(const char *in, char out[8]) {
  uint32_t rgb = 0;
  if (!ul_hex_parse(in, &rgb)) return false;
  snprintf(out, 8, "#%06X", rgb);
  return true;
}

void ul_style_apply_preset(UlStyleConfig *s, UlPresetId preset, int doc_type) {
  if (!s) return;
  s->preset = preset;
  if (s->logo_height_cm <= 0.1f) s->logo_height_cm = 2.5f;
  if (s->linespread < 0.8f) s->linespread = 1.2f;

  if (preset == UL_PRESET_PERSONNALISE) return;

  if (preset == UL_PRESET_INSTITUTIONNEL) {
    snprintf(s->fond, sizeof(s->fond), "#FFFFFF");
    snprintf(s->texte, sizeof(s->texte), "#000000");
    snprintf(s->surligneur, sizeof(s->surligneur), "#FFD24B");
    snprintf(s->accent, sizeof(s->accent), "#FC535C");
    snprintf(s->liens, sizeof(s->liens), "#000037");
    snprintf(s->cover_fond, sizeof(s->cover_fond), "#FAF0E1");
    snprintf(s->cover_bloc, sizeof(s->cover_bloc), "#000037");
    snprintf(s->cover_texte, sizeof(s->cover_texte), "#FAF0E1");
    s->cover_logo_variant = UL_LOGO_NOIR;
    s->main_font = UL_FONT_MARIANNE;
    s->sans_font = UL_FONT_SPECTRAL;
    s->linespread = 1.2f;
    if (doc_type == 2) { /* Compte-rendu */
      snprintf(s->structure, sizeof(s->structure), "#FC535C");
      s->logo_variant = UL_LOGO_ROUGE_ACTION;
      s->font_size_pt = 11;
    } else if (doc_type == 1) { /* Lettre */
      snprintf(s->structure, sizeof(s->structure), "#000000");
      s->logo_variant = UL_LOGO_NOIR;
      s->font_size_pt = 8;
    } else if (doc_type == 3) { /* Presentation */
      snprintf(s->structure, sizeof(s->structure), "#5862ED");
      snprintf(s->texte, sizeof(s->texte), "#000037");
      s->logo_variant = UL_LOGO_INDIGO;
      s->beamer_theme = UL_BEAMER_PROJET;
      s->font_size_pt = 11;
    } else { /* Rapport */
      snprintf(s->structure, sizeof(s->structure), "#5862ED");
      s->logo_variant = UL_LOGO_NOIR;
      s->font_size_pt = 10;
    }
  } else if (preset == UL_PRESET_SOBRE) {
    snprintf(s->fond, sizeof(s->fond), "#FFFFFF");
    snprintf(s->texte, sizeof(s->texte), "#1E1E1E");
    snprintf(s->structure, sizeof(s->structure), "#000037");
    snprintf(s->accent, sizeof(s->accent), "#63656A");
    snprintf(s->surligneur, sizeof(s->surligneur), "#EDEDED");
    snprintf(s->liens, sizeof(s->liens), "#000037");
    snprintf(s->cover_fond, sizeof(s->cover_fond), "#FFFFFF");
    snprintf(s->cover_bloc, sizeof(s->cover_bloc), "#000037");
    snprintf(s->cover_texte, sizeof(s->cover_texte), "#FAF0E1");
    s->logo_variant = UL_LOGO_BLEU_HORIZON;
    s->cover_logo_variant = UL_LOGO_BLEU_HORIZON;
    s->main_font = UL_FONT_MARIANNE;
    s->sans_font = UL_FONT_SPECTRAL;
    s->linespread = 1.25f;
    s->beamer_theme = UL_BEAMER_INST_CLAIR;
    s->font_size_pt = (doc_type == 1) ? 9 : 10;
  } else if (preset == UL_PRESET_CONTRASTE) {
    snprintf(s->fond, sizeof(s->fond), "#FAF0E1");
    snprintf(s->texte, sizeof(s->texte), "#000037");
    snprintf(s->structure, sizeof(s->structure), "#FC535C");
    snprintf(s->accent, sizeof(s->accent), "#5862ED");
    snprintf(s->surligneur, sizeof(s->surligneur), "#FFD24B");
    snprintf(s->liens, sizeof(s->liens), "#5862ED");
    snprintf(s->cover_fond, sizeof(s->cover_fond), "#000037");
    snprintf(s->cover_bloc, sizeof(s->cover_bloc), "#5862ED");
    snprintf(s->cover_texte, sizeof(s->cover_texte), "#FFFFFF");
    s->logo_variant = UL_LOGO_BLEU_HORIZON;
    s->cover_logo_variant = UL_LOGO_BEIGE_SEREIN;
    s->main_font = UL_FONT_MARIANNE;
    s->sans_font = UL_FONT_MARIANNE;
    s->linespread = 1.25f;
    s->beamer_theme = UL_BEAMER_INST_FONCE;
    s->font_size_pt = (doc_type == 1) ? 9 : 11;
  }
}
