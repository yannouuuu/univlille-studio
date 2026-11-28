#ifndef ULILLE_BUILD_TECTONIC_H
#define ULILLE_BUILD_TECTONIC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
  UL_COMPILER_NONE = 0,
  UL_COMPILER_TECTONIC = 1,
  UL_COMPILER_LUALATEX = 2
} UlCompilerKind;

typedef struct {
  UlCompilerKind kind;
  char path[4096];
} UlCompilerInfo;

typedef struct {
  bool ok;
  UlCompilerKind used_compiler;
  int exit_code;
  bool timed_out;
  bool cancelled;
  char pdf_path[4096];
  char summary[256];
  char *log; /* alloue via malloc */
} UlCompileResult;

UlCompilerInfo ul_detect_compiler(bool prefer_lualatex);
UlCompilerInfo ul_detect_tectonic_only(void);
UlCompilerInfo ul_detect_lualatex_only(void);

bool ul_compile_project_dir(const char *work_dir, bool prefer_lualatex,
                            uint32_t timeout_ms, volatile const bool *cancel_flag,
                            UlCompileResult *out);
void ul_compile_result_free(UlCompileResult *res);

#endif
