#include "capi/ulille_capi.h"

#include "build/tectonic.h"
#include "cJSON.h"
#include "export/zip.h"
#include "io/json.h"
#include "io/persist.h"
#include "latex/generate.h"
#include "latex/project.h"
#include "platform/platform.h"
#include "state.h"
#include "studio.h"
#include "theme.h"
#include "version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct UlStudioHandle {
  UlStudioCore core;
  UlMutex *mu;
  UlMutex *compile_mu;
  char active_build_dir[4096];
  int active_build_doc_type;
  char active_build_assets[4096];
};

static char *dup_str(const char *s) {
  if (!s) return nullptr;
  size_t len = strlen(s);
  char *copy = malloc(len + 1);
  if (!copy) return nullptr;
  memcpy(copy, s, len + 1);
  return copy;
}

UlStudioHandle *ulc_create(const char *assets_override) {
  UlStudioHandle *h = calloc(1, sizeof(*h));
  if (!h) return nullptr;
  h->mu = ul_mutex_new();
  h->compile_mu = ul_mutex_new();
  h->active_build_doc_type = -1;
  if (!ul_studio_core_init(&h->core, assets_override)) {
    /* Conserver un handle fonctionnel meme sans assets trouves (tests ou UI). */
    ul_project_init(&h->core.project);
  }
  return h;
}

void ulc_destroy(UlStudioHandle *handle) {
  if (!handle) return;
  if (handle->active_build_dir[0]) {
    ul_remove_tree(handle->active_build_dir);
    handle->active_build_dir[0] = '\0';
  }
  ul_studio_core_free(&handle->core);
  if (handle->compile_mu) {
    ul_mutex_free(handle->compile_mu);
    handle->compile_mu = nullptr;
  }
  if (handle->mu) {
    ul_mutex_free(handle->mu);
    handle->mu = nullptr;
  }
  free(handle);
}

const char *ulc_version(void) {
  return ULILLE_STUDIO_VERSION;
}

const char *ulc_disclaimer(void) {
  return ULILLE_STUDIO_DISCLAIMER;
}

const char *ulc_assets_root(const UlStudioHandle *handle) {
  if (!handle) return "";
  return handle->core.assets_root;
}

const char *ulc_detect_compiler_name(bool prefer_lualatex) {
  UlCompilerInfo ci = ul_detect_compiler(prefer_lualatex);
  switch (ci.kind) {
    case UL_COMPILER_TECTONIC: return "tectonic";
    case UL_COMPILER_LUALATEX: return "lualatex";
    default: return "none";
  }
}

char *ulc_get_state_json(UlStudioHandle *handle) {
  if (!handle) return nullptr;
  if (handle->mu) ul_mutex_lock(handle->mu);

  char *base = ul_project_to_json(&handle->core.project,
                                   handle->core.dark_mode,
                                   handle->core.sidebar_collapsed);
  int step = (int)handle->core.step;
  UlValidationResult val = ul_project_validate(&handle->core.project);

  if (handle->mu) ul_mutex_unlock(handle->mu);
  if (!base) return nullptr;

  cJSON *root = cJSON_Parse(base);
  free(base);
  if (!root) return nullptr;

  cJSON *ui = cJSON_GetObjectItemCaseSensitive(root, "ui");
  if (!cJSON_IsObject(ui)) {
    ui = cJSON_AddObjectToObject(root, "ui");
  }
  cJSON_DeleteItemFromObjectCaseSensitive(ui, "step");
  cJSON_AddNumberToObject(ui, "step", step);

  cJSON *vobj = cJSON_AddObjectToObject(root, "validation");
  cJSON_AddBoolToObject(vobj, "valid", val.valid);
  cJSON *errs = cJSON_AddArrayToObject(vobj, "errors");
  for (size_t i = 0; i < val.error_count; i++) {
    cJSON *e = cJSON_CreateObject();
    cJSON_AddStringToObject(e, "field", val.errors[i].field);
    cJSON_AddStringToObject(e, "message", val.errors[i].message);
    cJSON_AddItemToArray(errs, e);
  }

  char *out = cJSON_Print(root);
  cJSON_Delete(root);
  return out;
}

bool ulc_set_state_json(UlStudioHandle *handle, const char *json_str) {
  if (!handle || !json_str) return false;

  UlProject parsed;
  ul_project_init(&parsed);
  bool dark = handle->core.dark_mode;
  bool collapsed = handle->core.sidebar_collapsed;

  if (!ul_project_from_json(json_str, &parsed, &dark, &collapsed)) {
    ul_project_free(&parsed);
    return false;
  }

  int step = (int)handle->core.step;
  cJSON *root = cJSON_Parse(json_str);
  if (root) {
    const cJSON *ui = cJSON_GetObjectItemCaseSensitive(root, "ui");
    if (cJSON_IsObject(ui)) {
      const cJSON *st = cJSON_GetObjectItemCaseSensitive(ui, "step");
      if (cJSON_IsNumber(st) && st->valueint >= 0 && st->valueint < UL_STEP_COUNT) {
        step = st->valueint;
      }
    }
    cJSON_Delete(root);
  }

  if (handle->mu) ul_mutex_lock(handle->mu);
  ul_project_free(&handle->core.project);
  handle->core.project = parsed;
  handle->core.dark_mode = dark;
  handle->core.sidebar_collapsed = collapsed;
  handle->core.step = (UlStep)step;
  if (handle->mu) ul_mutex_unlock(handle->mu);
  return true;
}

void ulc_reset_content(UlStudioHandle *handle, int doc_type, int lang) {
  if (!handle) return;
  if (doc_type < 0 || doc_type >= UL_DOC_COUNT) doc_type = UL_DOC_RAPPORT;
  if (lang < 0 || lang >= UL_LANG_COUNT) lang = UL_LANG_FR;

  if (handle->mu) ul_mutex_lock(handle->mu);
  ul_project_reset_content(&handle->core.project, (UlDocType)doc_type, (UlLanguage)lang);
  if (handle->mu) ul_mutex_unlock(handle->mu);
}

void ulc_apply_preset(UlStudioHandle *handle, int preset_id) {
  if (!handle) return;
  if (preset_id < 0 || preset_id >= UL_PRESET_COUNT) preset_id = UL_PRESET_INSTITUTIONNEL;

  if (handle->mu) ul_mutex_lock(handle->mu);
  ul_style_apply_preset(&handle->core.project.style,
                        (UlPresetId)preset_id,
                        (int)handle->core.project.doc_type);
  if (handle->mu) ul_mutex_unlock(handle->mu);
}

bool ulc_persist_save(UlStudioHandle *handle) {
  if (!handle) return false;
  if (handle->mu) ul_mutex_lock(handle->mu);
  bool ok = ul_persist_save(&handle->core);
  if (handle->mu) ul_mutex_unlock(handle->mu);
  return ok;
}

bool ulc_persist_load(UlStudioHandle *handle) {
  if (!handle) return false;
  if (handle->mu) ul_mutex_lock(handle->mu);
  bool ok = ul_persist_load(&handle->core);
  if (handle->mu) ul_mutex_unlock(handle->mu);
  return ok;
}

char *ulc_generate_main_tex(UlStudioHandle *handle) {
  if (!handle) return nullptr;
  if (handle->mu) ul_mutex_lock(handle->mu);
  char *tex = ul_generate_main_tex(&handle->core.project);
  if (handle->mu) ul_mutex_unlock(handle->mu);
  return tex;
}

bool ulc_export_dir(UlStudioHandle *handle, const char *dst_dir) {
  if (!handle || !dst_dir) return false;
  if (handle->mu) ul_mutex_lock(handle->mu);
  UlProject snap;
  ul_project_init(&snap);
  bool copied = ul_project_copy(&snap, &handle->core.project);
  char assets[4096];
  snprintf(assets, sizeof(assets), "%s", handle->core.assets_root);
  if (handle->mu) ul_mutex_unlock(handle->mu);

  bool ok = copied && ul_project_export_dir(&snap, assets, dst_dir);
  ul_project_free(&snap);
  return ok;
}

bool ulc_export_zip(UlStudioHandle *handle, const char *zip_path) {
  if (!handle || !zip_path) return false;
  if (handle->mu) ul_mutex_lock(handle->mu);
  UlProject snap;
  ul_project_init(&snap);
  bool copied = ul_project_copy(&snap, &handle->core.project);
  char assets[4096];
  snprintf(assets, sizeof(assets), "%s", handle->core.assets_root);
  if (handle->mu) ul_mutex_unlock(handle->mu);

  bool ok = copied && ul_project_export_zip(&snap, assets, zip_path);
  ul_project_free(&snap);
  return ok;
}

bool ulc_copy_file(const char *src_path, const char *dst_path) {
  return ul_copy_file(src_path, dst_path);
}

static bool compile_internal(UlStudioHandle *handle,
                             const char *custom_tex,
                             bool prefer_lualatex,
                             char *out_pdf_path,
                             size_t pdf_cap,
                             char *out_summary,
                             size_t sum_cap,
                             char **out_log,
                             int *out_compiler_kind) {
  if (out_pdf_path && pdf_cap > 0) out_pdf_path[0] = '\0';
  if (out_summary && sum_cap > 0) out_summary[0] = '\0';
  if (out_log) *out_log = nullptr;
  if (out_compiler_kind) *out_compiler_kind = (int)UL_COMPILER_NONE;
  if (!handle) return false;

  UlProject snap;
  ul_project_init(&snap);
  char assets[4096];
  if (handle->mu) ul_mutex_lock(handle->mu);
  bool copied = ul_project_copy(&snap, &handle->core.project);
  snprintf(assets, sizeof(assets), "%s", handle->core.assets_root);
  if (handle->mu) ul_mutex_unlock(handle->mu);

  if (!copied) {
    ul_project_free(&snap);
    if (out_summary && sum_cap > 0) {
      snprintf(out_summary, sum_cap, "Mémoire insuffisante lors de la copie du projet.");
    }
    return false;
  }

  if (handle->compile_mu) ul_mutex_lock(handle->compile_mu);

  bool can_reuse = handle->active_build_dir[0] != '\0' &&
                   ul_dir_exists(handle->active_build_dir) &&
                   handle->active_build_doc_type == (int)snap.doc_type &&
                   strcmp(handle->active_build_assets, assets) == 0;

  char work_dir[4096];
  if (can_reuse) {
    snprintf(work_dir, sizeof(work_dir), "%s", handle->active_build_dir);
    char *generated = custom_tex ? nullptr : ul_generate_main_tex(&snap);
    const char *tex_to_write = custom_tex ? custom_tex : generated;
    char main_path[4096];
    bool staged = tex_to_write &&
                  ul_path_join(main_path, sizeof(main_path), work_dir, "main.tex") &&
                  ul_write_file(main_path, tex_to_write, strlen(tex_to_write));
    free(generated);
    ul_project_free(&snap);
    if (!staged) {
      if (handle->compile_mu) ul_mutex_unlock(handle->compile_mu);
      if (out_summary && sum_cap > 0) {
        snprintf(out_summary, sum_cap, "Impossible de mettre à jour main.tex.");
      }
      return false;
    }
  } else {
    if (!ul_make_temp_dir("ulille-capi", work_dir, sizeof(work_dir))) {
      ul_project_free(&snap);
      if (handle->compile_mu) ul_mutex_unlock(handle->compile_mu);
      if (out_summary && sum_cap > 0) {
        snprintf(out_summary, sum_cap, "Impossible de créer le dossier temporaire.");
      }
      return false;
    }

    bool staged = ul_project_stage_build_dir(&snap, assets, work_dir);
    if (staged && custom_tex) {
      char main_path[4096];
      staged = ul_path_join(main_path, sizeof(main_path), work_dir, "main.tex") &&
               ul_write_file(main_path, custom_tex, strlen(custom_tex));
    }
    if (!staged) {
      ul_project_free(&snap);
      ul_remove_tree(work_dir);
      if (handle->compile_mu) ul_mutex_unlock(handle->compile_mu);
      if (out_summary && sum_cap > 0) {
        snprintf(out_summary, sum_cap, "Impossible de préparer les fichiers LaTeX.");
      }
      return false;
    }
    int staged_doc_type = (int)snap.doc_type;
    ul_project_free(&snap);

    if (handle->active_build_dir[0] && strcmp(handle->active_build_dir, work_dir) != 0) {
      ul_remove_tree(handle->active_build_dir);
    }
    snprintf(handle->active_build_dir, sizeof(handle->active_build_dir), "%s", work_dir);
    handle->active_build_doc_type = staged_doc_type;
    snprintf(handle->active_build_assets, sizeof(handle->active_build_assets), "%s", assets);
  }

  UlCompileResult res = {0};
  bool ok = ul_compile_project_dir(work_dir, prefer_lualatex, 60000, nullptr, &res);

  if (out_compiler_kind) *out_compiler_kind = (int)res.used_compiler;
  if (out_summary && sum_cap > 0) snprintf(out_summary, sum_cap, "%s", res.summary);
  if (out_log && res.log) *out_log = dup_str(res.log);

  if (ok && res.pdf_path[0] && out_pdf_path && pdf_cap > 0) {
    snprintf(out_pdf_path, pdf_cap, "%s", res.pdf_path);
  }

  if (handle->compile_mu) ul_mutex_unlock(handle->compile_mu);
  ul_compile_result_free(&res);
  return ok;
}

bool ulc_compile_pdf(UlStudioHandle *handle,
                     bool prefer_lualatex,
                     char *out_pdf_path,
                     size_t pdf_cap,
                     char *out_summary,
                     size_t sum_cap,
                     char **out_log,
                     int *out_compiler_kind) {
  return compile_internal(handle, nullptr, prefer_lualatex,
                          out_pdf_path, pdf_cap, out_summary, sum_cap, out_log, out_compiler_kind);
}

bool ulc_compile_custom_tex(UlStudioHandle *handle,
                            const char *custom_tex,
                            bool prefer_lualatex,
                            char *out_pdf_path,
                            size_t pdf_cap,
                            char *out_summary,
                            size_t sum_cap,
                            char **out_log,
                            int *out_compiler_kind) {
  if (!custom_tex) return false;
  return compile_internal(handle, custom_tex, prefer_lualatex,
                          out_pdf_path, pdf_cap, out_summary, sum_cap, out_log, out_compiler_kind);
}

bool ulc_open_folder(const char *path) {
  return ul_open_folder(path);
}

void ulc_free_string(char *s) {
  free(s);
}
