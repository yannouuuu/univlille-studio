#ifndef ULILLE_CAPI_H
#define ULILLE_CAPI_H

#include <stdbool.h>
#include <stddef.h>

#if defined(_WIN32)
  #if defined(ULILLE_CAPI_BUILD_DLL)
    #define UL_CAPI __declspec(dllexport)
  #elif defined(ULILLE_CAPI_USE_DLL)
    #define UL_CAPI __declspec(dllimport)
  #else
    #define UL_CAPI
  #endif
#else
  #define UL_CAPI __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UlStudioHandle UlStudioHandle;

/* Lifecycle */
UL_CAPI UlStudioHandle *ulc_create(const char *assets_override);
UL_CAPI void ulc_destroy(UlStudioHandle *handle);

/* Static metadata (do NOT free returned pointers) */
UL_CAPI const char *ulc_version(void);
UL_CAPI const char *ulc_disclaimer(void);
UL_CAPI const char *ulc_assets_root(const UlStudioHandle *handle);
UL_CAPI const char *ulc_detect_compiler_name(bool prefer_lualatex);

/* Project & UI state as UTF-8 JSON (free returned string with ulc_free_string) */
UL_CAPI char *ulc_get_state_json(UlStudioHandle *handle);
UL_CAPI bool ulc_set_state_json(UlStudioHandle *handle, const char *json_str);

/* High-level mutations */
UL_CAPI void ulc_reset_content(UlStudioHandle *handle, int doc_type, int lang);
UL_CAPI void ulc_apply_preset(UlStudioHandle *handle, int preset_id);

/* Persistence (last-project.json) */
UL_CAPI bool ulc_persist_save(UlStudioHandle *handle);
UL_CAPI bool ulc_persist_load(UlStudioHandle *handle);

/* Generation & exports */
UL_CAPI char *ulc_generate_main_tex(UlStudioHandle *handle);
UL_CAPI bool ulc_export_dir(UlStudioHandle *handle, const char *dst_dir);
UL_CAPI bool ulc_export_zip(UlStudioHandle *handle, const char *zip_path);
UL_CAPI bool ulc_copy_file(const char *src_path, const char *dst_path);

/* Thread-safe synchronous compilation in an isolated temporary directory.
 * Returns true if PDF generation succeeded. If out_log != NULL, *out_log must
 * be freed via ulc_free_string(). out_compiler_kind receives:
 * 0 = none, 1 = tectonic, 2 = lualatex. */
UL_CAPI bool ulc_compile_pdf(UlStudioHandle *handle,
                             bool prefer_lualatex,
                             char *out_pdf_path,
                             size_t pdf_cap,
                             char *out_summary,
                             size_t sum_cap,
                             char **out_log,
                             int *out_compiler_kind);

/* Compiles arbitrary expert LaTeX source (`custom_tex`) inside the handle's
 * incremental staging directory, preserving asset paths and style packages. */
UL_CAPI bool ulc_compile_custom_tex(UlStudioHandle *handle,
                                    const char *custom_tex,
                                    bool prefer_lualatex,
                                    char *out_pdf_path,
                                    size_t pdf_cap,
                                    char *out_summary,
                                    size_t sum_cap,
                                    char **out_log,
                                    int *out_compiler_kind);

UL_CAPI bool ulc_open_folder(const char *path);
UL_CAPI void ulc_free_string(char *s);

#ifdef __cplusplus
}
#endif

#endif /* ULILLE_CAPI_H */
