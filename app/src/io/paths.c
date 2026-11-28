#include "io/paths.h"
#include "platform/platform.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool is_valid_assets_root(const char *dir) {
  if (!dir || !dir[0] || !ul_dir_exists(dir)) return false;
  char tex[4096], cfg[4096], img[4096], fonts[4096];
  if (!ul_path_join(tex, sizeof(tex), dir, "tex")) return false;
  if (!ul_path_join(cfg, sizeof(cfg), tex, "ulille-config.sty")) return false;
  if (!ul_path_join(img, sizeof(img), dir, "img")) return false;
  if (!ul_path_join(fonts, sizeof(fonts), dir, "fonts")) return false;
  return ul_file_exists(cfg) && ul_dir_exists(img) && ul_dir_exists(fonts);
}

static bool probe_upwards(const char *start_dir, char *out, size_t cap) {
  if (!start_dir || !start_dir[0]) return false;
  char cur[4096];
  int n = snprintf(cur, sizeof(cur), "%s", start_dir);
  if (n < 0 || (size_t)n >= sizeof(cur)) return false;
  ul_path_normalize(cur);

  for (int depth = 0; depth < 8; depth++) {
    if (is_valid_assets_root(cur)) {
      int w = snprintf(out, cap, "%s", cur);
      return w >= 0 && (size_t)w < cap;
    }
    char sub[4096];
    if (ul_path_join(sub, sizeof(sub), cur, "assets") && is_valid_assets_root(sub)) {
      int w = snprintf(out, cap, "%s", sub);
      return w >= 0 && (size_t)w < cap;
    }
    char parent[4096];
    if (!ul_path_dirname(cur, parent, sizeof(parent))) break;
    if (strcmp(parent, cur) == 0) break;
    snprintf(cur, sizeof(cur), "%s", parent);
  }
  return false;
}

bool ul_find_assets_root(const char *override_dir, char *out, size_t cap) {
  if (!out || cap == 0) return false;
  if (override_dir && override_dir[0] && is_valid_assets_root(override_dir)) {
    int n = snprintf(out, cap, "%s", override_dir);
    return n >= 0 && (size_t)n < cap;
  }
  const char *env = getenv("ULILLE_ASSETS_DIR");
  if (env && env[0] && is_valid_assets_root(env)) {
    int n = snprintf(out, cap, "%s", env);
    return n >= 0 && (size_t)n < cap;
  }
  char exe[4096];
  if (ul_exe_dir(exe, sizeof(exe))) {
    char cand[4096];
    if (ul_path_join(cand, sizeof(cand), exe, "assets") && is_valid_assets_root(cand)) {
      int n = snprintf(out, cap, "%s", cand);
      return n >= 0 && (size_t)n < cap;
    }
    if (ul_path_join(cand, sizeof(cand), exe, "../Resources/assets") &&
        is_valid_assets_root(cand)) {
      int n = snprintf(out, cap, "%s", cand);
      return n >= 0 && (size_t)n < cap;
    }
    if (probe_upwards(exe, out, cap)) return true;
  }
  char cwd[4096];
  if (ul_getcwd(cwd, sizeof(cwd)) && probe_upwards(cwd, out, cap)) {
    return true;
  }
  return false;
}

void ul_slugify(const char *title, char *out, size_t cap) {
  if (!out || cap == 0) return;
  size_t w = 0;
  bool last_dash = true;
  if (title) {
    for (const unsigned char *p = (const unsigned char *)title;
         *p && w + 1 < cap; p++) {
      unsigned char c = *p;
      if (isalnum(c)) {
        out[w++] = (char)tolower(c);
        last_dash = false;
      } else if (c == 0xC3 && p[1] != '\0') {
        /* Translitteration basique UTF-8 Latin-1 */
        unsigned char n = p[1];
        char rep = '\0';
        if (n >= 0x80 && n <= 0x85) rep = 'a';
        else if (n >= 0xA0 && n <= 0xA5) rep = 'a';
        else if (n == 0x87 || n == 0xA7) rep = 'c';
        else if (n >= 0x88 && n <= 0x8B) rep = 'e';
        else if (n >= 0xA8 && n <= 0xAB) rep = 'e';
        else if (n >= 0x8C && n <= 0x8F) rep = 'i';
        else if (n >= 0xAC && n <= 0xAF) rep = 'i';
        else if (n >= 0x92 && n <= 0x96) rep = 'o';
        else if (n >= 0xB2 && n <= 0xB6) rep = 'o';
        else if (n >= 0x99 && n <= 0x9C) rep = 'u';
        else if (n >= 0xB9 && n <= 0xBC) rep = 'u';
        if (rep) {
          out[w++] = rep;
          last_dash = false;
          p++;
          continue;
        }
      } else if (!last_dash) {
        out[w++] = '-';
        last_dash = true;
      }
    }
  }
  while (w > 0 && out[w - 1] == '-') w--;
  if (w == 0) {
    snprintf(out, cap, "document-ulille");
  } else {
    out[w] = '\0';
  }
}
