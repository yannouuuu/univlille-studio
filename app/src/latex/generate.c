#include "latex/generate.h"
#include "latex/escape.h"
#include "version.h"

#include <cilo/dsl.h>
#include <stdarg.h>
#include <stddefer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  cilo_arena arena;
  char *buf;
  size_t len;
  size_t cap;
} TexOut;

static void out_append(TexOut *o, const char *s, size_t n) {
  if (n == 0) return;
  if (o->len + n + 1 > o->cap) {
    size_t ncap = o->cap ? o->cap * 2 : 4096;
    while (ncap < o->len + n + 1) ncap *= 2;
    char *nb = cilo_arena_alloc(&o->arena, ncap, 8);
    if (o->buf && o->len > 0) memcpy(nb, o->buf, o->len);
    o->buf = nb;
    o->cap = ncap;
  }
  memcpy(o->buf + o->len, s, n);
  o->len += n;
  o->buf[o->len] = '\0';
}

static void out_fmt(TexOut *o, const char *fmt, ...) {
  char stack_buf[1024];
  va_list ap;
  va_start(ap, fmt);
  va_list ap2;
  va_copy(ap2, ap);
  int need = vsnprintf(stack_buf, sizeof(stack_buf), fmt, ap);
  va_end(ap);
  if (need < 0) {
    va_end(ap2);
    return;
  }
  if ((size_t)need < sizeof(stack_buf)) {
    va_end(ap2);
    out_append(o, stack_buf, (size_t)need);
    return;
  }
  char *tmp = cilo_arena_alloc(&o->arena, (size_t)need + 1, 1);
  vsnprintf(tmp, (size_t)need + 1, fmt, ap2);
  va_end(ap2);
  out_append(o, tmp, (size_t)need);
}

static const char *hex_bare(const char *hex) {
  if (!hex) return "000000";
  return (hex[0] == '#') ? hex + 1 : hex;
}

static void emit_config_preamble(TexOut *o, const UlProject *p) {
  const UlStyleConfig *s = &p->style;
  bool logo_no_border = (p->doc_type == UL_DOC_LETTRE);
  bool cover_no_border = (p->doc_type == UL_DOC_RAPPORT);

  out_fmt(o, "\\usepackage{graphicx}\n");
  out_fmt(o, "\\graphicspath{{img/}}\n");
  out_fmt(o, "\\usepackage[\n");
  out_fmt(o, "  fontdir=fonts,\n");
  out_fmt(o, "  logo=%s,\n", ul_logo_filename(s->logo_variant, logo_no_border));
  out_fmt(o, "  coverlogo=%s,\n", ul_logo_filename(s->cover_logo_variant, cover_no_border));
  out_fmt(o, "  logoheight=%.2fcm,\n", s->logo_height_cm > 0.2f ? s->logo_height_cm : 2.5f);
  out_fmt(o, "  fond=%s,\n", hex_bare(s->fond));
  out_fmt(o, "  texte=%s,\n", hex_bare(s->texte));
  out_fmt(o, "  structure=%s,\n", hex_bare(s->structure));
  out_fmt(o, "  accent=%s,\n", hex_bare(s->accent));
  out_fmt(o, "  surligneur=%s,\n", hex_bare(s->surligneur));
  out_fmt(o, "  liens=%s,\n", hex_bare(s->liens));
  if (p->doc_type == UL_DOC_RAPPORT) {
    out_fmt(o, "  coverfond=%s,\n", hex_bare(s->cover_fond));
    out_fmt(o, "  coverbloc=%s,\n", hex_bare(s->cover_bloc));
    out_fmt(o, "  covertexte=%s,\n", hex_bare(s->cover_texte));
  }
  out_fmt(o, "  mainfont=%s,\n", ul_font_name(s->main_font));
  out_fmt(o, "  sansfont=%s,\n", ul_font_name(s->sans_font));
  out_fmt(o, "  linespread=%.2f\n", s->linespread >= 0.9f ? s->linespread : 1.2f);
  out_fmt(o, "]{ulille-config}\n");
}

static void gen_rapport(TexOut *o, const UlProject *p) {
  const char *side = p->style.twoside ? "twoside" : "oneside";
  out_fmt(o, "\\documentclass[fontsize=%dpt,%s,parskip=half]{scrreprt}\n",
          p->style.font_size_pt, side);
  emit_config_preamble(o, p);
  out_fmt(o, "\\usepackage{ulille-rapport}\n\n");

  char *subj = ul_latex_escape(ul_str_or(p->report_subject,
      p->language == UL_LANG_EN ? "Report" : "Rapport"));
  char *title = ul_latex_escape(ul_str_or(p->title, "Document"));
  char *sub = ul_latex_escape(ul_str_or(p->subtitle, ""));
  char *auth = ul_latex_escape(ul_str_or(p->author, ""));
  char *dir = ul_latex_escape(ul_str_or(p->direction, ""));
  char *dt = ul_latex_escape_allow_today(ul_str_or(p->date, "\\today"));
  defer { free(subj); free(title); free(sub); free(auth); free(dir); free(dt); }

  out_fmt(o, "\\subject{%s}\n", subj);
  out_fmt(o, "\\title{%s}\n", title);
  if (sub[0]) out_fmt(o, "\\subtitle{%s}\n", sub);
  out_fmt(o, "\\author{%s}\n", auth);
  if (dt[0]) out_fmt(o, "\\date{%s}\n", dt);
  if (dir[0]) out_fmt(o, "\\direction{%s}\n", dir);

  out_fmt(o, "\n\\begin{document}\n");
  out_fmt(o, "\\selectlanguage{%s}\n\n", ul_language_babel(p->language));
  out_fmt(o, "\\maketitle\n");
  out_fmt(o, "\\pagecolor{ULilleFond}\n\n");
  if (p->report_toc) out_fmt(o, "\\tableofcontents\n\n");

  for (size_t i = 0; i < p->report_section_count; i++) {
    char *st = ul_latex_escape(ul_str_or(p->report_sections[i].title, "Section"));
    char *sb = ul_latex_escape_rich_body(ul_str_or(p->report_sections[i].body, ""));
    out_fmt(o, "\\chapter{%s}\n\n%s\n\n", st, sb);
    free(st);
    free(sb);
  }
  out_fmt(o, "\\end{document}\n");
}

static void gen_lettre(TexOut *o, const UlProject *p) {
  const char *side = p->style.twoside ? "twoside" : "oneside";
  out_fmt(o, "\\documentclass[fontsize=%dpt,%s,parskip=half]{scrartcl}\n",
          p->style.font_size_pt, side);
  emit_config_preamble(o, p);
  out_fmt(o, "\\usepackage{ulille-lettre}\n\n");

  char *dir = ul_latex_escape_lines(ul_str_or(p->letter_direction, ""));
  char *emit = ul_latex_escape_lines(ul_str_or(p->letter_emitter, ""));
  char *addr = ul_latex_escape_lines(ul_str_or(p->letter_address, ""));
  char *rec = ul_latex_escape_lines(ul_str_or(p->letter_recipient, ""));
  char *ld = ul_latex_escape_allow_today(ul_str_or(p->letter_location_date, "Lille, \\today"));
  char *obj = ul_latex_escape(ul_str_or(p->letter_object, ""));
  char *body = ul_latex_escape_rich_body(ul_str_or(p->letter_body, ""));
  char *sig = ul_latex_escape_lines(ul_str_or(p->letter_signature, ""));
  defer {
    free(dir); free(emit); free(addr); free(rec);
    free(ld); free(obj); free(body); free(sig);
  }

  out_fmt(o, "\\direction{%%\n%s\n}\n\n", dir);
  out_fmt(o, "\\emetteur{%%\n%s\n}\n\n", emit);
  out_fmt(o, "\\adresse{%%\n%s\n}\n\n", addr);
  out_fmt(o, "\\destinataire{%%\n%s\n}\n\n", rec);
  out_fmt(o, "\\lieudate{%s}\n\n", ld);

  out_fmt(o, "\\begin{document}\n");
  out_fmt(o, "\\selectlanguage{%s}\n\n", ul_language_babel(p->language));
  const char *obj_label = (p->language == UL_LANG_EN) ? "Subject:" : "Objet :";
  out_fmt(o, "\\textbf{%s} %s\n\n", obj_label, obj);
  out_fmt(o, "%s\n\n", body);
  out_fmt(o, "\\signature{%%\n\\vspace{1.5cm}\n%s\n}\n\n", sig);
  out_fmt(o, "\\end{document}\n");
}

static void gen_compte_rendu(TexOut *o, const UlProject *p) {
  const char *side = p->style.twoside ? "twoside" : "oneside";
  out_fmt(o, "\\documentclass[fontsize=%dpt,%s,parskip=half]{scrartcl}\n",
          p->style.font_size_pt, side);
  emit_config_preamble(o, p);
  out_fmt(o, "\\usepackage{ulille-compte-rendu}\n\n");

  char *title = ul_latex_escape(ul_str_or(p->cr_title, "Compte-rendu"));
  char *dt = ul_latex_escape_allow_today(ul_str_or(p->cr_date, ""));
  char *loc = ul_latex_escape(ul_str_or(p->cr_location, ""));
  defer { free(title); free(dt); free(loc); }

  out_fmt(o, "\\begin{document}\n");
  out_fmt(o, "\\selectlanguage{%s}\n\n", ul_language_babel(p->language));
  out_fmt(o, "\\titre{%s}\n\n", title);
  if (dt[0] || loc[0]) {
    out_fmt(o, "\\medskip\n");
    if (dt[0]) out_fmt(o, "\\textbf{%s :} %s\\\\\n",
                       p->language == UL_LANG_EN ? "Date" : "Date", dt);
    if (loc[0]) out_fmt(o, "\\textbf{%s :} %s\n",
                        p->language == UL_LANG_EN ? "Location" : "Lieu", loc);
    out_fmt(o, "\n");
  }
  if (p->cr_toc) out_fmt(o, "\\tableofcontents\n\n");

  if (p->cr_participant_count > 0) {
    out_fmt(o, "\\section{%s}\n\n",
            p->language == UL_LANG_EN ? "Participants" : "Participants et participantes");
    out_fmt(o, "\\begin{tabular}{ll}\n");
    for (size_t i = 0; i < p->cr_participant_count; i++) {
      char *pn = ul_latex_escape(ul_str_or(p->cr_participants[i].name, ""));
      char *pr = ul_latex_escape(ul_str_or(p->cr_participants[i].role, ""));
      const char *mark = p->cr_participants[i].present ? "\\present" : "\\absent";
      if (pr[0]) {
        out_fmt(o, "  %s & %s, \\emph{%s}\\\\\n", mark, pn, pr);
      } else {
        out_fmt(o, "  %s & %s\\\\\n", mark, pn);
      }
      free(pn);
      free(pr);
    }
    out_fmt(o, "\\end{tabular}\n\n");
  }

  for (size_t i = 0; i < p->cr_section_count; i++) {
    char *st = ul_latex_escape(ul_str_or(p->cr_sections[i].title, "Section"));
    char *sb = ul_latex_escape_rich_body(ul_str_or(p->cr_sections[i].body, ""));
    out_fmt(o, "\\section{%s}\n\n%s\n\n", st, sb);
    free(st);
    free(sb);
  }
  out_fmt(o, "\\end{document}\n");
}

static void emit_slide_bullets(TexOut *o, const char *body, const char *alert_text) {
  bool has_bullets = false;
  if (body && body[0]) {
    const char *p = body;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t len = nl ? (size_t)(nl - p) : strlen(p);
      while (len > 0 && (p[len - 1] == '\r' || p[len - 1] == ' ')) len--;
      const char *start = p;
      while (len > 0 && (*start == ' ' || *start == '\t')) {
        start++;
        len--;
      }
      if (len > 0 && !(len >= 8 && memcmp(start, "@@block(", 8) == 0)) {
        has_bullets = true;
        break;
      }
      if (!nl) break;
      p = nl + 1;
    }
  }
  if (alert_text && alert_text[0]) has_bullets = true;

  if (has_bullets) {
    out_fmt(o, "\\begin{itemize}\n");
    if (body && body[0]) {
      const char *p = body;
      while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        while (len > 0 && (p[len - 1] == '\r' || p[len - 1] == ' ')) len--;
        const char *start = p;
        while (len > 0 && (*start == ' ' || *start == '\t')) {
          start++;
          len--;
        }
        if (len > 0 && !(len >= 8 && memcmp(start, "@@block(", 8) == 0)) {
          if (len >= 2 && ((start[0] == '-' && start[1] == ' ') || (start[0] == '*' && start[1] == ' '))) {
            start += 2;
            len -= 2;
          } else if (len >= 9 && memcmp(start, "::center ", 9) == 0) {
            start += 9;
            len -= 9;
          } else if (len >= 8 && memcmp(start, "::right ", 8) == 0) {
            start += 8;
            len -= 8;
          }
          if (len > 0) {
            char *line = malloc(len + 1);
            if (line) {
              memcpy(line, start, len);
              line[len] = '\0';
              char *esc = ul_latex_escape_rich_inline(line);
              out_fmt(o, "  \\item %s\n", esc);
              free(esc);
              free(line);
            }
          }
        }
        if (!nl) break;
        p = nl + 1;
      }
    }
    if (alert_text && alert_text[0]) {
      char *ea = ul_latex_escape_rich_inline(alert_text);
      out_fmt(o, "  \\item \\alert{%s}\n", ea);
      free(ea);
    }
    out_fmt(o, "\\end{itemize}\n");
  }

  /* Emit draggable canvas blocks on the slide after itemize cleanly */
  if (body && body[0]) {
    const char *p = body;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t len = nl ? (size_t)(nl - p) : strlen(p);
      while (len > 0 && (p[len - 1] == '\r' || p[len - 1] == ' ')) len--;
      const char *start = p;
      while (len > 0 && (*start == ' ' || *start == '\t')) {
        start++;
        len--;
      }
      if (len >= 8 && memcmp(start, "@@block(", 8) == 0) {
        char *raw = malloc(len + 1);
        if (raw) {
          memcpy(raw, start, len);
          raw[len] = '\0';
          char *tikz = ul_latex_escape_canvas_block(raw);
          if (tikz) {
            out_fmt(o, "%s", tikz);
            free(tikz);
          }
          free(raw);
        }
      }
      if (!nl) break;
      p = nl + 1;
    }
  }
}

static void gen_presentation(TexOut *o, const UlProject *p) {
  out_fmt(o, "\\documentclass[t,aspectratio=169]{beamer}\n");
  emit_config_preamble(o, p);
  out_fmt(o, "\\usepackage[%s]{ulille-beamer}\n\n",
          ul_beamer_theme_option(p->style.beamer_theme));

  char *title = ul_latex_escape(ul_str_or(p->title, "Présentation"));
  char *sub = ul_latex_escape(ul_str_or(p->subtitle, ""));
  char *dir = ul_latex_escape(ul_str_or(p->direction, ""));
  char *auth = ul_latex_escape(ul_str_or(p->author, ""));
  char *dt = ul_latex_escape_allow_today(ul_str_or(p->date, "\\today"));
  defer { free(title); free(sub); free(dir); free(auth); free(dt); }

  out_fmt(o, "\\title{%s}\n", title);
  if (sub[0]) out_fmt(o, "\\subtitle{%s}\n", sub);
  if (dir[0] && auth[0]) out_fmt(o, "\\author{%s\\\\ %s}\n", dir, auth);
  else out_fmt(o, "\\author{%s}\n", auth[0] ? auth : dir);
  out_fmt(o, "\\date{%s}\n\n", dt[0] ? dt : "\\today");

  out_fmt(o, "\\begin{document}\n");
  out_fmt(o, "\\selectlanguage{%s}\n\n", ul_language_babel(p->language));
  out_fmt(o, "\\frame{\\titlepage}\n\n");

  char *last_section = nullptr;
  for (size_t i = 0; i < p->prez_slide_count; i++) {
    const UlSlide *sl = &p->prez_slides[i];
    if (sl->section && sl->section[0] &&
        (!last_section || strcmp(last_section, sl->section) != 0)) {
      char *esec = ul_latex_escape(sl->section);
      if (p->prez_toc_sections) {
        out_fmt(o, "\\section{%s}\n\n", esec);
      } else {
        out_fmt(o, "\\section*{%s}\n\n", esec);
      }
      free(esec);
      free(last_section);
      last_section = strdup(sl->section);
    }

    char *ft = ul_latex_escape(ul_str_or(sl->title, "Diapositive"));
    char *fst = ul_latex_escape(ul_str_or(sl->subtitle, ""));
    out_fmt(o, "\\begin{frame}\n");
    out_fmt(o, "\\frametitle{%s}\n", ft);
    if (fst[0]) out_fmt(o, "\\framesubtitle{%s}\n", fst);
    emit_slide_bullets(o, sl->body, sl->alert_text);
    if (sl->block_title && sl->block_title[0]) {
      char *bt = ul_latex_escape(sl->block_title);
      char *bb = ul_latex_escape_rich_body(ul_str_or(sl->block_body, ""));
      out_fmt(o, "\\begin{block}{%s}\n  %s\n\\end{block}\n", bt, bb);
      free(bt);
      free(bb);
    }
    out_fmt(o, "\\end{frame}\n\n");
    free(ft);
    free(fst);
  }
  free(last_section);
  out_fmt(o, "\\end{document}\n");
}

char *ul_generate_main_tex(const UlProject *p) {
  if (!p) return nullptr;
  TexOut o = {0};
  defer { cilo_arena_reset(&o.arena); }

  out_fmt(&o, "%% Généré par %s %s — %s\n",
          ULILLE_STUDIO_NAME, ULILLE_STUDIO_VERSION, ULILLE_STUDIO_DISCLAIMER);
  out_fmt(&o, "%% Styles LaTeX ULille par Pierre Boulet (GPLv3).\n\n");

  switch (p->doc_type) {
    case UL_DOC_RAPPORT: gen_rapport(&o, p); break;
    case UL_DOC_LETTRE: gen_lettre(&o, p); break;
    case UL_DOC_COMPTE_RENDU: gen_compte_rendu(&o, p); break;
    case UL_DOC_PRESENTATION: gen_presentation(&o, p); break;
    default: return nullptr;
  }

  char *res = malloc(o.len + 1);
  if (!res) return nullptr;
  if (o.len > 0) memcpy(res, o.buf, o.len);
  res[o.len] = '\0';
  return res;
}
