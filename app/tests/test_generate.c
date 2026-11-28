#include "latex/generate.h"
#include "state.h"
#include "test_assert.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void assert_no_abs_paths(const char *tex) {
  UL_CHECK(strstr(tex, "/Users/") == nullptr);
  UL_CHECK(strstr(tex, "/home/") == nullptr);
  UL_CHECK(strstr(tex, "C:\\") == nullptr);
  UL_CHECK(strstr(tex, "C:/") == nullptr);
}

int main(void) {
  UlDocType types[] = {
    UL_DOC_RAPPORT,
    UL_DOC_LETTRE,
    UL_DOC_COMPTE_RENDU,
    UL_DOC_PRESENTATION
  };
  UlLanguage langs[] = {UL_LANG_FR, UL_LANG_EN};

  for (size_t ti = 0; ti < 4; ti++) {
    for (size_t li = 0; li < 2; li++) {
      UlProject p;
      ul_project_init(&p);
      ul_project_reset_content(&p, types[ti], langs[li]);
      ul_style_apply_preset(&p.style, UL_PRESET_INSTITUTIONNEL, (int)types[ti]);

      char *tex = ul_generate_main_tex(&p);
      UL_CHECK(tex != nullptr);
      UL_CHECK(strstr(tex, "\\graphicspath{{img/}}") != nullptr);
      UL_CHECK(strstr(tex, "fontdir=fonts") != nullptr);
      UL_CHECK(strstr(tex, "{ulille-config}") != nullptr);
      UL_CHECK(strstr(tex, langs[li] == UL_LANG_EN ? "\\selectlanguage{english}" : "\\selectlanguage{french}") != nullptr);
      assert_no_abs_paths(tex);

      if (types[ti] == UL_DOC_RAPPORT) {
        UL_CHECK(strstr(tex, "\\usepackage{ulille-rapport}") != nullptr);
        UL_CHECK(strstr(tex, "coverfond=") != nullptr);
      } else if (types[ti] == UL_DOC_LETTRE) {
        UL_CHECK(strstr(tex, "\\usepackage{ulille-lettre}") != nullptr);
        UL_CHECK(strstr(tex, "\\destinataire{") != nullptr);
      } else if (types[ti] == UL_DOC_COMPTE_RENDU) {
        UL_CHECK(strstr(tex, "\\usepackage{ulille-compte-rendu}") != nullptr);
        UL_CHECK(strstr(tex, "\\present") != nullptr);
      } else if (types[ti] == UL_DOC_PRESENTATION) {
        UL_CHECK(strstr(tex, "]{ulille-beamer}") != nullptr);
        UL_CHECK(strstr(tex, "\\begin{frame}") != nullptr);
      }

      free(tex);
      ul_project_free(&p);
    }
  }

  printf("PASS test_generate\n");
  return 0;
}
