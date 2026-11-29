#include "latex/escape.h"
#include "test_assert.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  char *s1 = ul_latex_escape("A & B 100% #1 $x_2 {br} ~ ^ \\");
  UL_CHECK(s1 != nullptr);
  UL_CHECK(strstr(s1, "\\&") != nullptr);
  UL_CHECK(strstr(s1, "\\%") != nullptr);
  UL_CHECK(strstr(s1, "\\#") != nullptr);
  UL_CHECK(strstr(s1, "\\$") != nullptr);
  UL_CHECK(strstr(s1, "\\_") != nullptr);
  UL_CHECK(strstr(s1, "\\{br\\}") != nullptr);
  UL_CHECK(strstr(s1, "\\textasciitilde{}") != nullptr);
  UL_CHECK(strstr(s1, "\\textasciicircum{}") != nullptr);
  UL_CHECK(strstr(s1, "\\textbackslash{}") != nullptr);
  free(s1);

  char *s2 = ul_latex_escape_allow_today("Lille, le \\today");
  UL_CHECK(strcmp(s2, "Lille, le \\today") == 0);
  free(s2);

  char *s3 = ul_latex_escape_allow_today("Lille & \\today_test");
  UL_CHECK(strstr(s3, "\\&") != nullptr);
  UL_CHECK(strstr(s3, "\\textbackslash{}today\\_test") != nullptr);
  free(s3);

  char *s4 = ul_latex_escape_lines("Ligne 1\nLigne 2 & 3");
  UL_CHECK(strcmp(s4, "Ligne 1\\\\\nLigne 2 \\& 3") == 0);
  free(s4);

  char *s5 = ul_latex_escape_paragraphs("Para 1\n\n\nPara 2 & Co");
  UL_CHECK(strcmp(s5, "Para 1\n\nPara 2 \\& Co") == 0);
  free(s5);

  char *s6 = ul_latex_escape("Université de Lille — café € αβ");
  UL_CHECK(strcmp(s6, "Université de Lille — café € αβ") == 0);
  free(s6);

  char *s7 = ul_latex_escape_rich_inline("**Gras** *Italique* ==Sur== !!Acc!! `a_b` 100%");
  UL_CHECK(s7 != nullptr);
  UL_CHECK(strstr(s7, "\\textbf{Gras}") != nullptr);
  UL_CHECK(strstr(s7, "\\textit{Italique}") != nullptr);
  UL_CHECK(strstr(s7, "\\surligne{Sur}") != nullptr);
  UL_CHECK(strstr(s7, "\\colorie{Acc}") != nullptr);
  UL_CHECK(strstr(s7, "\\texttt{a\\_b}") != nullptr);
  UL_CHECK(strstr(s7, "100\\%") != nullptr);
  free(s7);

  char *s8 = ul_latex_escape_rich_body("### Titre\n- Item **un**\n- Item deux\n\n1. Etape\n> Note");
  UL_CHECK(s8 != nullptr);
  UL_CHECK(strstr(s8, "\\subsection*{Titre}") != nullptr);
  UL_CHECK(strstr(s8, "\\begin{itemize}") != nullptr);
  UL_CHECK(strstr(s8, "\\item Item \\textbf{un}") != nullptr);
  UL_CHECK(strstr(s8, "\\begin{enumerate}") != nullptr);
  UL_CHECK(strstr(s8, "\\begin{quote}") != nullptr);
  free(s8);

  char *s9 = ul_latex_escape_rich_inline("__Souligne__ [color=#5862ed]Indigo[/color]");
  UL_CHECK(s9 != nullptr);
  UL_CHECK(strstr(s9, "\\underline{Souligne}") != nullptr);
  UL_CHECK(strstr(s9, "\\textcolor[HTML]{5862ED}{Indigo}") != nullptr);
  free(s9);

  char *s10 = ul_latex_escape_rich_body(
      "::center Titre centre\n::right A droite\n@@block(x=0.52,y=0.24,w=0.38,bg=#faf0e1,fg=#000037) Bloc **mobile**@@");
  UL_CHECK(s10 != nullptr);
  UL_CHECK(strstr(s10, "\\begin{center}") != nullptr);
  UL_CHECK(strstr(s10, "\\begin{flushright}") != nullptr);
  UL_CHECK(strstr(s10, "\\definecolor{ulblkbg}{HTML}{FAF0E1}") != nullptr);
  UL_CHECK(strstr(s10, "\\begin{tikzpicture}[remember picture,overlay]") != nullptr);
  UL_CHECK(strstr(s10, "xshift=0.52\\paperwidth") != nullptr);
  UL_CHECK(strstr(s10, "Bloc \\textbf{mobile}") != nullptr);
  free(s10);

  printf("PASS test_escape\n");
  return 0;
}
