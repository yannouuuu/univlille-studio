#ifndef ULILLE_LATEX_PROJECT_H
#define ULILLE_LATEX_PROJECT_H

#include "state.h"
#include <stdbool.h>

/* Exporte le projet LaTeX autonome a plat dans dst_dir :
 * main.tex, styles .sty, img/, fonts/, README.md, Makefile, latexmkrc, LICENSES/ */
bool ul_project_export_dir(const UlProject *p, const char *assets_root, const char *dst_dir);

/* Prepare uniquement le dossier de compilation temporaire (main.tex + assets) */
bool ul_project_stage_build_dir(const UlProject *p, const char *assets_root, const char *dst_dir);

#endif
