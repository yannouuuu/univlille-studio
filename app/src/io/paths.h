#ifndef ULILLE_IO_PATHS_H
#define ULILLE_IO_PATHS_H

#include <stdbool.h>
#include <stddef.h>

/* Resout le dossier racine contenant tex/, img/, fonts/ et LICENSE.
 * Cherche successivement : override_dir, $ULILLE_ASSETS_DIR,
 * <exe_dir>/assets, <exe_dir>/../Resources/assets, puis les parents du exe_dir
 * et du repertoire courant. */
bool ul_find_assets_root(const char *override_dir, char *out, size_t cap);

/* Genere un slug fichier/dossier sur en minuscules ASCII a partir d'un titre. */
void ul_slugify(const char *title, char *out, size_t cap);

#endif
