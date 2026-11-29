#include "build/tectonic.h"
#include "platform/platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

UlCompilerInfo ul_detect_tectonic_only(void) {
  UlCompilerInfo info = {.kind = UL_COMPILER_NONE};
  if (getenv("ULILLE_DISABLE_TECTONIC")) return info;
  const char *override = getenv("ULILLE_TECTONIC");
  if (override && override[0] && ul_file_exists(override)) {
    info.kind = UL_COMPILER_TECTONIC;
    snprintf(info.path, sizeof(info.path), "%s", override);
    return info;
  }
  if (ul_find_in_path("tectonic", info.path, sizeof(info.path))) {
    info.kind = UL_COMPILER_TECTONIC;
    return info;
  }
#if defined(__APPLE__)
  const char *cands[] = {"/opt/homebrew/bin/tectonic", "/usr/local/bin/tectonic"};
  for (size_t i = 0; i < sizeof(cands) / sizeof(cands[0]); i++) {
    if (ul_file_exists(cands[i])) {
      info.kind = UL_COMPILER_TECTONIC;
      snprintf(info.path, sizeof(info.path), "%s", cands[i]);
      return info;
    }
  }
#endif
  return info;
}

UlCompilerInfo ul_detect_lualatex_only(void) {
  UlCompilerInfo info = {.kind = UL_COMPILER_NONE};
  if (getenv("ULILLE_DISABLE_LUALATEX")) return info;
  const char *override = getenv("ULILLE_LUALATEX");
  if (override && override[0] && ul_file_exists(override)) {
    info.kind = UL_COMPILER_LUALATEX;
    snprintf(info.path, sizeof(info.path), "%s", override);
    return info;
  }
#if defined(__APPLE__)
  /* TeX Live est dans /Library/TeX/texbin (prioritaire sur un eventuel MiKTeX dans /usr/local/bin). */
  if (ul_file_exists("/Library/TeX/texbin/lualatex")) {
    info.kind = UL_COMPILER_LUALATEX;
    snprintf(info.path, sizeof(info.path), "/Library/TeX/texbin/lualatex");
    return info;
  }
#endif
  if (ul_find_in_path("lualatex", info.path, sizeof(info.path))) {
    info.kind = UL_COMPILER_LUALATEX;
    return info;
  }
  return info;
}

UlCompilerInfo ul_detect_compiler(bool prefer_lualatex) {
  if (prefer_lualatex) {
    UlCompilerInfo lua = ul_detect_lualatex_only();
    if (lua.kind != UL_COMPILER_NONE) return lua;
    return ul_detect_tectonic_only();
  }
  UlCompilerInfo tec = ul_detect_tectonic_only();
  if (tec.kind != UL_COMPILER_NONE) return tec;
  return ul_detect_lualatex_only();
}

static void extract_error_summary(const char *log, char *out, size_t cap) {
  if (!log || !log[0]) {
    snprintf(out, cap, "Échec de compilation LaTeX sans détail.");
    return;
  }
  const char *bang = strstr(log, "\n! ");
  if (!bang && log[0] == '!') bang = log;
  else if (bang) bang++;
  const char *err = bang ? bang : strstr(log, "error:");
  if (!err) err = strstr(log, "Error:");
  if (!err) {
    snprintf(out, cap, "Erreur de compilation LaTeX (voir le journal).");
    return;
  }
  size_t i = 0;
  while (err[i] && err[i] != '\n' && err[i] != '\r' && i + 1 < cap) {
    out[i] = err[i];
    i++;
  }
  out[i] = '\0';
}

bool ul_compile_project_dir(const char *work_dir, bool prefer_lualatex,
                            uint32_t timeout_ms, volatile const bool *cancel_flag,
                            UlCompileResult *out) {
  if (!work_dir || !out) return false;
  memset(out, 0, sizeof(*out));
  out->exit_code = -1;

  UlCompilerInfo comp = ul_detect_compiler(prefer_lualatex);
  if (comp.kind == UL_COMPILER_NONE) {
    snprintf(out->summary, sizeof(out->summary),
             "Tectonic et LuaLaTeX introuvables. Installez Tectonic ou TeX Live.");
    return false;
  }
  out->used_compiler = comp.kind;

  uint32_t eff_timeout = timeout_ms > 0 ? timeout_ms : 120000u;
  UlSpawnResult sp = {0};

  if (comp.kind == UL_COMPILER_TECTONIC) {
    const char *argv[] = {comp.path, "-X", "compile", "main.tex", "--keep-logs", "--keep-intermediates", nullptr};
    UlSpawnOpts opts = {
      .exe = comp.path,
      .argv = argv,
      .cwd = work_dir,
      .timeout_ms = eff_timeout,
      .cancel_flag = cancel_flag,
    };
    ul_spawn(&opts, &sp);
  } else {
    const char *argv[] = {comp.path, "-interaction=nonstopmode", "-halt-on-error", "main.tex", nullptr};
    UlSpawnOpts opts = {
      .exe = comp.path,
      .argv = argv,
      .cwd = work_dir,
      .timeout_ms = eff_timeout,
      .cancel_flag = cancel_flag,
    };
    /* Deux passes pour table des matieres / references */
    if (ul_spawn(&opts, &sp)) {
      ul_spawn_result_free(&sp);
      ul_spawn(&opts, &sp);
    }
  }

  out->exit_code = sp.exit_code;
  out->timed_out = sp.timed_out;
  out->cancelled = sp.cancelled;
  out->log = sp.output; /* transfert propriete */

  char pdf[4096];
  if (ul_path_join(pdf, sizeof(pdf), work_dir, "main.pdf") &&
      !sp.timed_out && !sp.cancelled && sp.exit_code == 0 && ul_file_exists(pdf)) {
    out->ok = true;
    snprintf(out->pdf_path, sizeof(out->pdf_path), "%s", pdf);
    snprintf(out->summary, sizeof(out->summary), "Compilation réussie (%s).",
             comp.kind == UL_COMPILER_TECTONIC ? "Tectonic" : "LuaLaTeX");
    return true;
  }

  if (sp.timed_out) {
    snprintf(out->summary, sizeof(out->summary), "Compilation interrompue (délai dépassé).");
  } else if (sp.cancelled) {
    snprintf(out->summary, sizeof(out->summary), "Compilation annulée.");
  } else {
    extract_error_summary(out->log, out->summary, sizeof(out->summary));
  }
  return false;
}

void ul_compile_result_free(UlCompileResult *res) {
  if (!res) return;
  free(res->log);
  res->log = nullptr;
}
