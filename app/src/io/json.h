#ifndef ULILLE_IO_JSON_H
#define ULILLE_IO_JSON_H

#include "state.h"
#include <stdbool.h>

char *ul_project_to_json(const UlProject *p, bool dark_mode, bool sidebar_collapsed);
bool ul_project_from_json(const char *json_str, UlProject *out_p,
                          bool *out_dark_mode, bool *out_sidebar_collapsed);

#endif
