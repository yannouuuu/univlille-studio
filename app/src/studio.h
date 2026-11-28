#ifndef ULILLE_STUDIO_H
#define ULILLE_STUDIO_H

#include "state.h"

typedef enum {
  UL_STEP_DOCUMENT = 0,
  UL_STEP_STYLE = 1,
  UL_STEP_CONTENT = 2,
  UL_STEP_EXPORT = 3,
  UL_STEP_COUNT = 4
} UlStep;

const char *ul_step_title(UlStep s);
const char *ul_step_subtitle(UlStep s);

typedef struct {
  UlProject project;
  UlStep step;
  bool dark_mode;
  bool sidebar_collapsed;
  char assets_root[4096];
} UlStudioCore;

bool ul_studio_core_init(UlStudioCore *sc, const char *assets_override);
void ul_studio_core_free(UlStudioCore *sc);

#endif
