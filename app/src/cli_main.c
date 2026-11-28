#include "build/tectonic.h"
#include "export/zip.h"
#include "io/json.h"
#include "io/paths.h"
#include "latex/project.h"
#include "platform/platform.h"
#include "state.h"
#include "version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *prog) {
  printf("%s %s — Générateur CLI LaTeX Université de Lille (%s)\n"
         "Usage : %s [options]\n"
         "  --type <rapport|lettre|compte-rendu|presentation>\n"
         "  --preset <institutionnel|sobre|contraste>\n"
         "  --lang <fr|en>\n"
         "  --beamer-theme <projet|institutionnelClair|institutionnelFonce>\n"
         "  --config <fichier.json>\n"
         "  --assets <dossier>\n"
         "  --out <dossier_sortie>\n"
         "  --zip <fichier.zip>\n"
         "  --compile [--lualatex]\n"
         "  --version\n",
         ULILLE_STUDIO_NAME, ULILLE_STUDIO_VERSION, ULILLE_STUDIO_DISCLAIMER, prog);
}

int main(int argc, char **argv) {
  const char *type_arg = nullptr;
  const char *preset_arg = nullptr;
  const char *lang_arg = nullptr;
  const char *beamer_arg = nullptr;
  const char *config_path = nullptr;
  const char *assets_arg = nullptr;
  const char *out_dir = nullptr;
  const char *zip_path = nullptr;
  bool do_compile = false;
  bool prefer_lualatex = false;

  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
      print_usage(argv[0]);
      return 0;
    } else if (strcmp(a, "--version") == 0) {
      printf("ulille-gen %s\n", ULILLE_STUDIO_VERSION);
      return 0;
    } else if (strcmp(a, "--compile") == 0) {
      do_compile = true;
    } else if (strcmp(a, "--lualatex") == 0) {
      prefer_lualatex = true;
    } else if (strcmp(a, "--type") == 0 && i + 1 < argc) {
      type_arg = argv[++i];
    } else if (strcmp(a, "--preset") == 0 && i + 1 < argc) {
      preset_arg = argv[++i];
    } else if (strcmp(a, "--lang") == 0 && i + 1 < argc) {
      lang_arg = argv[++i];
    } else if (strcmp(a, "--beamer-theme") == 0 && i + 1 < argc) {
      beamer_arg = argv[++i];
    } else if (strcmp(a, "--config") == 0 && i + 1 < argc) {
      config_path = argv[++i];
    } else if (strcmp(a, "--assets") == 0 && i + 1 < argc) {
      assets_arg = argv[++i];
    } else if (strcmp(a, "--out") == 0 && i + 1 < argc) {
      out_dir = argv[++i];
    } else if (strcmp(a, "--zip") == 0 && i + 1 < argc) {
      zip_path = argv[++i];
    } else {
      fprintf(stderr, "Option inconnue : %s\n", a);
      return 2;
    }
  }

  char assets_root[4096];
  if (!ul_find_assets_root(assets_arg, assets_root, sizeof(assets_root))) {
    fprintf(stderr, "Erreur : dossier d'assets introuvable (tex/ulille-config.sty).\n");
    return 1;
  }

  UlProject p;
  ul_project_init(&p);

  if (config_path) {
    uint8_t *raw = nullptr;
    size_t raw_len = 0;
    if (!ul_read_file(config_path, &raw, &raw_len)) {
      fprintf(stderr, "Erreur : lecture impossible de %s\n", config_path);
      ul_project_free(&p);
      return 1;
    }
    bool ok = ul_project_from_json((const char *)raw, &p, nullptr, nullptr);
    free(raw);
    if (!ok) {
      fprintf(stderr, "Erreur : JSON invalide dans %s\n", config_path);
      ul_project_free(&p);
      return 1;
    }
  }

  UlDocType dt = p.doc_type;
  if (type_arg) {
    if (strcmp(type_arg, "rapport") == 0) dt = UL_DOC_RAPPORT;
    else if (strcmp(type_arg, "lettre") == 0) dt = UL_DOC_LETTRE;
    else if (strcmp(type_arg, "compte-rendu") == 0) dt = UL_DOC_COMPTE_RENDU;
    else if (strcmp(type_arg, "presentation") == 0) dt = UL_DOC_PRESENTATION;
    else {
      fprintf(stderr, "Type invalide : %s\n", type_arg);
      ul_project_free(&p);
      return 2;
    }
  }

  UlLanguage lang = p.language;
  if (lang_arg) {
    if (strcmp(lang_arg, "en") == 0) lang = UL_LANG_EN;
    else if (strcmp(lang_arg, "fr") == 0) lang = UL_LANG_FR;
    else {
      fprintf(stderr, "Langue invalide : %s\n", lang_arg);
      ul_project_free(&p);
      return 2;
    }
  }

  if (type_arg || lang_arg) {
    ul_project_reset_content(&p, dt, lang);
    ul_style_apply_preset(&p.style, p.style.preset, (int)dt);
  }

  if (preset_arg) {
    UlPresetId pr = UL_PRESET_INSTITUTIONNEL;
    if (strcmp(preset_arg, "sobre") == 0) pr = UL_PRESET_SOBRE;
    else if (strcmp(preset_arg, "contraste") == 0) pr = UL_PRESET_CONTRASTE;
    else if (strcmp(preset_arg, "institutionnel") == 0) pr = UL_PRESET_INSTITUTIONNEL;
    else {
      fprintf(stderr, "Preset invalide : %s\n", preset_arg);
      ul_project_free(&p);
      return 2;
    }
    ul_style_apply_preset(&p.style, pr, (int)p.doc_type);
  }

  if (beamer_arg) {
    if (strcmp(beamer_arg, "institutionnelClair") == 0) p.style.beamer_theme = UL_BEAMER_INST_CLAIR;
    else if (strcmp(beamer_arg, "institutionnelFonce") == 0) p.style.beamer_theme = UL_BEAMER_INST_FONCE;
    else if (strcmp(beamer_arg, "projet") == 0) p.style.beamer_theme = UL_BEAMER_PROJET;
    else {
      fprintf(stderr, "Thème Beamer invalide : %s\n", beamer_arg);
      ul_project_free(&p);
      return 2;
    }
  }

  UlValidationResult vr = ul_project_validate(&p);
  if (!vr.valid) {
    for (size_t i = 0; i < vr.error_count; i++) {
      fprintf(stderr, "Validation [%s] : %s\n", vr.errors[i].field, vr.errors[i].message);
    }
    ul_project_free(&p);
    return 1;
  }

  char stage_tmp[4096] = {0};
  const char *work_dir = out_dir;
  if (!work_dir && do_compile) {
    if (!ul_make_temp_dir("ulille-gen", stage_tmp, sizeof(stage_tmp))) {
      fprintf(stderr, "Erreur : création du dossier temporaire impossible.\n");
      ul_project_free(&p);
      return 1;
    }
    work_dir = stage_tmp;
  }

  int rc = 0;
  if (work_dir) {
    if (!ul_project_export_dir(&p, assets_root, work_dir)) {
      fprintf(stderr, "Erreur : export du dossier %s impossible.\n", work_dir);
      rc = 1;
    } else {
      printf("Projet exporté : %s\n", work_dir);
    }
  }

  if (rc == 0 && zip_path) {
    if (!ul_project_export_zip(&p, assets_root, zip_path)) {
      fprintf(stderr, "Erreur : export ZIP %s impossible.\n", zip_path);
      rc = 1;
    } else {
      printf("Archive ZIP générée : %s\n", zip_path);
    }
  }

  if (rc == 0 && do_compile && work_dir) {
    UlCompileResult cr = {0};
    if (!ul_compile_project_dir(work_dir, prefer_lualatex, 120000, nullptr, &cr)) {
      fprintf(stderr, "Échec compilation : %s\n", cr.summary);
      if (cr.log) fprintf(stderr, "%s\n", cr.log);
      rc = 1;
    } else {
      printf("PDF compilé : %s (%s)\n", cr.pdf_path, cr.summary);
    }
    ul_compile_result_free(&cr);
  }

  if (stage_tmp[0]) ul_remove_tree(stage_tmp);
  ul_project_free(&p);
  return rc;
}
