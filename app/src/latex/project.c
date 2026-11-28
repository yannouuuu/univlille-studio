#include "latex/project.h"
#include "latex/assets.h"
#include "latex/generate.h"
#include "platform/platform.h"
#include "version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool write_project_support_files(const UlProject *p, const char *dst_dir) {
  char path[4096];

  /* latexmkrc (compatible compilation locale et Overleaf) */
  const char *latexmkrc =
      "$pdf_mode = 4;\n"
      "$lualatex = 'lualatex -interaction=nonstopmode %O %S';\n"
      "$ENV{'OPENTYPEFONTS'} = './fonts//:'.($ENV{'OPENTYPEFONTS'} // '');\n"
      "$ENV{'TTFONTS'} = './fonts//:'.($ENV{'TTFONTS'} // '');\n";
  if (!ul_path_join(path, sizeof(path), dst_dir, "latexmkrc") ||
      !ul_write_file(path, latexmkrc, strlen(latexmkrc))) {
    return false;
  }

  /* Makefile */
  const char *makefile =
      ".PHONY: all tectonic lualatex clean\n\n"
      "all: tectonic\n\n"
      "tectonic:\n"
      "\ttectonic -X compile main.tex\n\n"
      "lualatex:\n"
      "\tlatexmk -lualatex main.tex\n\n"
      "clean:\n"
      "\trm -f *.aux *.log *.out *.toc *.nav *.snm *.vrb *.fdb_latexmk *.fls *.xdv\n";
  if (!ul_path_join(path, sizeof(path), dst_dir, "Makefile") ||
      !ul_write_file(path, makefile, strlen(makefile))) {
    return false;
  }

  /* README.md */
  char readme[2048];
  snprintf(readme, sizeof(readme),
           "# %s\n\n"
           "Projet LaTeX autonome généré par **%s %s** (%s).\n\n"
           "Basé sur les styles LaTeX de l'Université de Lille par **Pierre Boulet** (licence GPLv3).\n\n"
           "## Compiler localement\n\n"
           "- Avec **Tectonic** :\n"
           "  ```sh\n  tectonic -X compile main.tex\n  ```\n"
           "- Avec **LuaLaTeX** :\n"
           "  ```sh\n  latexmk -lualatex main.tex\n  ```\n\n"
           "## Importer dans Overleaf\n\n"
           "Importez directement l'archive ZIP sur Overleaf et sélectionnez le compilateur **LuaLaTeX** (ou XeLaTeX) dans *Menu > Compiler*.\n",
           ul_str_or(p->title, "Document Université de Lille"),
           ULILLE_STUDIO_NAME, ULILLE_STUDIO_VERSION, ULILLE_STUDIO_DISCLAIMER);
  if (!ul_path_join(path, sizeof(path), dst_dir, "README.md") ||
      !ul_write_file(path, readme, strlen(readme))) {
    return false;
  }
  return true;
}

bool ul_project_stage_build_dir(const UlProject *p, const char *assets_root, const char *dst_dir) {
  if (!p || !assets_root || !dst_dir) return false;
  if (!ul_copy_project_assets(assets_root, dst_dir, p->doc_type == UL_DOC_PRESENTATION)) {
    return false;
  }
  char *tex = ul_generate_main_tex(p);
  if (!tex) return false;
  char main_path[4096];
  bool ok = ul_path_join(main_path, sizeof(main_path), dst_dir, "main.tex") &&
            ul_write_file(main_path, tex, strlen(tex));
  free(tex);
  return ok;
}

bool ul_project_export_dir(const UlProject *p, const char *assets_root, const char *dst_dir) {
  if (!ul_project_stage_build_dir(p, assets_root, dst_dir)) return false;
  return write_project_support_files(p, dst_dir);
}
