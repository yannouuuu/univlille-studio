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

static const char *find_closing(const char *start, const char *delim, size_t dlen, const char *end) {
  for (const char *p = start; p + dlen <= end; p++) {
    if (memcmp(p, delim, dlen) == 0 && p > start) {
      return p;
    }
  }
  return nullptr;
}

static void append_rich_span(EscBuf *b, const char *start, const char *end) {
  for (const char *p = start; p < end;) {
    if (*p == '\r') {
      p++;
      continue;
    }
    if (p + 4 <= end && memcmp(p, "**", 2) == 0) {
      const char *close = find_closing(p + 2, "**", 2, end);
      if (close) {
        esc_append_cstr(b, "\\textbf{");
        append_rich_span(b, p + 2, close);
        esc_append_cstr(b, "}");
        p = close + 2;
        continue;
      }
    }
    if (p + 4 <= end && memcmp(p, "==", 2) == 0) {
      const char *close = find_closing(p + 2, "==", 2, end);
      if (close) {
        esc_append_cstr(b, "\\surligne{");
        append_rich_span(b, p + 2, close);
        esc_append_cstr(b, "}");
        p = close + 2;
        continue;
      }
    }
    if (p + 4 <= end && memcmp(p, "!!", 2) == 0) {
      const char *close = find_closing(p + 2, "!!", 2, end);
      if (close) {
        esc_append_cstr(b, "\\colorie{");
        append_rich_span(b, p + 2, close);
        esc_append_cstr(b, "}");
        p = close + 2;
        continue;
      }
    }
    if (p + 3 <= end && *p == '*') {
      const char *close = find_closing(p + 1, "*", 1, end);
      if (close) {
        esc_append_cstr(b, "\\textit{");
        append_rich_span(b, p + 1, close);
        esc_append_cstr(b, "}");
        p = close + 1;
        continue;
      }
    }
    if (p + 3 <= end && *p == '`') {
      const char *close = find_closing(p + 1, "`", 1, end);
      if (close) {
        esc_append_cstr(b, "\\texttt{");
        for (const char *q = p + 1; q < close; q++) {
          if (*q != '\r') esc_char(b, *q);
        }
        esc_append_cstr(b, "}");
        p = close + 1;
        continue;
      }
    }
    esc_char(b, *p++);
  }
}

char *ul_latex_escape_rich_inline(const char *input) {
  EscBuf b = {0};
  if (input) {
    append_rich_span(&b, input, input + strlen(input));
  }
  return esc_finish(&b);
}

static bool match_ordered_item(const char *line, size_t len, const char **content_out) {
  size_t i = 0;
  while (i < len && line[i] >= '0' && line[i] <= '9') i++;
  if (i > 0 && i + 1 < len && line[i] == '.' && line[i + 1] == ' ') {
    *content_out = line + i + 2;
    return true;
  }
  return false;
}

typedef enum {
  RICH_NONE = 0,
  RICH_ITEMIZE,
  RICH_ENUMERATE,
  RICH_QUOTE,
} RichBlockKind;

static void close_rich_block(EscBuf *b, RichBlockKind *kind) {
  if (*kind == RICH_ITEMIZE) esc_append_cstr(b, "\\end{itemize}\n\n");
  else if (*kind == RICH_ENUMERATE) esc_append_cstr(b, "\\end{enumerate}\n\n");
  else if (*kind == RICH_QUOTE) esc_append_cstr(b, "\\end{quote}\n\n");
  *kind = RICH_NONE;
}

char *ul_latex_escape_rich_body(const char *input) {
  EscBuf b = {0};
  if (!input) return esc_finish(&b);

  RichBlockKind block = RICH_NONE;
  const char *p = input;
  bool prev_blank = true;

  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t len = nl ? (size_t)(nl - p) : strlen(p);
    while (len > 0 && p[len - 1] == '\r') len--;

    size_t trim = len;
    while (trim > 0 && (p[trim - 1] == ' ' || p[trim - 1] == '\t')) trim--;

    if (trim == 0) {
      close_rich_block(&b, &block);
      if (!prev_blank) {
        esc_append_cstr(&b, "\n");
        prev_blank = true;
      }
    } else if (len >= 4 && memcmp(p, "### ", 4) == 0) {
      close_rich_block(&b, &block);
      esc_append_cstr(&b, "\\subsection*{");
      append_rich_span(&b, p + 4, p + len);
      esc_append_cstr(&b, "}\n\n");
      prev_blank = true;
    } else if (len >= 2 && (memcmp(p, "- ", 2) == 0 || memcmp(p, "* ", 2) == 0)) {
      if (block != RICH_ITEMIZE) {
        close_rich_block(&b, &block);
        esc_append_cstr(&b, "\\begin{itemize}\n");
        block = RICH_ITEMIZE;
      }
      esc_append_cstr(&b, "  \\item ");
      append_rich_span(&b, p + 2, p + len);
      esc_append_cstr(&b, "\n");
      prev_blank = false;
    } else {
      const char *ord_content = nullptr;
      if (match_ordered_item(p, len, &ord_content)) {
        if (block != RICH_ENUMERATE) {
          close_rich_block(&b, &block);
          esc_append_cstr(&b, "\\begin{enumerate}\n");
          block = RICH_ENUMERATE;
        }
        esc_append_cstr(&b, "  \\item ");
        append_rich_span(&b, ord_content, p + len);
        esc_append_cstr(&b, "\n");
        prev_blank = false;
      } else if (len >= 2 && memcmp(p, "> ", 2) == 0) {
        if (block != RICH_QUOTE) {
          close_rich_block(&b, &block);
          esc_append_cstr(&b, "\\begin{quote}\n");
          block = RICH_QUOTE;
        }
        append_rich_span(&b, p + 2, p + len);
        esc_append_cstr(&b, "\n");
        prev_blank = false;
      } else {
        close_rich_block(&b, &block);
        append_rich_span(&b, p, p + len);
        esc_append_cstr(&b, "\n");
        prev_blank = false;
      }
    }

    if (!nl) break;
    p = nl + 1;
  }

  close_rich_block(&b, &block);
  return esc_finish(&b);
}
