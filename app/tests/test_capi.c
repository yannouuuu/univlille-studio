#include "capi/ulille_capi.h"
#include "platform/platform.h"
#include "test_assert.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  UlStudioHandle *h = ulc_create(ULILLE_SOURCE_ROOT);
  UL_CHECK(h != nullptr);
  UL_CHECK(strlen(ulc_version()) >= 5);
  UL_CHECK(strstr(ulc_disclaimer(), "Université de Lille") != nullptr);
  UL_CHECK(ul_dir_exists(ulc_assets_root(h)));

  char *json = ulc_get_state_json(h);
  UL_CHECK(json != nullptr);
  UL_CHECK(strstr(json, "\"doc_type\":\t\"rapport\"") != nullptr ||
           strstr(json, "\"doc_type\": \"rapport\"") != nullptr);
  UL_CHECK(strstr(json, "\"validation\"") != nullptr);
  ulc_free_string(json);

  ulc_reset_content(h, 2 /* COMPTE_RENDU */, 1 /* EN */);
  ulc_apply_preset(h, 2 /* CONTRASTE */);

  char *json2 = ulc_get_state_json(h);
  UL_CHECK(json2 != nullptr);
  UL_CHECK(strstr(json2, "compte-rendu") != nullptr);
  UL_CHECK(strstr(json2, "\"en\"") != nullptr);
  UL_CHECK(strstr(json2, "\"contraste\"") != nullptr);

  /* Test round-trip with ulc_set_state_json */
  UL_CHECK(ulc_set_state_json(h, json2));
  ulc_free_string(json2);

  char *tex = ulc_generate_main_tex(h);
  UL_CHECK(tex != nullptr);
  UL_CHECK(strstr(tex, "\\usepackage") != nullptr);
  UL_CHECK(strstr(tex, "fontdir=fonts") != nullptr);
  ulc_free_string(tex);

  char tmp[4096];
  UL_CHECK(ul_make_temp_dir("ulille-capi-test", tmp, sizeof(tmp)));

  char zip_path[4096];
  snprintf(zip_path, sizeof(zip_path), "%s/out.zip", tmp);
  UL_CHECK(ulc_export_zip(h, zip_path));
  UL_CHECK(ul_file_exists(zip_path));

  const char *comp = ulc_detect_compiler_name(false);
  if (strcmp(comp, "none") != 0) {
    char pdf_path[4096];
    char summary[256];
    char *log = nullptr;
    int kind = 0;
    bool ok = ulc_compile_pdf(h, false, pdf_path, sizeof(pdf_path),
                              summary, sizeof(summary), &log, &kind);
    UL_CHECK(ok);
    UL_CHECK(kind != 0);
    UL_CHECK(ul_file_exists(pdf_path));

    char copied_pdf[4096];
    snprintf(copied_pdf, sizeof(copied_pdf), "%s/copied.pdf", tmp);
    UL_CHECK(ulc_copy_file(pdf_path, copied_pdf));
    UL_CHECK(ul_file_exists(copied_pdf));
    ulc_free_string(log);

    /* Second warm compile reuses active_build_dir and intermediates cleanly. */
    ulc_apply_preset(h, 1 /* SOBRE */);
    log = nullptr;
    pdf_path[0] = '\0';
    bool ok_warm = ulc_compile_pdf(h, false, pdf_path, sizeof(pdf_path),
                                   summary, sizeof(summary), &log, &kind);
    UL_CHECK(ok_warm);
    UL_CHECK(ul_file_exists(pdf_path));
    ulc_free_string(log);

    /* Custom expert LaTeX compile reuses staging cleanly. */
    char *expert_tex = ulc_generate_main_tex(h);
    UL_CHECK(expert_tex != nullptr);
    log = nullptr;
    pdf_path[0] = '\0';
    bool ok_custom = ulc_compile_custom_tex(h, expert_tex, false, pdf_path, sizeof(pdf_path),
                                            summary, sizeof(summary), &log, &kind);
    UL_CHECK(ok_custom);
    UL_CHECK(ul_file_exists(pdf_path));
    ulc_free_string(expert_tex);
    ulc_free_string(log);
  }

  ul_remove_tree(tmp);
  ulc_destroy(h);
  printf("test_capi: PASS\n");
  return 0;
}
