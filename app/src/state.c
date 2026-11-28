#include "state.h"
#include "io/paths.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static UlUniversity UL_UNIVERSITIES[] = {
  {
    .id = "ulille",
    .name = "Université de Lille",
    .short_name = "ULille",
    .address = "42 rue Paul Duez\n59000 Lille",
    .website = "www.univ-lille.fr"
  }
};

const UlUniversity *ul_universities(size_t *out_count) {
  if (out_count) *out_count = sizeof(UL_UNIVERSITIES) / sizeof(UL_UNIVERSITIES[0]);
  return UL_UNIVERSITIES;
}

const UlUniversity *ul_university_find(const char *id) {
  size_t n = 0;
  const UlUniversity *list = ul_universities(&n);
  if (id) {
    for (size_t i = 0; i < n; i++) {
      if (strcmp(list[i].id, id) == 0) return &list[i];
    }
  }
  return &list[0];
}

const char *ul_doc_type_id(UlDocType t) {
  switch (t) {
    case UL_DOC_RAPPORT: return "rapport";
    case UL_DOC_LETTRE: return "lettre";
    case UL_DOC_COMPTE_RENDU: return "compte-rendu";
    case UL_DOC_PRESENTATION: return "presentation";
    default: return "rapport";
  }
}

const char *ul_doc_type_label(UlDocType t) {
  switch (t) {
    case UL_DOC_RAPPORT: return "Rapport";
    case UL_DOC_LETTRE: return "Lettre";
    case UL_DOC_COMPTE_RENDU: return "Compte-rendu";
    case UL_DOC_PRESENTATION: return "Présentation";
    default: return "Rapport";
  }
}

const char *ul_doc_type_description(UlDocType t) {
  switch (t) {
    case UL_DOC_RAPPORT:
      return "Document structuré avec page de couverture, table des matières et chapitres.";
    case UL_DOC_LETTRE:
      return "Courrier officiel sur grille institutionnelle avec blocs émetteur et destinataire.";
    case UL_DOC_COMPTE_RENDU:
      return "Compte-rendu de réunion avec liste de présence et ordre du jour.";
    case UL_DOC_PRESENTATION:
      return "Diaporama Beamer 16:9 aux couleurs de l'Université de Lille.";
    default:
      return "";
  }
}

const char *ul_language_code(UlLanguage l) {
  return l == UL_LANG_EN ? "en" : "fr";
}

const char *ul_language_babel(UlLanguage l) {
  return l == UL_LANG_EN ? "english" : "french";
}

const char *ul_language_label(UlLanguage l) {
  return l == UL_LANG_EN ? "English" : "Français";
}

void ul_str_set(char **slot, const char *val) {
  if (!slot) return;
  free(*slot);
  *slot = val ? strdup(val) : nullptr;
}

const char *ul_str_or(const char *s, const char *fallback) {
  return (s && s[0]) ? s : (fallback ? fallback : "");
}

static void clear_sections(UlSection *secs, size_t *count) {
  for (size_t i = 0; i < *count; i++) {
    free(secs[i].title);
    free(secs[i].body);
    secs[i].title = nullptr;
    secs[i].body = nullptr;
  }
  *count = 0;
}

static void clear_participants(UlParticipant *parts, size_t *count) {
  for (size_t i = 0; i < *count; i++) {
    free(parts[i].name);
    free(parts[i].role);
    parts[i].name = nullptr;
    parts[i].role = nullptr;
    parts[i].present = false;
  }
  *count = 0;
}

static void clear_slides(UlSlide *slides, size_t *count) {
  for (size_t i = 0; i < *count; i++) {
    free(slides[i].section);
    free(slides[i].title);
    free(slides[i].subtitle);
    free(slides[i].body);
    free(slides[i].alert_text);
    free(slides[i].block_title);
    free(slides[i].block_body);
    memset(&slides[i], 0, sizeof(slides[i]));
  }
  *count = 0;
}

void ul_project_init(UlProject *p) {
  if (!p) return;
  memset(p, 0, sizeof(*p));
  snprintf(p->university_id, sizeof(p->university_id), "ulille");
  p->doc_type = UL_DOC_RAPPORT;
  p->language = UL_LANG_FR;
  ul_style_apply_preset(&p->style, UL_PRESET_INSTITUTIONNEL, UL_DOC_RAPPORT);
  ul_project_reset_content(p, UL_DOC_RAPPORT, UL_LANG_FR);
}

void ul_project_free(UlProject *p) {
  if (!p) return;
  free(p->title);
  free(p->subtitle);
  free(p->author);
  free(p->direction);
  free(p->date);
  free(p->slug);
  free(p->report_subject);
  clear_sections(p->report_sections, &p->report_section_count);
  free(p->letter_direction);
  free(p->letter_emitter);
  free(p->letter_address);
  free(p->letter_recipient);
  free(p->letter_location_date);
  free(p->letter_object);
  free(p->letter_body);
  free(p->letter_signature);
  free(p->cr_title);
  free(p->cr_date);
  free(p->cr_location);
  clear_participants(p->cr_participants, &p->cr_participant_count);
  clear_sections(p->cr_sections, &p->cr_section_count);
  clear_slides(p->prez_slides, &p->prez_slide_count);
  memset(p, 0, sizeof(*p));
}

void ul_project_reset_content(UlProject *p, UlDocType type, UlLanguage lang) {
  if (!p) return;
  p->doc_type = type;
  p->language = lang;

  clear_sections(p->report_sections, &p->report_section_count);
  clear_participants(p->cr_participants, &p->cr_participant_count);
  clear_sections(p->cr_sections, &p->cr_section_count);
  clear_slides(p->prez_slides, &p->prez_slide_count);

  if (lang == UL_LANG_EN) {
    ul_str_set(&p->title,
               type == UL_DOC_PRESENTATION ? "Annual Project Review"
               : type == UL_DOC_LETTRE     ? "Official Correspondence"
               : type == UL_DOC_COMPTE_RENDU ? "Steering Committee Minutes"
                                             : "Activity Report 2026");
    ul_str_set(&p->subtitle, "Digital Services & Innovation");
    ul_str_set(&p->author, "Camille Martin");
    ul_str_set(&p->direction, "Digital Directorate");
    ul_str_set(&p->date, "\\today");

    ul_str_set(&p->report_subject, "Report");
    p->report_toc = true;
    ul_project_add_report_section(p, "Context and objectives",
        "This report outlines the key achievements, architecture choices and upcoming milestones for the academic year.");
    ul_project_add_report_section(p, "Results and outlook",
        "All operational targets were met within schedule while maintaining compliance with the visual identity guidelines.");

    ul_str_set(&p->letter_direction, "---\nDigital Directorate\nUniversity of Lille");
    ul_str_set(&p->letter_emitter, "Handled by:\nCamille Martin\ncamille.martin@univ-lille.fr\nT. +33 (0)3 20 00 00 00\n---\nRef.: UL-2026-042");
    ul_str_set(&p->letter_address, "---\nUniversité de Lille\n42 rue Paul Duez\n59000 Lille\nwww.univ-lille.fr");
    ul_str_set(&p->letter_recipient, "Dr. Alex Durand\nResearch Unit 8100\n59655 Villeneuve-d'Ascq");
    ul_str_set(&p->letter_location_date, "Lille, \\today");
    ul_str_set(&p->letter_object, "Confirmation of project approval");
    ul_str_set(&p->letter_body,
        "Dear colleague,\n\nWe are pleased to confirm the approval of your project proposal for the upcoming semester.\n\nPlease do not hesitate to contact our office for any logistical or administrative assistance.");
    ul_str_set(&p->letter_signature, "Camille Martin\nHead of Digital Projects");

    ul_str_set(&p->cr_title, "Steering Committee — Autumn Session");
    ul_str_set(&p->cr_date, "28 November 2026");
    ul_str_set(&p->cr_location, "Campus Cité Scientifique — Room B12");
    p->cr_toc = true;
    ul_project_add_participant(p, "Camille Martin", "Project Lead", true);
    ul_project_add_participant(p, "Alex Durand", "Scientific Advisor", true);
    ul_project_add_participant(p, "Samira Benali", "Administrative Coordinator", false);
    ul_project_add_cr_section(p, "Strategic priorities",
        "Review of ongoing deployments and validation of the Q1 schedule.");
    ul_project_add_cr_section(p, "Action items & calendar",
        "Next steering committee scheduled in six weeks. Deliverables due ten days prior.");

    p->prez_toc_sections = false;
    ul_project_add_slide_full(p, "Introduction", "Key objectives", "2026 Roadmap",
        "Clarify project scope\nAlign teams across campuses\nDeliver open-source tooling",
        "Milestones", "Key note", "Phase 1 completed ahead of schedule.");
    ul_project_add_slide_full(p, "Architecture", "Technical overview", "Native & reproducible",
        "Single native executable\nZero-dependency LaTeX bundle\nCross-platform PDF export",
        "", "Summary", "Full compliance with University of Lille typography and colors.");
  } else {
    ul_str_set(&p->title,
               type == UL_DOC_PRESENTATION ? "Bilan annuel du projet"
               : type == UL_DOC_LETTRE     ? "Courrier institutionnel"
               : type == UL_DOC_COMPTE_RENDU ? "Comité de pilotage"
                                             : "Rapport d'activité 2026");
    ul_str_set(&p->subtitle, "Direction du Numérique");
    ul_str_set(&p->author, "Camille Martin");
    ul_str_set(&p->direction, "Direction du Numérique");
    ul_str_set(&p->date, "\\today");

    ul_str_set(&p->report_subject, "Rapport");
    p->report_toc = true;
    ul_project_add_report_section(p, "Contexte et objectifs",
        "Ce document présente les objectifs structurants, les choix méthodologiques et les réalisations de l'année universitaire.");
    ul_project_add_report_section(p, "Résultats et perspectives",
        "Les indicateurs de déploiement confirment l'adoption des outils numériques dans le respect de l'identité visuelle.");

    ul_str_set(&p->letter_direction, "---\nDirection Générale Déléguée\nNumérique");
    ul_str_set(&p->letter_emitter, "Affaire suivie par :\nCamille Martin\ncamille.martin@univ-lille.fr\nT. +33 (0)3 20 00 00 00\n---\nRéférence : DGDN-2026-042");
    ul_str_set(&p->letter_address, "---\nUniversité de Lille\n42 rue Paul Duez\n59000 Lille\nwww.univ-lille.fr");
    ul_str_set(&p->letter_recipient, "Madame Claire Dupont\nLaboratoire CRIStAL — Bâtiment ESPRIT\n59655 Villeneuve-d'Ascq");
    ul_str_set(&p->letter_location_date, "Lille, le \\today");
    ul_str_set(&p->letter_object, "Validation du calendrier de déploiement");
    ul_str_set(&p->letter_body,
        "Madame,\n\nNous avons le plaisir de vous confirmer la validation du projet pour le semestre à venir.\n\nNos équipes restent à votre disposition pour tout accompagnement technique ou administratif.");
    ul_str_set(&p->letter_signature, "Camille Martin\nCheffe de projet");

    ul_str_set(&p->cr_title, "Comité de pilotage — Session d'automne");
    ul_str_set(&p->cr_date, "28 novembre 2026");
    ul_str_set(&p->cr_location, "Campus Cité Scientifique — Salle B12");
    p->cr_toc = true;
    ul_project_add_participant(p, "Camille Martin", "Cheffe de projet", true);
    ul_project_add_participant(p, "Claire Dupont", "Responsable scientifique", true);
    ul_project_add_participant(p, "Karim Benali", "Référent administratif", false);
    ul_project_add_cr_section(p, "Questions stratégiques",
        "Point d'étape sur le calendrier et validation des priorités du trimestre.");
    ul_project_add_cr_section(p, "Actions et prochaines échéances",
        "Prochaine réunion fixée dans six semaines. Transmission des livrables attendue dix jours avant.");

    p->prez_toc_sections = false;
    ul_project_add_slide_full(p, "Introduction", "Objectifs du projet", "Feuille de route 2026",
        "Structurer l'identité documentaire\nFaciliter la rédaction LaTeX\nAssurer la compatibilité Overleaf",
        "Points clés", "À retenir", "Mise en conformité complète avec la charte ULille.");
    ul_project_add_slide_full(p, "Architecture", "Approche technique", "Rapide et autonome",
        "Compilation native Tectonic ou LuaLaTeX\nPolices Marianne et Spectral embarquées\nExport ZIP prêt à l'emploi",
        "", "Synthèse", "Un socle modulaire réutilisable par chaque composante.");
  }

  char slug[128];
  ul_slugify(p->title, slug, sizeof(slug));
  ul_str_set(&p->slug, slug);
}

static char *dup_or_null(const char *s) {
  return s ? strdup(s) : nullptr;
}

bool ul_project_copy(UlProject *dst, const UlProject *src) {
  if (!dst || !src) return false;
  ul_project_free(dst);
  memcpy(dst->university_id, src->university_id, sizeof(dst->university_id));
  dst->doc_type = src->doc_type;
  dst->language = src->language;
  dst->style = src->style;

  dst->title = dup_or_null(src->title);
  dst->subtitle = dup_or_null(src->subtitle);
  dst->author = dup_or_null(src->author);
  dst->direction = dup_or_null(src->direction);
  dst->date = dup_or_null(src->date);
  dst->slug = dup_or_null(src->slug);

  dst->report_subject = dup_or_null(src->report_subject);
  dst->report_toc = src->report_toc;
  dst->report_section_count = src->report_section_count;
  for (size_t i = 0; i < src->report_section_count; i++) {
    dst->report_sections[i].title = dup_or_null(src->report_sections[i].title);
    dst->report_sections[i].body = dup_or_null(src->report_sections[i].body);
  }

  dst->letter_direction = dup_or_null(src->letter_direction);
  dst->letter_emitter = dup_or_null(src->letter_emitter);
  dst->letter_address = dup_or_null(src->letter_address);
  dst->letter_recipient = dup_or_null(src->letter_recipient);
  dst->letter_location_date = dup_or_null(src->letter_location_date);
  dst->letter_object = dup_or_null(src->letter_object);
  dst->letter_body = dup_or_null(src->letter_body);
  dst->letter_signature = dup_or_null(src->letter_signature);

  dst->cr_title = dup_or_null(src->cr_title);
  dst->cr_date = dup_or_null(src->cr_date);
  dst->cr_location = dup_or_null(src->cr_location);
  dst->cr_toc = src->cr_toc;
  dst->cr_participant_count = src->cr_participant_count;
  for (size_t i = 0; i < src->cr_participant_count; i++) {
    dst->cr_participants[i].name = dup_or_null(src->cr_participants[i].name);
    dst->cr_participants[i].role = dup_or_null(src->cr_participants[i].role);
    dst->cr_participants[i].present = src->cr_participants[i].present;
  }
  dst->cr_section_count = src->cr_section_count;
  for (size_t i = 0; i < src->cr_section_count; i++) {
    dst->cr_sections[i].title = dup_or_null(src->cr_sections[i].title);
    dst->cr_sections[i].body = dup_or_null(src->cr_sections[i].body);
  }

  dst->prez_toc_sections = src->prez_toc_sections;
  dst->prez_slide_count = src->prez_slide_count;
  for (size_t i = 0; i < src->prez_slide_count; i++) {
    dst->prez_slides[i].section = dup_or_null(src->prez_slides[i].section);
    dst->prez_slides[i].title = dup_or_null(src->prez_slides[i].title);
    dst->prez_slides[i].subtitle = dup_or_null(src->prez_slides[i].subtitle);
    dst->prez_slides[i].body = dup_or_null(src->prez_slides[i].body);
    dst->prez_slides[i].alert_text = dup_or_null(src->prez_slides[i].alert_text);
    dst->prez_slides[i].block_title = dup_or_null(src->prez_slides[i].block_title);
    dst->prez_slides[i].block_body = dup_or_null(src->prez_slides[i].block_body);
  }
  return true;
}

bool ul_project_add_participant(UlProject *p, const char *name, const char *role, bool present) {
  if (!p || p->cr_participant_count >= UL_MAX_PARTICIPANTS) return false;
  UlParticipant *pt = &p->cr_participants[p->cr_participant_count++];
  pt->name = dup_or_null(name ? name : "");
  pt->role = dup_or_null(role ? role : "");
  pt->present = present;
  return true;
}

bool ul_project_remove_participant(UlProject *p, size_t idx) {
  if (!p || idx >= p->cr_participant_count) return false;
  free(p->cr_participants[idx].name);
  free(p->cr_participants[idx].role);
  for (size_t i = idx; i + 1 < p->cr_participant_count; i++) {
    p->cr_participants[i] = p->cr_participants[i + 1];
  }
  p->cr_participant_count--;
  memset(&p->cr_participants[p->cr_participant_count], 0, sizeof(UlParticipant));
  return true;
}

bool ul_project_add_report_section(UlProject *p, const char *title, const char *body) {
  if (!p || p->report_section_count >= UL_MAX_SECTIONS) return false;
  UlSection *s = &p->report_sections[p->report_section_count++];
  s->title = dup_or_null(title ? title : "");
  s->body = dup_or_null(body ? body : "");
  return true;
}

bool ul_project_remove_report_section(UlProject *p, size_t idx) {
  if (!p || idx >= p->report_section_count) return false;
  free(p->report_sections[idx].title);
  free(p->report_sections[idx].body);
  for (size_t i = idx; i + 1 < p->report_section_count; i++) {
    p->report_sections[i] = p->report_sections[i + 1];
  }
  p->report_section_count--;
  memset(&p->report_sections[p->report_section_count], 0, sizeof(UlSection));
  return true;
}

bool ul_project_add_cr_section(UlProject *p, const char *title, const char *body) {
  if (!p || p->cr_section_count >= UL_MAX_SECTIONS) return false;
  UlSection *s = &p->cr_sections[p->cr_section_count++];
  s->title = dup_or_null(title ? title : "");
  s->body = dup_or_null(body ? body : "");
  return true;
}

bool ul_project_remove_cr_section(UlProject *p, size_t idx) {
  if (!p || idx >= p->cr_section_count) return false;
  free(p->cr_sections[idx].title);
  free(p->cr_sections[idx].body);
  for (size_t i = idx; i + 1 < p->cr_section_count; i++) {
    p->cr_sections[i] = p->cr_sections[i + 1];
  }
  p->cr_section_count--;
  memset(&p->cr_sections[p->cr_section_count], 0, sizeof(UlSection));
  return true;
}

bool ul_project_add_slide_full(UlProject *p, const char *section, const char *title,
                               const char *subtitle, const char *body,
                               const char *alert_text, const char *block_title,
                               const char *block_body) {
  if (!p || p->prez_slide_count >= UL_MAX_SLIDES) return false;
  UlSlide *sl = &p->prez_slides[p->prez_slide_count++];
  sl->section = dup_or_null(section ? section : "");
  sl->title = dup_or_null(title ? title : "");
  sl->subtitle = dup_or_null(subtitle ? subtitle : "");
  sl->body = dup_or_null(body ? body : "");
  sl->alert_text = dup_or_null(alert_text ? alert_text : "");
  sl->block_title = dup_or_null(block_title ? block_title : "");
  sl->block_body = dup_or_null(block_body ? block_body : "");
  return true;
}

bool ul_project_add_slide(UlProject *p, const char *section, const char *title, const char *body) {
  return ul_project_add_slide_full(p, section, title, "", body, "", "", "");
}

bool ul_project_remove_slide(UlProject *p, size_t idx) {
  if (!p || idx >= p->prez_slide_count) return false;
  free(p->prez_slides[idx].section);
  free(p->prez_slides[idx].title);
  free(p->prez_slides[idx].subtitle);
  free(p->prez_slides[idx].body);
  free(p->prez_slides[idx].alert_text);
  free(p->prez_slides[idx].block_title);
  free(p->prez_slides[idx].block_body);
  for (size_t i = idx; i + 1 < p->prez_slide_count; i++) {
    p->prez_slides[i] = p->prez_slides[i + 1];
  }
  p->prez_slide_count--;
  memset(&p->prez_slides[p->prez_slide_count], 0, sizeof(UlSlide));
  return true;
}

static void add_err(UlValidationResult *r, const char *field, const char *msg) {
  if (r->error_count >= UL_MAX_VALIDATION_ERRORS) return;
  UlValidationError *e = &r->errors[r->error_count++];
  snprintf(e->field, sizeof(e->field), "%s", field);
  snprintf(e->message, sizeof(e->message), "%s", msg);
  r->valid = false;
}

static bool is_blank(const char *s) {
  if (!s) return true;
  for (const char *p = s; *p; p++) {
    if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') return false;
  }
  return true;
}

UlValidationResult ul_project_validate(const UlProject *p) {
  UlValidationResult r = {.valid = true, .error_count = 0};
  if (!p) {
    add_err(&r, "project", "Projet nul.");
    return r;
  }

  /* Validation des couleurs */
  struct { const char *name; const char *label; const char *val; } colors[] = {
    {"fond", "Couleur de fond", p->style.fond},
    {"texte", "Couleur de texte", p->style.texte},
    {"structure", "Couleur de structure", p->style.structure},
    {"accent", "Couleur d'accent", p->style.accent},
    {"surligneur", "Couleur de surligneur", p->style.surligneur},
    {"liens", "Couleur des liens", p->style.liens},
    {"cover_fond", "Fond de couverture", p->style.cover_fond},
    {"cover_bloc", "Bloc de couverture", p->style.cover_bloc},
    {"cover_texte", "Texte de couverture", p->style.cover_texte},
  };
  for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
    if (!ul_hex_is_valid(colors[i].val)) {
      char msg[192];
      snprintf(msg, sizeof(msg), "%s invalide (format attendu : #RRGGBB).", colors[i].label);
      add_err(&r, colors[i].name, msg);
    }
  }

  if (p->style.font_size_pt < 8 || p->style.font_size_pt > 12) {
    add_err(&r, "font_size", "La taille de police doit être comprise entre 8 et 12 pt.");
  }
  if (p->style.linespread < 0.9f || p->style.linespread > 2.2f) {
    add_err(&r, "linespread", "L'interligne doit être compris entre 0,9 et 2,2.");
  }

  /* Validation des contenus selon le type */
  switch (p->doc_type) {
    case UL_DOC_RAPPORT:
      if (is_blank(p->title)) add_err(&r, "title", "Le titre du rapport est requis.");
      if (is_blank(p->author)) add_err(&r, "author", "L'auteur du rapport est requis.");
      if (p->report_section_count == 0) {
        add_err(&r, "report_sections", "Ajoutez au moins un chapitre ou une section.");
      }
      break;
    case UL_DOC_LETTRE:
      if (is_blank(p->letter_recipient)) add_err(&r, "letter_recipient", "Le destinataire de la lettre est requis.");
      if (is_blank(p->letter_object)) add_err(&r, "letter_object", "L'objet de la lettre est requis.");
      if (is_blank(p->letter_body)) add_err(&r, "letter_body", "Le corps de la lettre ne peut pas être vide.");
      break;
    case UL_DOC_COMPTE_RENDU:
      if (is_blank(p->cr_title)) add_err(&r, "cr_title", "L'intitulé du compte-rendu est requis.");
      if (p->cr_section_count == 0) add_err(&r, "cr_sections", "Ajoutez au moins un point à l'ordre du jour.");
      break;
    case UL_DOC_PRESENTATION:
      if (is_blank(p->title)) add_err(&r, "title", "Le titre de la présentation est requis.");
      if (is_blank(p->author)) add_err(&r, "author", "L'auteur ou le service est requis.");
      if (p->prez_slide_count == 0) add_err(&r, "prez_slides", "Ajoutez au moins une diapositive.");
      break;
    default:
      add_err(&r, "doc_type", "Type de document inconnu.");
      break;
  }

  return r;
}
