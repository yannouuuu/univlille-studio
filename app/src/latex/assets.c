#include "latex/assets.h"
#include "platform/platform.h"

#include <stdio.h>

static const char *STY_FILES[] = {
  "ulille-config.sty",
  "ulille-macros.sty",
  "ulille-rapport.sty",
  "ulille-lettre.sty",
  "ulille-compte-rendu.sty",
  "ulille-beamer.sty",
};

static const char *IMG_FILES[] = {
  "Logo.sans.baseline-Horizontal-RVB-Noir.pdf",
  "Logo.sans.baseline-Horizontal-RVB-Noir-sans.bordure.pdf",
  "Logo.sans.baseline-Horizontal-RVB-BleuHorizon.pdf",
  "Logo.sans.baseline-Horizontal-RVB-IndigoInclusif.pdf",
  "Logo.sans.baseline-Horizontal-RVB-RougeAction.pdf",
  "Logo.sans.baseline-Horizontal-RVB-BeigeSerein.pdf",
};

static const char *BEAMER_IMG_FILES[] = {
  "Fond-Diaporama-ULille-Blanc.pdf",
  "Fond-Diaporama-ULille-BleuHorizon.pdf",
};

static const char *MARIANNE_FILES[] = {
  "Marianne-Regular.otf",
  "Marianne-Bold.otf",
  "Marianne-RegularItalic.otf",
  "Marianne-BoldItalic.otf",
};

static const char *SPECTRAL_FILES[] = {
  "Spectral-Regular.ttf",
  "Spectral-Bold.ttf",
  "Spectral-Italic.ttf",
  "Spectral-BoldItalic.ttf",
};

bool ul_copy_project_assets(const char *assets_root, const char *dst_dir, bool is_beamer) {
  if (!assets_root || !assets_root[0] || !dst_dir || !dst_dir[0]) return false;

  char img_dir[4096], fonts_dir[4096], lic_dir[4096];
  if (!ul_path_join(img_dir, sizeof(img_dir), dst_dir, "img") ||
      !ul_path_join(fonts_dir, sizeof(fonts_dir), dst_dir, "fonts") ||
      !ul_path_join(lic_dir, sizeof(lic_dir), dst_dir, "LICENSES")) {
    return false;
  }
  if (!ul_mkdir_p(dst_dir) || !ul_mkdir_p(img_dir) ||
      !ul_mkdir_p(fonts_dir) || !ul_mkdir_p(lic_dir)) {
    return false;
  }

  /* 1) Styles .sty a plat a la racine */
  for (size_t i = 0; i < sizeof(STY_FILES) / sizeof(STY_FILES[0]); i++) {
    char src[4096], dst[4096];
    snprintf(src, sizeof(src), "%s/tex/%s", assets_root, STY_FILES[i]);
    snprintf(dst, sizeof(dst), "%s/%s", dst_dir, STY_FILES[i]);
    if (!ul_copy_file(src, dst)) return false;
  }

  /* 2) Logos et fonds */
  for (size_t i = 0; i < sizeof(IMG_FILES) / sizeof(IMG_FILES[0]); i++) {
    char src[4096], dst[4096];
    snprintf(src, sizeof(src), "%s/img/%s", assets_root, IMG_FILES[i]);
    snprintf(dst, sizeof(dst), "%s/%s", img_dir, IMG_FILES[i]);
    if (!ul_copy_file(src, dst)) return false;
  }
  if (is_beamer) {
    for (size_t i = 0; i < sizeof(BEAMER_IMG_FILES) / sizeof(BEAMER_IMG_FILES[0]); i++) {
      char src[4096], dst[4096];
      snprintf(src, sizeof(src), "%s/img/%s", assets_root, BEAMER_IMG_FILES[i]);
      snprintf(dst, sizeof(dst), "%s/%s", img_dir, BEAMER_IMG_FILES[i]);
      if (!ul_copy_file(src, dst)) return false;
    }
  }

  /* 3) Polices Marianne (.otf) et Spectral (.ttf) a plat dans fonts/ */
  for (size_t i = 0; i < sizeof(MARIANNE_FILES) / sizeof(MARIANNE_FILES[0]); i++) {
    char src[4096], dst[4096];
    snprintf(src, sizeof(src), "%s/fonts/Marianne/fontes desktop/%s", assets_root, MARIANNE_FILES[i]);
    if (!ul_file_exists(src)) {
      snprintf(src, sizeof(src), "%s/fonts/%s", assets_root, MARIANNE_FILES[i]);
    }
    snprintf(dst, sizeof(dst), "%s/%s", fonts_dir, MARIANNE_FILES[i]);
    if (!ul_copy_file(src, dst)) return false;
  }
  for (size_t i = 0; i < sizeof(SPECTRAL_FILES) / sizeof(SPECTRAL_FILES[0]); i++) {
    char src[4096], dst[4096];
    snprintf(src, sizeof(src), "%s/fonts/Spectral/%s", assets_root, SPECTRAL_FILES[i]);
    if (!ul_file_exists(src)) {
      snprintf(src, sizeof(src), "%s/fonts/%s", assets_root, SPECTRAL_FILES[i]);
    }
    snprintf(dst, sizeof(dst), "%s/%s", fonts_dir, SPECTRAL_FILES[i]);
    if (!ul_copy_file(src, dst)) return false;
  }

  /* 4) Licences */
  char lic_gpl_src[4096], lic_gpl_dst[4096];
  snprintf(lic_gpl_src, sizeof(lic_gpl_src), "%s/LICENSE", assets_root);
  snprintf(lic_gpl_dst, sizeof(lic_gpl_dst), "%s/GPL-3.0.txt", lic_dir);
  if (ul_file_exists(lic_gpl_src)) ul_copy_file(lic_gpl_src, lic_gpl_dst);

  char lic_ofl_src[4096], lic_ofl_dst[4096];
  snprintf(lic_ofl_src, sizeof(lic_ofl_src), "%s/fonts/Spectral/SIL Open Font License.txt", assets_root);
  snprintf(lic_ofl_dst, sizeof(lic_ofl_dst), "%s/Spectral-OFL.txt", lic_dir);
  if (ul_file_exists(lic_ofl_src)) ul_copy_file(lic_ofl_src, lic_ofl_dst);

  return true;
}
