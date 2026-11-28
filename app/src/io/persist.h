#ifndef ULILLE_IO_PERSIST_H
#define ULILLE_IO_PERSIST_H

#include "studio.h"
#include <stdbool.h>

bool ul_persist_get_path(char *out, size_t cap);
bool ul_persist_save_to(const UlStudioCore *core, const char *path);
bool ul_persist_load_from(UlStudioCore *core, const char *path);
bool ul_persist_save(const UlStudioCore *core);
bool ul_persist_load(UlStudioCore *core);

#endif
