#ifndef ULILLE_EXPORT_ZIP_H
#define ULILLE_EXPORT_ZIP_H

#include "state.h"
#include <stdbool.h>

/* Exporte le projet autonome complet au format ZIP (racine plate compatible Overleaf). */
bool ul_project_export_zip(const UlProject *p, const char *assets_root, const char *zip_path);

#endif
