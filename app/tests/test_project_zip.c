#include "build/tectonic.h"
#include "export/zip.h"
#include "io/paths.h"
#include "latex/project.h"
#include "miniz.h"
#include "platform/platform.h"
#include "state.h"
#include "test_assert.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool unzip_archive(const char *zip_path, const char *dst_dir) {
  mz_zip_archive zip;
  memset(&zip, 0, sizeof(zip));
  if (!mz_zip_reader_init_file(&zip, zip_path, 0)) return false;
  mz_uint n = mz_zip_reader_get_num_files(&zip);
  bool ok = true;
  for (mz_uint i = 0; i < n; i++) {
    mz_zip_archive_file_stat st;
    if (!mz_zip_reader_file_stat(&zip, i, &st)) { ok = false; break; }
    if (mz_zip_reader_is_file_a_directory(&zip, i)) continue;
    char out_path[4096];
    if (!ul_path_join(out_path, sizeof(out_path), dst_dir, st.m_filename)) {
      ok = false; break;
    }
    char dir[4096];
    if (ul_path_dirname(out_path, dir, sizeof(dir))) ul_mkdir_p(dir);
    if (!mz_zip_reader_extract_to_file(&zip, i, out_path, 0)) {
      ok = false; break;
    }
  }
  mz_zip_reader_end(&zip);
  return ok;
}

int main(void) {
  char assets_root[4096];
  bool found = ul_find_assets_root(ULILLE_SOURCE_ROOT, assets_root, sizeof(assets_root));
  UL_CHECK(found);

  char tmp[4096];
  UL_CHECK(ul_make_temp_dir("ulille-zip-test", tmp, sizeof(tmp)));

  UlCompilerInfo tec = ul_detect_tectonic_only();
  UlDocType types[] = {
    UL_DOC_RAPPORT,
    UL_DOC_LETTRE,
    UL_DOC_COMPTE_RENDU,
    UL_DOC_PRESENTATION
  };

  for (size_t i = 0; i < 4; i++) {
    UlProject p;
    ul_project_init(&p);
    ul_project_reset_content(&p, types[i], i % 2 == 0 ? UL_LANG_FR : UL_LANG_EN);
    ul_style_apply_preset(&p.style,
        i == 0 ? UL_PRESET_INSTITUTIONNEL : (i == 1 ? UL_PRESET_SOBRE : UL_PRESET_CONTRASTE),
        (int)types[i]);

    char zip_path[4096], unzip_dir[4096];
    snprintf(zip_path, sizeof(zip_path), "%s/doc-%zu.zip", tmp, i);
    snprintf(unzip_dir, sizeof(unzip_dir), "%s/unzip-%zu", tmp, i);

    UL_CHECK(ul_project_export_zip(&p, assets_root, zip_path));
    UL_CHECK(ul_file_exists(zip_path));
    UL_CHECK(unzip_archive(zip_path, unzip_dir));

    char chk[4096];
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "main.tex") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "ulille-config.sty") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "latexmkrc") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "Makefile") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "README.md") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "LICENSES/GPL-3.0.txt") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "fonts/Marianne-Regular.otf") && ul_file_exists(chk));
    UL_CHECK(ul_path_join(chk, sizeof(chk), unzip_dir, "fonts/Spectral-Regular.ttf") && ul_file_exists(chk));

    if (tec.kind == UL_COMPILER_TECTONIC) {
      UlCompileResult cr = {0};
      bool ok = ul_compile_project_dir(unzip_dir, false, 120000, nullptr, &cr);
      if (!ok) {
        fprintf(stderr, "Tectonic fail type %zu: %s\n%s\n", i, cr.summary, cr.log ? cr.log : "");
      }
      UL_CHECK(ok);
      UL_CHECK(ul_file_exists(cr.pdf_path));
      ul_compile_result_free(&cr);
    }

    ul_project_free(&p);
  }

  ul_remove_tree(tmp);
  printf("PASS test_project_zip (tectonic=%s)\n",
         tec.kind == UL_COMPILER_TECTONIC ? "yes" : "skipped");
  return 0;
}
