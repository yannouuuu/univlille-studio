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

static bool is_hex_digit_char(char c) {
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static char upper_hex_char(char c) {
  return (c >= 'a' && c <= 'f') ? (char)(c - 'a' + 'A') : c;
}

static bool extract_hex6(const char *s, size_t len, char out[7]) {
  if (len > 0 && s[0] == '#') {
    s++;
    len--;
  }
  if (len != 6) return false;
  for (size_t i = 0; i < 6; i++) {
    if (!is_hex_digit_char(s[i])) return false;
    out[i] = upper_hex_char(s[i]);
  }
  out[6] = '\0';
  return true;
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
    if (p + 16 <= end && memcmp(p, "[color=#", 8) == 0 && p[14] == ']') {
      char hex[7];
      if (extract_hex6(p + 8, 6, hex)) {
        const char *close = find_closing(p + 15, "[/color]", 8, end);
        if (close) {
          esc_append_cstr(b, "\\textcolor[HTML]{");
          esc_append_cstr(b, hex);
          esc_append_cstr(b, "}{");
          append_rich_span(b, p + 15, close);
          esc_append_cstr(b, "}");
          p = close + 8;
          continue;
        }
      }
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
    if (p + 4 <= end && memcmp(p, "__", 2) == 0) {
      const char *close = find_closing(p + 2, "__", 2, end);
      if (close) {
        esc_append_cstr(b, "\\underline{");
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

static bool parse_ascii_double(const char *s, size_t len, double *out) {
  if (!s || len == 0) return false;
  double int_part = 0.0;
  double frac_part = 0.0;
  double frac_div = 1.0;
  bool seen_dot = false;
  bool seen_digit = false;
  for (size_t i = 0; i < len; i++) {
    char c = s[i];
    if (c >= '0' && c <= '9') {
      seen_digit = true;
      int d = c - '0';
      if (seen_dot) {
        frac_div *= 10.0;
        frac_part += (double)d / frac_div;
      } else {
        int_part = int_part * 10.0 + (double)d;
      }
    } else if (c == '.' && !seen_dot) {
      seen_dot = true;
    } else {
      return false;
    }
  }
  if (!seen_digit) return false;
  *out = int_part + frac_part;
  return true;
}

static void append_hundredths(EscBuf *b, double v) {
  int h = (int)(v * 100.0 + 0.5);
  if (h < 0) h = 0;
  char buf[16];
  int whole = h / 100;
  int rem = h % 100;
  buf[0] = (char)('0' + (whole % 10));
  buf[1] = '.';
  buf[2] = (char)('0' + (rem / 10));
  buf[3] = (char)('0' + (rem % 10));
  buf[4] = '\0';
  esc_append_cstr(b, buf);
}

static bool try_append_canvas_block_tikz(EscBuf *b, const char *line, size_t len) {
  if (!line || len < 10 || memcmp(line, "@@block(", 8) != 0) return false;
  const char *paren_close = memchr(line + 8, ')', len - 8);
  if (!paren_close) return false;

  double x = 0.50;
  double y = 0.25;
  double w = 0.36;
  char bg[7] = "FAF0E1";
  char fg[7] = "000037";

  const char *opt = line + 8;
  while (opt < paren_close) {
    const char *comma = memchr(opt, ',', (size_t)(paren_close - opt));
    const char *seg_end = comma ? comma : paren_close;
    const char *eq = memchr(opt, '=', (size_t)(seg_end - opt));
    if (eq) {
      size_t klen = (size_t)(eq - opt);
      const char *val = eq + 1;
      size_t vlen = (size_t)(seg_end - val);
      double num = 0.0;
      if (klen == 1 && opt[0] == 'x' && parse_ascii_double(val, vlen, &num)) {
        if (num < 0.02) num = 0.02;
        if (num > 0.92) num = 0.92;
        x = num;
      } else if (klen == 1 && opt[0] == 'y' && parse_ascii_double(val, vlen, &num)) {
        if (num < 0.02) num = 0.02;
        if (num > 0.92) num = 0.92;
        y = num;
      } else if (klen == 1 && opt[0] == 'w' && parse_ascii_double(val, vlen, &num)) {
        if (num < 0.15) num = 0.15;
        if (num > 0.90) num = 0.90;
        w = num;
      } else if (klen == 2 && memcmp(opt, "bg", 2) == 0) {
        (void)extract_hex6(val, vlen, bg);
      } else if (klen == 2 && memcmp(opt, "fg", 2) == 0) {
        (void)extract_hex6(val, vlen, fg);
      }
    }
    opt = comma ? comma + 1 : paren_close;
  }

  const char *text_start = paren_close + 1;
  while (text_start < line + len && *text_start == ' ') text_start++;
  const char *text_end = line + len;
  while (text_end > text_start && (text_end[-1] == '\r' || text_end[-1] == ' ')) text_end--;
  if ((size_t)(text_end - text_start) >= 2 && memcmp(text_end - 2, "@@", 2) == 0) {
    text_end -= 2;
  }

  esc_append_cstr(b, "\\definecolor{ulblkbg}{HTML}{");
  esc_append_cstr(b, bg);
  esc_append_cstr(b, "}%\n\\definecolor{ulblkfg}{HTML}{");
  esc_append_cstr(b, fg);
  esc_append_cstr(b, "}%\n\\begin{tikzpicture}[remember picture,overlay]\n  \\node[anchor=north west, inner sep=8pt, rounded corners=4pt, fill=ulblkbg, text=ulblkfg, text width=");
  append_hundredths(b, w);
  esc_append_cstr(b, "\\paperwidth, align=left] at ([xshift=");
  append_hundredths(b, x);
  esc_append_cstr(b, "\\paperwidth, yshift=-");
  append_hundredths(b, y);
  esc_append_cstr(b, "\\paperheight]current page.north west) {");
  append_rich_span(b, text_start, text_end);
  esc_append_cstr(b, "};\n\\end{tikzpicture}\n");
  return true;
}

char *ul_latex_escape_canvas_block(const char *line) {
  if (!line) return nullptr;
  EscBuf b = {0};
  if (!try_append_canvas_block_tikz(&b, line, strlen(line))) {
    free(b.data);
    return nullptr;
  }
  return esc_finish(&b);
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
    } else if (len >= 10 && memcmp(p, "@@block(", 8) == 0) {
      close_rich_block(&b, &block);
      if (!try_append_canvas_block_tikz(&b, p, len)) {
        append_rich_span(&b, p, p + len);
        esc_append_cstr(&b, "\n");
      } else {
        esc_append_cstr(&b, "\n");
      }
      prev_blank = true;
    } else if (len >= 9 && memcmp(p, "::center ", 9) == 0) {
      close_rich_block(&b, &block);
      esc_append_cstr(&b, "\\begin{center}\n");
      append_rich_span(&b, p + 9, p + len);
      esc_append_cstr(&b, "\n\\end{center}\n\n");
      prev_blank = true;
    } else if (len >= 8 && memcmp(p, "::right ", 8) == 0) {
      close_rich_block(&b, &block);
      esc_append_cstr(&b, "\\begin{flushright}\n");
      append_rich_span(&b, p + 8, p + len);
      esc_append_cstr(&b, "\n\\end{flushright}\n\n");
      prev_blank = true;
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
