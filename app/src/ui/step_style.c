#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"

#include <civue/dsl.h>
#include <stdio.h>

void ul_step_style_draw(civue_ui *ui, UlApp *app, [[maybe_unused]] float content_w) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;
  UlStyleConfig *s = &p->style;

  /* 1) Presets */
  ul_section_heading(ui, d, "Preset visuel",
                     "Appliquez une harmonie prête à l'emploi ou personnalisez librement.");
  const char *preset_labels[] = {"Institutionnel", "Sobre", "Contrasté", "Personnalisé"};
  int next_preset = ul_segmented(ui, app, id("st-preset"), preset_labels, 4, (int)s->preset);
  if (next_preset != (int)s->preset) {
    ul_style_apply_preset(s, (UlPresetId)next_preset, (int)p->doc_type);
    ul_app_mark_dirty(app);
  }

  /* 2) Theme Beamer pour les presentations */
  if (p->doc_type == UL_DOC_PRESENTATION) {
    div(w(full), h(px(1)), bg(d->border_subtle)) {}
    ul_section_heading(ui, d, "Thème Beamer",
                       "Sélectionnez l'habillage officiel des diapositives 16:9.");
    const char *beamer_labels[] = {"Projet", "Inst. clair", "Inst. foncé"};
    int next_bt = ul_segmented(ui, app, id("st-beamer"), beamer_labels, 3, (int)s->beamer_theme);
    if (next_bt != (int)s->beamer_theme) {
      s->beamer_theme = (UlBeamerTheme)next_bt;
      s->preset = UL_PRESET_PERSONNALISE;
      ul_app_mark_dirty(app);
    }
  }

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  /* 3) 6 couleurs principales */
  ul_section_heading(ui, d, "Palette du document",
                     "Six rôles sémantiques transmis à ulille-config.sty.");
  div(flex, flex_col, gap(2), w(full)) {
    bool c_changed = false;
    c_changed |= ul_color_picker(ui, app, id("col-fond"), "Fond de page", s->fond);
    c_changed |= ul_color_picker(ui, app, id("col-texte"), "Texte courant", s->texte);
    c_changed |= ul_color_picker(ui, app, id("col-struct"), "Structure & titres", s->structure);
    c_changed |= ul_color_picker(ui, app, id("col-accent"), "Couleur d'accent", s->accent);
    c_changed |= ul_color_picker(ui, app, id("col-surl"), "Surligneur", s->surligneur);
    c_changed |= ul_color_picker(ui, app, id("col-liens"), "Liens hypertextes", s->liens);
    if (c_changed) {
      s->preset = UL_PRESET_PERSONNALISE;
      ul_app_mark_dirty(app);
    }
  }

  /* 4) Couverture du rapport */
  if (p->doc_type == UL_DOC_RAPPORT) {
    div(w(full), h(px(1)), bg(d->border_subtle)) {}
    ul_section_heading(ui, d, "Couverture du rapport",
                       "Personnalisez le bloc de couverture et son contraste.");
    div(flex, flex_col, gap(2), w(full)) {
      bool cov_changed = false;
      cov_changed |= ul_color_picker(ui, app, id("cov-fond"), "Fond de couverture", s->cover_fond);
      cov_changed |= ul_color_picker(ui, app, id("cov-bloc"), "Bloc principal", s->cover_bloc);
      cov_changed |= ul_color_picker(ui, app, id("cov-texte"), "Texte sur couverture", s->cover_texte);
      if (cov_changed) {
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }
  }

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  /* 5) Logo (5 variantes) */
  ul_section_heading(ui, d, "Variante de logo",
                     "Cinq déclinaisons officielles sans baseline.");
  const char *logo_labels[] = {"Noir", "Bleu", "Indigo", "Rouge", "Beige"};
  int next_logo = ul_segmented(ui, app, id("st-logo"), logo_labels, 5, (int)s->logo_variant);
  if (next_logo != (int)s->logo_variant) {
    s->logo_variant = (UlLogoVariant)next_logo;
    s->preset = UL_PRESET_PERSONNALISE;
    ul_app_mark_dirty(app);
  }
  if (p->doc_type == UL_DOC_RAPPORT) {
    div(flex, flex_col, gap(1p5), w(full)) {
      text("Logo de couverture", text_size(px(UL_TEXT_SM)), font_weight(medium),
           text_color(d->fg_default));
      int next_clogo = ul_segmented(ui, app, id("st-clogo"), logo_labels, 5,
                                    (int)s->cover_logo_variant);
      if (next_clogo != (int)s->cover_logo_variant) {
        s->cover_logo_variant = (UlLogoVariant)next_clogo;
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }
  }

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  /* 6) Typographie, taille, interligne, recto/verso */
  ul_section_heading(ui, d, "Typographie et mise en page",
                     "Polices Marianne et Spectral embarquées dans le projet exporté.");

  div(flex, flex_col, gap(3), w(full)) {
    const char *font_labels[] = {"Marianne", "Spectral"};
    div(flex, flex_col, gap(1p5), w(full)) {
      text("Police principale", text_size(px(UL_TEXT_SM)), font_weight(medium),
           text_color(d->fg_default));
      int next_mf = ul_segmented(ui, app, id("st-mfont"), font_labels, 2, (int)s->main_font);
      if (next_mf != (int)s->main_font) {
        s->main_font = (UlFontChoice)next_mf;
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }

    div(flex, flex_col, gap(1p5), w(full)) {
      text("Police secondaire", text_size(px(UL_TEXT_SM)), font_weight(medium),
           text_color(d->fg_default));
      int next_sf = ul_segmented(ui, app, id("st-sfont"), font_labels, 2, (int)s->sans_font);
      if (next_sf != (int)s->sans_font) {
        s->sans_font = (UlFontChoice)next_sf;
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }

    const char *size_labels[] = {"8 pt", "9 pt", "10 pt", "11 pt", "12 pt"};
    int cur_sz = s->font_size_pt - 8;
    if (cur_sz < 0) cur_sz = 0;
    if (cur_sz > 4) cur_sz = 4;
    div(flex, flex_col, gap(1p5), w(full)) {
      text("Corps du texte", text_size(px(UL_TEXT_SM)), font_weight(medium),
           text_color(d->fg_default));
      int next_sz = ul_segmented(ui, app, id("st-fsize"), size_labels, 5, cur_sz);
      if (next_sz != cur_sz) {
        s->font_size_pt = 8 + next_sz;
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }

    const char *ls_labels[] = {"1,0", "1,2", "1,4", "1,6"};
    static const float LS_VALS[] = {1.0f, 1.2f, 1.4f, 1.6f};
    int cur_ls = 1;
    if (s->linespread < 1.1f) cur_ls = 0;
    else if (s->linespread < 1.3f) cur_ls = 1;
    else if (s->linespread < 1.5f) cur_ls = 2;
    else cur_ls = 3;
    div(flex, flex_col, gap(1p5), w(full)) {
      text("Interligne", text_size(px(UL_TEXT_SM)), font_weight(medium),
           text_color(d->fg_default));
      int next_ls = ul_segmented(ui, app, id("st-ls"), ls_labels, 4, cur_ls);
      if (next_ls != cur_ls) {
        s->linespread = LS_VALS[next_ls];
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }

    if (p->doc_type != UL_DOC_PRESENTATION) {
      if (ul_toggle_row(ui, app, id("st-twoside"), "Impression recto / verso",
                        "Active l'option KOMA-Script twoside pour l'impression reliée.",
                        &s->twoside)) {
        s->preset = UL_PRESET_PERSONNALISE;
        ul_app_mark_dirty(app);
      }
    }
  }
}
