#ifndef ULILLE_LATEX_GENERATE_H
#define ULILLE_LATEX_GENERATE_H

#include "state.h"

/* Genere le contenu complet de main.tex pour le projet donne.
 * Aucun chemin absolu : utilise \graphicspath{{img/}} et fontdir=fonts.
 * Retourne une chaine allouee via malloc (NULL en cas d'erreur). */
char *ul_generate_main_tex(const UlProject *p);

#endif
