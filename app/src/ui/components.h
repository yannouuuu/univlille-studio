#ifndef ULILLE_UI_COMPONENTS_H
#define ULILLE_UI_COMPONENTS_H

#include "ui/app.h"
#include <civue/civue.h>

typedef enum {
  UL_BTN_PRIMARY = 0,
  UL_BTN_SECONDARY = 1,
  UL_BTN_OUTLINE = 2,
  UL_BTN_GHOST = 3,
  UL_BTN_DANGER = 4
} UlBtnVariant;

typedef enum {
  UL_ALERT_INFO = 0,
  UL_ALERT_SUCCESS = 1,
  UL_ALERT_WARNING = 2,
  UL_ALERT_DANGER = 3
} UlAlertKind;

void ul_register_focusable(UlApp *app, civue_id id);

/* Bouton texte (+ icone optionnelle si icon_id != UINT16_MAX) */
bool ul_btn(civue_ui *ui, UlApp *app, civue_id id, const char *label,
            civue_icon icon_id, UlBtnVariant variant, bool disabled);

/* Bouton icone seule : tooltip obligatoire pour l'accessibilite */
bool ul_icon_btn(civue_ui *ui, UlApp *app, civue_id id, civue_icon icon_id,
                 const char *tooltip_label, bool active, bool disabled);

/* En-tete de section */
void ul_section_heading(civue_ui *ui, const UlDesign *d, const char *title,
                        const char *subtitle);

/* Champ texte 1 ligne avec label, aide et erreur optionnelles */
bool ul_labeled_field(civue_ui *ui, UlApp *app, civue_id id, const char *label,
                      const char *help, const char *error, char **value,
                      const char *placeholder);

/* Zone de texte multi-lignes avec label, aide et erreur optionnelles */
bool ul_labeled_textarea(civue_ui *ui, UlApp *app, civue_id id, const char *label,
                         const char *help, const char *error, char **value,
                         const char *placeholder, float min_height);

/* Controle segmente horizontal */
int ul_segmented(civue_ui *ui, UlApp *app, civue_id id,
                 const char *const *labels, size_t count, int selected);

/* Interrupteur avec libelle et sous-titre */
bool ul_toggle_row(civue_ui *ui, UlApp *app, civue_id id, const char *label,
                   const char *help, bool *value);

/* Selecteur de couleur : pastille + champ hex + palette ULille rapide */
bool ul_color_picker(civue_ui *ui, UlApp *app, civue_id id, const char *label,
                     char hex_buf[8]);

/* Banniere d'alerte semantique */
void ul_alert_banner(civue_ui *ui, const UlDesign *d, UlAlertKind kind,
                     const char *title, const char *body);

/* Tooltip flottant ancre */
void ul_draw_tooltip_overlay(civue_ui *ui, const UlDesign *d, civue_rect anchor,
                             const char *text);

/* Toast flottant anime (220 ms in / 150 ms out) */
void ul_toast_draw(civue_ui *ui, UlApp *app);

#endif
