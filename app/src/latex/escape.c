#include "latex/escape.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
  char *data;
  size_t len;
  size_t cap;
} EscBuf;

static bool esc_grow(EscBuf *b, size_t add) {
  if (b->len + add + 1 <= b->cap) return true;
  size_t ncap = b->cap ? b->cap * 2 : 128;
  while (ncap < b->len + add + 1) ncap *= 2;
  char *nb = realloc(b->data, ncap);
  if (!nb) return false;
  b->data = nb;
  b->cap = ncap;
  return true;
}

static void esc_append(EscBuf *b, const char *s, size_t n) {
  if (!esc_grow(b, n)) return;
  memcpy(b->data + b->len, s, n);
  b->len += n;
  b->data[b->len] = '\0';
}

static void esc_append_cstr(EscBuf *b, const char *s) {
  esc_append(b, s, strlen(s));
}

static void esc_char(EscBuf *b, char c) {
  switch (c) {
    case '\\': esc_append_cstr(b, "\\textbackslash{}"); break;
    case '{':  esc_append_cstr(b, "\\{"); break;
    case '}':  esc_append_cstr(b, "\\}"); break;
    case '$':  esc_append_cstr(b, "\\$"); break;
    case '&':  esc_append_cstr(b, "\\&"); break;
    case '#':  esc_append_cstr(b, "\\#"); break;
    case '_':  esc_append_cstr(b, "\\_"); break;
    case '%':  esc_append_cstr(b, "\\%"); break;
    case '~':  esc_append_cstr(b, "\\textasciitilde{}"); break;
    case '^':  esc_append_cstr(b, "\\textasciicircum{}"); break;
    default:   esc_append(b, &c, 1); break;
  }
}

static char *esc_finish(EscBuf *b) {
  if (!b->data) {
    char *empty = malloc(1);
    if (empty) empty[0] = '\0';
    return empty;
  }
  return b->data;
}

char *ul_latex_escape(const char *input) {
  EscBuf b = {0};
  if (input) {
    for (const char *p = input; *p; p++) {
      if (*p == '\r') continue;
      esc_char(&b, *p);
    }
  }
  return esc_finish(&b);
}

char *ul_latex_escape_allow_today(const char *input) {
  EscBuf b = {0};
  if (input) {
    for (const char *p = input; *p;) {
      if (*p == '\r') {
        p++;
        continue;
      }
      if (strncmp(p, "\\today", 6) == 0 &&
          (p[6] == '\0' || p[6] == ' ' || p[6] == ',' || p[6] == '.')) {
        esc_append_cstr(&b, "\\today");
        p += 6;
        continue;
      }
      esc_char(&b, *p++);
    }
  }
  return esc_finish(&b);
}

char *ul_latex_escape_lines(const char *input) {
  EscBuf b = {0};
  if (input) {
    for (const char *p = input; *p; p++) {
      if (*p == '\r') continue;
      if (*p == '\n') {
        esc_append_cstr(&b, "\\\\\n");
      } else {
        esc_char(&b, *p);
      }
    }
  }
  return esc_finish(&b);
}

char *ul_latex_escape_paragraphs(const char *input) {
  EscBuf b = {0};
  if (input) {
    for (const char *p = input; *p; p++) {
      if (*p == '\r') continue;
      if (*p == '\n') {
        if (p[1] == '\n') {
          esc_append_cstr(&b, "\n\n");
          while (p[1] == '\n') p++;
        } else {
          esc_append_cstr(&b, "\n");
        }
      } else {
        esc_char(&b, *p);
      }
    }
  }
  return esc_finish(&b);
}
