#ifndef ULILLE_LATEX_ESCAPE_H
#define ULILLE_LATEX_ESCAPE_H

#include <stdbool.h>
#include <stddef.h>

/* Echappe une chaine UTF-8 pour une utilisation sure en LaTeX. Retourne une
 * chaine allouee via malloc (a liberer par free). */
char *ul_latex_escape(const char *input);

/* Identique a ul_latex_escape mais preserve la macro \today si presente. */
char *ul_latex_escape_allow_today(const char *input);

/* Echappe un bloc multi-lignes en convertissant chaque '\n' en " \\\\\n"
 * (pour les blocs de lettre \emetteur, \adresse, \destinataire, etc.). */
char *ul_latex_escape_lines(const char *input);

/* Echappe un corps de texte en paragraphes LaTeX (\n\n -> ligne vide). */
char *ul_latex_escape_paragraphs(const char *input);

#endif
