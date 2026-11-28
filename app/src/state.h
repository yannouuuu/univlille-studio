#ifndef ULILLE_STATE_H
#define ULILLE_STATE_H

#include "theme.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
  UL_DOC_RAPPORT = 0,
  UL_DOC_LETTRE = 1,
  UL_DOC_COMPTE_RENDU = 2,
  UL_DOC_PRESENTATION = 3,
  UL_DOC_COUNT = 4
} UlDocType;

typedef enum {
  UL_LANG_FR = 0,
  UL_LANG_EN = 1,
  UL_LANG_COUNT = 2
} UlLanguage;

enum {
  UL_MAX_SECTIONS = 10,
  UL_MAX_PARTICIPANTS = 32,
  UL_MAX_SLIDES = 16,
  UL_MAX_VALIDATION_ERRORS = 16
};

typedef struct {
  char *id;
  char *name;
  char *short_name;
  char *address;
  char *website;
} UlUniversity;

typedef struct {
  char *title;
  char *body;
} UlSection;

typedef struct {
  char *name;
  char *role;
  bool present;
} UlParticipant;

typedef struct {
  char *section;
  char *title;
  char *subtitle;
  char *body;
  char *alert_text;
  char *block_title;
  char *block_body;
} UlSlide;

typedef struct {
  char university_id[32];
  UlDocType doc_type;
  UlLanguage language;
  UlStyleConfig style;

  /* Metadonnees communes (char * alloues via malloc/strdup pour civue) */
  char *title;
  char *subtitle;
  char *author;
  char *direction;
  char *date;
  char *slug;

  /* Rapport */
  char *report_subject;
  bool report_toc;
  UlSection report_sections[UL_MAX_SECTIONS];
  size_t report_section_count;

  /* Lettre */
  char *letter_direction;
  char *letter_emitter;
  char *letter_address;
  char *letter_recipient;
  char *letter_location_date;
  char *letter_object;
  char *letter_body;
  char *letter_signature;

  /* Compte-rendu */
  char *cr_title;
  char *cr_date;
  char *cr_location;
  bool cr_toc;
  UlParticipant cr_participants[UL_MAX_PARTICIPANTS];
  size_t cr_participant_count;
  UlSection cr_sections[UL_MAX_SECTIONS];
  size_t cr_section_count;

  /* Presentation */
  bool prez_toc_sections;
  UlSlide prez_slides[UL_MAX_SLIDES];
  size_t prez_slide_count;
} UlProject;

typedef struct {
  char field[64];
  char message[192];
} UlValidationError;

typedef struct {
  bool valid;
  UlValidationError errors[UL_MAX_VALIDATION_ERRORS];
  size_t error_count;
} UlValidationResult;

const UlUniversity *ul_universities(size_t *out_count);
const UlUniversity *ul_university_find(const char *id);

const char *ul_doc_type_id(UlDocType t);
const char *ul_doc_type_label(UlDocType t);
const char *ul_doc_type_description(UlDocType t);
const char *ul_language_code(UlLanguage l);
const char *ul_language_babel(UlLanguage l);
const char *ul_language_label(UlLanguage l);

void ul_project_init(UlProject *p);
void ul_project_free(UlProject *p);
void ul_project_reset_content(UlProject *p, UlDocType type, UlLanguage lang);
bool ul_project_copy(UlProject *dst, const UlProject *src);

/* Helpers pour modifier des chaines malloc'd */
void ul_str_set(char **slot, const char *val);
const char *ul_str_or(const char *s, const char *fallback);

/* Gestion dynamique des listes */
bool ul_project_add_participant(UlProject *p, const char *name, const char *role, bool present);
bool ul_project_remove_participant(UlProject *p, size_t idx);
bool ul_project_add_report_section(UlProject *p, const char *title, const char *body);
bool ul_project_remove_report_section(UlProject *p, size_t idx);
bool ul_project_add_cr_section(UlProject *p, const char *title, const char *body);
bool ul_project_remove_cr_section(UlProject *p, size_t idx);
bool ul_project_add_slide(UlProject *p, const char *section, const char *title, const char *body);
bool ul_project_add_slide_full(UlProject *p, const char *section, const char *title,
                               const char *subtitle, const char *body,
                               const char *alert_text, const char *block_title,
                               const char *block_body);
bool ul_project_remove_slide(UlProject *p, size_t idx);

UlValidationResult ul_project_validate(const UlProject *p);

#endif
