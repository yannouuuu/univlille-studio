#ifndef ULILLE_UI_SNAPSHOT_H
#define ULILLE_UI_SNAPSHOT_H

#include "ui/app.h"

/* Genere un jeu de captures PNG headless dans out_dir via civue_gfx_snapshot. */
int ul_run_snapshot_mode(UlApp *app, const char *out_dir);

#endif
