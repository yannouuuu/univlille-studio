#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"

#include <civue/dsl.h>
#include <stdio.h>

static const char *find_err(const UlValidationResult *vr, const char *field) {
  for (size_t i = 0; i < vr->error_count; i++) {
    if (strcmp(vr->errors[i].field, field) == 0) return vr->errors[i].message;
  }
  return nullptr;
}

static void draw_rapport_content(civue_ui *ui, UlApp *app, const UlValidationResult *vr) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;

  ul_section_heading(ui, d, "Métadonnées du rapport",
                     "Affichées sur la page de couverture et les pieds de page.");

  bool ch = false;
  ch |= ul_labeled_field(ui, app, id("rep-subj"), "Type / Mention",
                         "Ex. Rapport d'activité, Mémoire, Note technique.",
                         nullptr, &p->report_subject, "Rapport");
  ch |= ul_labeled_field(ui, app, id("rep-title"), "Titre principal",
                         nullptr, find_err(vr, "title"), &p->title, "Titre du rapport");
  ch |= ul_labeled_field(ui, app, id("rep-sub"), "Sous-titre",
                         nullptr, nullptr, &p->subtitle, "Sous-titre optionnel");
  ch |= ul_labeled_field(ui, app, id("rep-auth"), "Auteur(s)",
                         nullptr, find_err(vr, "author"), &p->author, "Prénom Nom");
  ch |= ul_labeled_field(ui, app, id("rep-dir"), "Direction / Composante",
                         "Affiché en bas à droite des pages intérieures.",
                         nullptr, &p->direction, "Direction du Numérique");
  ch |= ul_labeled_field(ui, app, id("rep-date"), "Date",
                         "Utilisez \\today pour la date du jour.",
                         nullptr, &p->date, "\\today");
  ch |= ul_toggle_row(ui, app, id("rep-toc"), "Table des matières",
                      "Insère automatiquement \\tableofcontents après la couverture.",
                      &p->report_toc);

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  div(flex, flex_row, items_center, justify_between, w(full)) {
    ul_section_heading(ui, d, "Chapitres", "Contenu structuré du rapport.");
    if (p->report_section_count < UL_MAX_SECTIONS) {
      if (ul_btn(ui, app, id("rep-add-sec"), "Ajouter", CIVUE_ICON(lucide, plus),
                 UL_BTN_OUTLINE, false)) {
        ul_project_add_report_section(p, "Nouveau chapitre", "Contenu du chapitre...");
        ch = true;
      }
    }
  }

  for (size_t i = 0; i < p->report_section_count; i++) {
    civue_id sid = id_at(id("rep-sec"), (uint64_t)i);
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "Chapitre %zu", i + 1);
    div(key(sid), flex, flex_col, gap(2p5), w(full), p(4), rounded(lg),
        bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
      div(flex, flex_row, items_center, justify_between, w(full)) {
        text(hdr, text_size(px(UL_TEXT_SM)), font_weight(semibold), text_color(d->fg_default));
        if (p->report_section_count > 1) {
          if (ul_icon_btn(ui, app, id_in(sid, "del"), CIVUE_ICON(lucide, trash),
                          "Supprimer ce chapitre", false, false)) {
            ul_project_remove_report_section(p, i);
            ul_app_mark_dirty(app);
            break;
          }
        }
      }
      ch |= ul_labeled_field(ui, app, id_in(sid, "t"), "Titre du chapitre",
                             nullptr, nullptr, &p->report_sections[i].title, "Titre");
      ch |= ul_labeled_textarea(ui, app, id_in(sid, "b"), "Contenu",
                                nullptr, nullptr, &p->report_sections[i].body,
                                "Paragraphes du chapitre...", 88.0f);
    }
  }

  if (ch) ul_app_mark_dirty(app);
}

static void draw_lettre_content(civue_ui *ui, UlApp *app, const UlValidationResult *vr) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;
  bool ch = false;

  ul_section_heading(ui, d, "En-tête & coordonnées",
                     "Blocs placés sur la grille officielle de la lettre.");

  ch |= ul_labeled_textarea(ui, app, id("let-dir"), "Direction / Service",
                            "Chaque retour à la ligne crée une nouvelle ligne.",
                            nullptr, &p->letter_direction, "---\nDirection...", 68.0f);
  ch |= ul_labeled_textarea(ui, app, id("let-emit"), "Émetteur & références",
                            nullptr, nullptr, &p->letter_emitter, "Affaire suivie par...", 96.0f);
  ch |= ul_labeled_textarea(ui, app, id("let-addr"), "Adresse de l'établissement",
                            nullptr, nullptr, &p->letter_address, "Université de Lille...", 80.0f);
  ch |= ul_labeled_textarea(ui, app, id("let-rec"), "Destinataire",
                            nullptr, find_err(vr, "letter_recipient"),
                            &p->letter_recipient, "Nom et adresse du destinataire", 80.0f);
  ch |= ul_labeled_field(ui, app, id("let-ld"), "Lieu et date",
                         nullptr, nullptr, &p->letter_location_date, "Lille, le \\today");

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  ul_section_heading(ui, d, "Corps du courrier", nullptr);
  ch |= ul_labeled_field(ui, app, id("let-obj"), "Objet",
                         nullptr, find_err(vr, "letter_object"),
                         &p->letter_object, "Objet du courrier");
  ch |= ul_labeled_textarea(ui, app, id("let-body"), "Corps de la lettre",
                            "Séparez les paragraphes par une ligne vide.",
                            find_err(vr, "letter_body"),
                            &p->letter_body, "Madame, Monsieur...", 136.0f);
  ch |= ul_labeled_textarea(ui, app, id("let-sig"), "Signature",
                            nullptr, nullptr, &p->letter_signature, "Prénom Nom\nFonction", 68.0f);

  if (ch) ul_app_mark_dirty(app);
}

static void draw_cr_content(civue_ui *ui, UlApp *app, const UlValidationResult *vr) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;
  bool ch = false;

  ul_section_heading(ui, d, "Informations de la réunion", nullptr);
  ch |= ul_labeled_field(ui, app, id("cr-title"), "Intitulé du compte-rendu",
                         nullptr, find_err(vr, "cr_title"),
                         &p->cr_title, "Intitulé de la réunion");
  ch |= ul_labeled_field(ui, app, id("cr-date"), "Date",
                         nullptr, nullptr, &p->cr_date, "28 novembre 2026");
  ch |= ul_labeled_field(ui, app, id("cr-loc"), "Lieu",
                         nullptr, nullptr, &p->cr_location, "Campus / Salle");
  ch |= ul_toggle_row(ui, app, id("cr-toc"), "Sommaire",
                      "Affiche une table des matières compacte.", &p->cr_toc);

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  /* Liste dynamique de participants */
  div(flex, flex_row, items_center, justify_between, w(full)) {
    ul_section_heading(ui, d, "Participants et participantes",
                       "Cochez les personnes présentes (☒ / ☐).");
    if (p->cr_participant_count < UL_MAX_PARTICIPANTS) {
      if (ul_btn(ui, app, id("cr-add-part"), "Ajouter", CIVUE_ICON(lucide, plus),
                 UL_BTN_OUTLINE, false)) {
        ul_project_add_participant(p, "Nouveau participant", "Fonction", true);
        ch = true;
      }
    }
  }

  for (size_t i = 0; i < p->cr_participant_count; i++) {
    civue_id pid = id_at(id("cr-part"), (uint64_t)i);
    UlParticipant *pt = &p->cr_participants[i];

    div(key(pid), flex, flex_col, gap(2), w(full), p(3), rounded(lg),
        bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
      div(flex, flex_row, items_center, justify_between, gap(2), w(full)) {
        div(key(id_in(pid, "pres")), flex, flex_row, items_center, gap(2),
            px(2), py(1), rounded(sm),
            bg(pt->present ? d->accent_subtle : d->bg_subtle), cursor_pointer) {
          civue_toggle_state ts = toggle(pt->present);
          if (ts.button.ring) ul_draw_focus_ring(ui, d, here(), UL_RADIUS_SM);
          if (ts.changed) {
            pt->present = ts.on;
            ch = true;
          }
          icon(lucide, check, size(3p5),
               text_color(pt->present ? d->accent_default : d->fg_subtle));
          text(pt->present ? "Présent(e)" : "Absent(e)",
               text_size(px(UL_TEXT_XS)), font_weight(medium),
               text_color(pt->present ? d->accent_default : d->fg_muted));
        }

        if (ul_icon_btn(ui, app, id_in(pid, "del"), CIVUE_ICON(lucide, trash),
                        "Retirer ce participant", false, false)) {
          ul_project_remove_participant(p, i);
          ul_app_mark_dirty(app);
          break;
        }
      }

      ch |= ul_labeled_field(ui, app, id_in(pid, "name"), "Nom",
                             nullptr, nullptr, &pt->name, "Prénom NOM");
      ch |= ul_labeled_field(ui, app, id_in(pid, "role"), "Fonction",
                             nullptr, nullptr, &pt->role, "Qualité / Service");
    }
  }

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  div(flex, flex_row, items_center, justify_between, w(full)) {
    ul_section_heading(ui, d, "Ordre du jour", "Points abordés et décisions.");
    if (p->cr_section_count < UL_MAX_SECTIONS) {
      if (ul_btn(ui, app, id("cr-add-sec"), "Ajouter", CIVUE_ICON(lucide, plus),
                 UL_BTN_OUTLINE, false)) {
        ul_project_add_cr_section(p, "Nouveau point", "Compte-rendu des échanges...");
        ch = true;
      }
    }
  }

  for (size_t i = 0; i < p->cr_section_count; i++) {
    civue_id sid = id_at(id("cr-sec"), (uint64_t)i);
    div(key(sid), flex, flex_col, gap(2), w(full), p(4), rounded(lg),
        bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
      div(flex, flex_row, items_center, justify_between, w(full)) {
        char lbl[32];
        snprintf(lbl, sizeof(lbl), "Point %zu", i + 1);
        text(lbl, text_size(px(UL_TEXT_SM)), font_weight(semibold), text_color(d->fg_default));
        if (p->cr_section_count > 1) {
          if (ul_icon_btn(ui, app, id_in(sid, "del"), CIVUE_ICON(lucide, trash),
                          "Supprimer ce point", false, false)) {
            ul_project_remove_cr_section(p, i);
            ul_app_mark_dirty(app);
            break;
          }
        }
      }
      ch |= ul_labeled_field(ui, app, id_in(sid, "t"), "Intitulé",
                             nullptr, nullptr, &p->cr_sections[i].title, "Point à l'ordre du jour");
      ch |= ul_labeled_textarea(ui, app, id_in(sid, "b"), "Notes & décisions",
                                nullptr, nullptr, &p->cr_sections[i].body,
                                "Synthèse des discussions...", 88.0f);
    }
  }

  if (ch) ul_app_mark_dirty(app);
}

static void draw_prez_content(civue_ui *ui, UlApp *app, const UlValidationResult *vr) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;
  bool ch = false;

  ul_section_heading(ui, d, "Page de titre Beamer", nullptr);
  ch |= ul_labeled_field(ui, app, id("pr-title"), "Titre",
                         nullptr, find_err(vr, "title"), &p->title, "Titre du diaporama");
  ch |= ul_labeled_field(ui, app, id("pr-sub"), "Sous-titre",
                         nullptr, nullptr, &p->subtitle, "Sous-titre");
  ch |= ul_labeled_field(ui, app, id("pr-dir"), "Direction / Service",
                         nullptr, nullptr, &p->direction, "Composante ou service");
  ch |= ul_labeled_field(ui, app, id("pr-auth"), "Auteur / Intervenant",
                         nullptr, find_err(vr, "author"), &p->author, "Prénom Nom");
  ch |= ul_labeled_field(ui, app, id("pr-date"), "Date",
                         nullptr, nullptr, &p->date, "\\today");
  ch |= ul_toggle_row(ui, app, id("pr-toc"), "Intercalaires automatiques",
                      "Insère un sommaire à chaque nouvelle section.",
                      &p->prez_toc_sections);

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  div(flex, flex_row, items_center, justify_between, w(full)) {
    ul_section_heading(ui, d, "Diapositives", "Chaque ligne du contenu devient une puce.");
    if (p->prez_slide_count < UL_MAX_SLIDES) {
      if (ul_btn(ui, app, id("pr-add-sl"), "Ajouter", CIVUE_ICON(lucide, plus),
                 UL_BTN_OUTLINE, false)) {
        ul_project_add_slide(p, "Section", "Nouvelle diapositive", "Premier point\nSecond point");
        ch = true;
      }
    }
  }

  for (size_t i = 0; i < p->prez_slide_count; i++) {
    civue_id sid = id_at(id("pr-sl"), (uint64_t)i);
    UlSlide *sl = &p->prez_slides[i];
    div(key(sid), flex, flex_col, gap(2), w(full), p(4), rounded(lg),
        bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
      div(flex, flex_row, items_center, justify_between, w(full)) {
        char lbl[32];
        snprintf(lbl, sizeof(lbl), "Diapositive %zu", i + 1);
        text(lbl, text_size(px(UL_TEXT_SM)), font_weight(semibold), text_color(d->fg_default));
        if (p->prez_slide_count > 1) {
          if (ul_icon_btn(ui, app, id_in(sid, "del"), CIVUE_ICON(lucide, trash),
                          "Supprimer cette diapositive", false, false)) {
            ul_project_remove_slide(p, i);
            ul_app_mark_dirty(app);
            break;
          }
        }
      }
      ch |= ul_labeled_field(ui, app, id_in(sid, "sec"), "Section", nullptr, nullptr, &sl->section, "Section");
      ch |= ul_labeled_field(ui, app, id_in(sid, "t"), "Titre", nullptr, nullptr, &sl->title, "Titre");
      ch |= ul_labeled_field(ui, app, id_in(sid, "sub"), "Sous-titre", nullptr, nullptr, &sl->subtitle, "Optionnel");
      ch |= ul_labeled_textarea(ui, app, id_in(sid, "b"), "Points (1 par ligne)",
                                nullptr, nullptr, &sl->body, "Point 1\nPoint 2", 76.0f);
      ch |= ul_labeled_field(ui, app, id_in(sid, "al"), "Point mis en avant (\\alert)",
                             nullptr, nullptr, &sl->alert_text, "Optionnel");
      ch |= ul_labeled_field(ui, app, id_in(sid, "bt"), "Titre de bloc",
                             nullptr, nullptr, &sl->block_title, "Optionnel");
      ch |= ul_labeled_textarea(ui, app, id_in(sid, "bb"), "Contenu du bloc",
                                nullptr, nullptr, &sl->block_body, "Optionnel", 64.0f);
    }
  }

  if (ch) ul_app_mark_dirty(app);
}

void ul_step_content_draw(civue_ui *ui, UlApp *app, [[maybe_unused]] float content_w) {
  UlValidationResult vr = ul_project_validate(&app->core.project);
  if (!vr.valid) {
    ul_alert_banner(ui, &app->design, UL_ALERT_WARNING,
                    "Champs à compléter", vr.errors[0].message);
  }

  switch (app->core.project.doc_type) {
    case UL_DOC_RAPPORT:      draw_rapport_content(ui, app, &vr); break;
    case UL_DOC_LETTRE:       draw_lettre_content(ui, app, &vr); break;
    case UL_DOC_COMPTE_RENDU: draw_cr_content(ui, app, &vr); break;
    case UL_DOC_PRESENTATION: draw_prez_content(ui, app, &vr); break;
    default: break;
  }
}
