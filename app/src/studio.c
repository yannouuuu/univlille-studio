#include "studio.h"
#include "io/paths.h"

#include <string.h>

const char *ul_step_title(UlStep s) {
  switch (s) {
    case UL_STEP_DOCUMENT: return "Document";
    case UL_STEP_STYLE: return "Style";
    case UL_STEP_CONTENT: return "Contenu";
    case UL_STEP_EXPORT: return "Export";
    default: return "Document";
  }
}

const char *ul_step_subtitle(UlStep s) {
  switch (s) {
    case UL_STEP_DOCUMENT: return "Type de document, langue et établissement";
    case UL_STEP_STYLE: return "Couleurs, couverture, logo et typographie";
    case UL_STEP_CONTENT: return "Métadonnées et rédaction structurée";
    case UL_STEP_EXPORT: return "Compilation, archive ZIP et partage";
    default: return "";
  }
}

bool ul_studio_core_init(UlStudioCore *sc, const char *assets_override) {
  if (!sc) return false;
  memset(sc, 0, sizeof(*sc));
  ul_project_init(&sc->project);
  sc->step = UL_STEP_DOCUMENT;
  return ul_find_assets_root(assets_override, sc->assets_root, sizeof(sc->assets_root));
}

void ul_studio_core_free(UlStudioCore *sc) {
  if (!sc) return;
  ul_project_free(&sc->project);
}
