#include "ui/app.h"
#include "ui/components.h"
#include "ui/design.h"

#include <civue/dsl.h>
#include <stdio.h>

static void draw_synthetic_preview(civue_ui *ui, UlApp *app, civue_rect page_r) {
  const UlDesign *d = &app->design;
  const UlProject *p = &app->core.project;
  const UlStyleConfig *s = &p->style;

  civue_color c_fond = ul_color_from_hex_str(s->fond, d->brand_white);
  civue_color c_txt = ul_color_from_hex_str(s->texte, CIVUE_BLACK);
  civue_color c_struct = ul_color_from_hex_str(s->structure, d->brand_indigo);
  civue_color c_accent = ul_color_from_hex_str(s->accent, d->brand_rouge_action);
  civue_color c_cfond = ul_color_from_hex_str(s->cover_fond, d->brand_beige_serein);
  civue_color c_cbloc = ul_color_from_hex_str(s->cover_bloc, d->brand_bleu_horizon);
  civue_color c_ctexte = ul_color_from_hex_str(s->cover_texte, d->brand_beige_serein);

  ul_draw_shadow_md(ui, d, page_r, UL_RADIUS_SM);

  if (p->doc_type == UL_DOC_RAPPORT) {
    civue_fill(ui, page_r, c_cfond, UL_RADIUS_SM);
    double gw = civue_rect_w(page_r) / 12.0;
    double gh = civue_rect_h(page_r) - 2.0 * gw;
    civue_rect bloc = civue_rect_xywh(page_r.x0 + gw, page_r.y0, 11.0 * gw, gh);
    civue_fill(ui, bloc, c_cbloc, 0.0f);

    civue_text_style ts_sub = ul_ts_display(18.0f, UL_WEIGHT_SEMIBOLD);
    civue_text_style ts_ttl = ul_ts_display(15.0f, UL_WEIGHT_SEMIBOLD);
    civue_text_style ts_meta = ul_ts(12.0f, UL_WEIGHT_REGULAR);
    civue_text_style ts_foot = ul_ts(12.0f, UL_WEIGHT_MEDIUM);

    const civue_text_block *b_sub = civue_layout(ui, ul_str_or(p->report_subject, "Rapport"),
                                                 ts_sub, (float)(9.0 * gw));
    civue_draw_text(ui, b_sub, civue_v2(bloc.x0 + 24.0, bloc.y0 + 72.0), c_ctexte);

    const civue_text_block *b_ttl = civue_layout(ui, ul_str_or(p->title, "Document"),
                                                 ts_ttl, (float)(9.0 * gw));
    civue_draw_text(ui, b_ttl, civue_v2(bloc.x0 + 36.0, bloc.y0 + 132.0), c_ctexte);

    const civue_text_block *b_au = civue_layout(ui, ul_str_or(p->author, ""),
                                                ts_meta, (float)(9.0 * gw));
    civue_draw_text(ui, b_au, civue_v2(bloc.x0 + 36.0, bloc.y0 + 190.0),
                    civue_alpha(c_ctexte, 0.85f));

    civue_color foot_c = d->brand_bleu_horizon;
    civue_text(ui, "Université de Lille", ts_foot,
               civue_v2(page_r.x0 + gw, page_r.y1 - gw * 1.1), foot_c);
  } else if (p->doc_type == UL_DOC_PRESENTATION) {
    bool dark_title = (s->beamer_theme != UL_BEAMER_PROJET);
    civue_color slide_bg = dark_title ? d->brand_bleu_horizon : c_fond;
    civue_color slide_fg = dark_title ? d->brand_beige_serein : c_struct;
    civue_fill(ui, page_r, slide_bg, UL_RADIUS_SM);
    civue_rect bar = civue_rect_xywh(page_r.x0, page_r.y0, 8.0, civue_rect_h(page_r));
    civue_fill(ui, bar, c_accent, 0.0f);

    civue_text_style ts_ttl = ul_ts_display(18.0f, UL_WEIGHT_SEMIBOLD);
    const civue_text_block *bt = civue_layout(ui, ul_str_or(p->title, "Présentation"),
                                              ts_ttl, (float)(civue_rect_w(page_r) - 64.0));
    civue_draw_text(ui, bt, civue_v2(page_r.x0 + 36.0, page_r.y0 + 72.0), slide_fg);
    civue_text(ui, ul_str_or(p->author, "Université de Lille"), ul_ts(12.0f, UL_WEIGHT_REGULAR),
               civue_v2(page_r.x0 + 36.0, page_r.y1 - 36.0), civue_alpha(slide_fg, 0.8f));
  } else {
    civue_fill(ui, page_r, c_fond, UL_RADIUS_SM);
    civue_rect top_bar = civue_rect_xywh(page_r.x0, page_r.y0, civue_rect_w(page_r), 5.0);
    civue_fill(ui, top_bar, c_struct, 0.0f);

    const char *hdr = (p->doc_type == UL_DOC_LETTRE)
        ? ul_str_or(p->letter_object, "Courrier institutionnel")
        : ul_str_or(p->cr_title, "Compte-rendu");
    civue_text_style ts_ttl = ul_ts_display(16.0f, UL_WEIGHT_SEMIBOLD);
    const civue_text_block *bt = civue_layout(ui, hdr, ts_ttl,
                                              (float)(civue_rect_w(page_r) - 48.0));
    civue_draw_text(ui, bt, civue_v2(page_r.x0 + 24.0, page_r.y0 + 48.0), c_struct);
    civue_rect rule = civue_rect_xywh(page_r.x0 + 24.0, page_r.y0 + 88.0, 48.0, 2.0);
    civue_fill(ui, rule, c_accent, 0.0f);

    const char *sample = (p->doc_type == UL_DOC_LETTRE)
        ? ul_str_or(p->letter_body, "")
        : (p->cr_section_count > 0 ? ul_str_or(p->cr_sections[0].body, "") : "");
    const civue_text_block *bb = civue_layout(ui, sample, ul_ts(12.0f, UL_WEIGHT_REGULAR),
                                              (float)(civue_rect_w(page_r) - 48.0));
    civue_draw_text(ui, bb, civue_v2(page_r.x0 + 24.0, page_r.y0 + 108.0), c_txt);
  }
}

void ul_preview_draw(civue_ui *ui, UlApp *app, [[maybe_unused]] civue_rect r) {
  const UlDesign *d = &app->design;
  bool is_16_9 = (app->core.project.doc_type == UL_DOC_PRESENTATION);

  div(flex, flex_col, size(full), bg(d->bg_subtle)) {
    /* Toolbar compacte en haut */
    div(flex, flex_row, items_center, justify_between, w(full), h(px(44)),
        px(4), bg(d->bg_surface), border_b(1), border_color(d->border_subtle)) {
      div(flex, flex_row, items_center, gap(2)) {
        text("Aperçu", text_size(px(UL_TEXT_SM)), font_weight(semibold),
             text_color(d->fg_default));
        div(px(2), py(0p5), rounded(full), bg(d->bg_subtle)) {
          text(app->pdf ? "PDFium" : "Aperçu maquette", text_size(px(UL_TEXT_XS)),
               text_color(d->fg_muted));
        }
      }

      div(flex, flex_row, items_center, gap(1)) {
        if (ul_icon_btn(ui, app, id("pv-zoom-out"), CIVUE_ICON(lucide, zoom_out),
                        "Zoom arrière", false, false)) {
          app->preview_fit = false;
          app->preview_zoom -= 0.1f;
          if (app->preview_zoom < 0.5f) app->preview_zoom = 0.5f;
        }
        if (ul_icon_btn(ui, app, id("pv-fit"), CIVUE_ICON(lucide, maximize_2),
                        "Ajuster à la fenêtre", app->preview_fit, false)) {
          app->preview_fit = true;
          app->preview_zoom = 1.0f;
        }
        if (ul_icon_btn(ui, app, id("pv-zoom-in"), CIVUE_ICON(lucide, zoom_in),
                        "Zoom avant", false, false)) {
          app->preview_fit = false;
          app->preview_zoom += 0.1f;
          if (app->preview_zoom > 2.0f) app->preview_zoom = 2.0f;
        }
        if (ul_icon_btn(ui, app, id("pv-refresh"), CIVUE_ICON(lucide, refresh_cw),
                        "Recompiler le document", false, false)) {
          ul_app_mark_dirty(app);
          ul_app_toast(app, "Aperçu actualisé.", false);
        }
      }
    }

    /* Zone centrale de page */
    div(flex, flex_col, flex_1, items_center, justify_center, p(6), w(full), overflow_hidden) {
      civue_rect area = here();
      double avail_w = civue_rect_w(area) - 32.0;
      double avail_h = civue_rect_h(area) - 32.0;
      if (avail_w < 120.0) avail_w = 120.0;
      if (avail_h < 120.0) avail_h = 120.0;

      double aspect = is_16_9 ? (16.0 / 9.0) : (210.0 / 297.0);
      double pw = avail_h * aspect;
      double ph = avail_h;
      if (pw > avail_w) {
        pw = avail_w;
        ph = pw / aspect;
      }
      if (!app->preview_fit) {
        pw *= app->preview_zoom;
        ph *= app->preview_zoom;
      }
      if (pw > avail_w) pw = avail_w;
      if (ph > avail_h) ph = avail_h;

      civue_rect page_r = civue_rect_xywh(
          area.x0 + (civue_rect_w(area) - pw) * 0.5,
          area.y0 + (civue_rect_h(area) - ph) * 0.5,
          pw, ph);
      draw_synthetic_preview(ui, app, page_r);
    }

    /* Barre d'etat discrete en bas */
    div(flex, flex_row, items_center, justify_between, w(full), h(px(32)),
        px(4), bg(d->bg_surface), border_t(1), border_color(d->border_subtle)) {
      div(flex, flex_row, items_center, gap(2)) {
        div(size(px(8)), rounded(full), bg(d->success_fg)) {}
        text(app->compiler_summary[0] ? app->compiler_summary : "Maquette prête",
             text_size(px(UL_TEXT_XS)), text_color(d->fg_muted));
      }
      char zbuf[32];
      snprintf(zbuf, sizeof(zbuf), "%s · %s",
               ul_doc_type_label(app->core.project.doc_type),
               ul_language_code(app->core.project.language));
      text(zbuf, text_size(px(UL_TEXT_XS)), text_color(d->fg_subtle));
    }
  }
}
