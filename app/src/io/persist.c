#include "io/persist.h"
#include "io/json.h"
#include "platform/platform.h"

#include <stdlib.h>
#include <string.h>

bool ul_persist_get_path(char *out, size_t cap) {
  char dir[4096];
  if (!ul_app_data_dir("ULilleStudio", dir, sizeof(dir))) return false;
  return ul_path_join(out, cap, dir, "last-project.json");
}

bool ul_persist_save_to(const UlStudioCore *core, const char *path) {
  if (!core || !path || !path[0]) return false;
  char *json = ul_project_to_json(&core->project, core->dark_mode, core->sidebar_collapsed);
  if (!json) return false;
  bool ok = ul_write_file(path, json, strlen(json));
  free(json);
  return ok;
}

bool ul_persist_load_from(UlStudioCore *core, const char *path) {
  if (!core || !path || !path[0] || !ul_file_exists(path)) return false;
  uint8_t *raw = nullptr;
  size_t len = 0;
  if (!ul_read_file(path, &raw, &len)) return false;
  bool dm = core->dark_mode;
  bool sc = core->sidebar_collapsed;
  bool ok = ul_project_from_json((const char *)raw, &core->project, &dm, &sc);
  free(raw);
  if (ok) {
    core->dark_mode = dm;
    core->sidebar_collapsed = sc;
  }
  return ok;
}

bool ul_persist_save(const UlStudioCore *core) {
  char path[4096];
  if (!ul_persist_get_path(path, sizeof(path))) return false;
  return ul_persist_save_to(core, path);
}

bool ul_persist_load(UlStudioCore *core) {
  char path[4096];
  if (!ul_persist_get_path(path, sizeof(path))) return false;
  return ul_persist_load_from(core, path);
}
