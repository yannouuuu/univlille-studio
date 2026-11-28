#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"

#include <civue/dsl.h>

static void draw_doc_type_card(civue_ui *ui, UlApp *app, UlDocType type,
                               civue_icon ic) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;
  bool selected = (p->doc_type == type);
  civue_id cid = id_at(id("doc-card"), (uint64_t)type);
  ul_register_focusable(app, cid);

  div(key(cid), flex, flex_row, items_start, gap(3), w(full), p(4),
      rounded(lg), cursor_pointer) {
    civue_rect r = here();
    civue_button_state bs = civue_button(ui, cid, r);

    float hov_t = ul_anim_ease_out(ui, id_in(cid, "hov"),
        (!selected && bs.response.hovered) ? 1.0f : 0.0f, UL_MOTION_FAST);
    civue_color bg = selected ? d->bg_surface
        : ul_mix_color(d->bg_surface, d->bg_hover, hov_t);
    civue_color brd = selected ? d->accent_default : d->border_subtle;

    if (selected) ul_draw_shadow_sm(ui, d, r, UL_RADIUS_LG);
    civue_fill_stroke(ui, r, bg, brd, selected ? 1.5f : 1.0f, UL_RADIUS_LG);
    if (bs.ring) ul_draw_focus_ring(ui, d, r, UL_RADIUS_LG);

    div(flex, items_center, justify_center, size(px(36)), rounded(md),
        bg(selected ? d->accent_subtle : d->bg_subtle)) {
      icon_of(ic, size(px(18)),
              text_color(selected ? d->accent_default : d->fg_muted));
    }

    div(flex, flex_col, flex_1, gap(1)) {
      div(flex, flex_row, items_center, justify_between, w(full)) {
        text(ul_doc_type_label(type), text_size(px(UL_TEXT_BASE)),
             font_weight(semibold), text_color(d->fg_default));
        if (selected) {
          div(flex, items_center, justify_center, size(px(20)), rounded(full),
              bg(d->accent_default)) {
            icon(lucide, check, size(3), text_color(d->accent_fg));
          }
        }
      }
      text(ul_doc_type_description(type), text_size(px(UL_TEXT_XS)),
           text_color(d->fg_muted));
    }

    if (bs.activated && p->doc_type != type) {
      ul_project_reset_content(p, type, p->language);
      ul_style_apply_preset(&p->style, p->style.preset, (int)type);
      ul_app_mark_dirty(app);
    }
  }
}

void ul_step_document_draw(civue_ui *ui, UlApp *app, [[maybe_unused]] float content_w) {
  const UlDesign *d = &app->design;
  UlProject *p = &app->core.project;

  ul_section_heading(ui, d, "Type de document",
                     "Choisissez le gabarit LaTeX Université de Lille à générer.");

  div(flex, flex_col, gap(2p5), w(full)) {
    draw_doc_type_card(ui, app, UL_DOC_RAPPORT, CIVUE_ICON(lucide, file_text));
    draw_doc_type_card(ui, app, UL_DOC_LETTRE, CIVUE_ICON(lucide, mail));
    draw_doc_type_card(ui, app, UL_DOC_COMPTE_RENDU, CIVUE_ICON(lucide, clipboard_list));
    draw_doc_type_card(ui, app, UL_DOC_PRESENTATION, CIVUE_ICON(lucide, presentation));
  }

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  ul_section_heading(ui, d, "Langue du document",
                     "Configure Babel (french / english) et les libellés générés.");
  const char *lang_labels[] = {"Français", "English"};
  int next_lang = ul_segmented(ui, app, id("doc-lang"), lang_labels, 2, (int)p->language);
  if (next_lang != (int)p->language) {
    ul_project_reset_content(p, p->doc_type, (UlLanguage)next_lang);
    ul_app_mark_dirty(app);
  }

  div(w(full), h(px(1)), bg(d->border_subtle)) {}

  const UlUniversity *u = ul_university_find(p->university_id);
  ul_section_heading(ui, d, "Établissement",
                     "Architecture extensible — Université de Lille active au lancement.");
  div(flex, flex_col, gap(1), w(full), p(4), rounded(lg),
      bg(d->bg_surface), border(1), border_color(d->border_subtle)) {
    text(u->name, text_size(px(UL_TEXT_BASE)), font_weight(semibold),
         text_color(d->fg_default));
    text(u->website, text_size(px(UL_TEXT_XS)), text_color(d->accent_default));
    text(u->address, text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
  }
}
