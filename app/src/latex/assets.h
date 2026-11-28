#ifndef ULILLE_LATEX_ASSETS_H
#define ULILLE_LATEX_ASSETS_H

#include <stdbool.h>

/* Copie les styles .sty a la racine de dst_dir, les logos/fonds dans
 * dst_dir/img/, les polices a plat dans dst_dir/fonts/, et les licences
 * dans dst_dir/LICENSES/. */
bool ul_copy_project_assets(const char *assets_root, const char *dst_dir, bool is_beamer);

#endif
