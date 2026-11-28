#include "io/json.h"
#include "cJSON.h"

#include <stdio.h>
#include <string.h>

static void add_str(cJSON *obj, const char *key, const char *val) {
  cJSON_AddStringToObject(obj, key, val ? val : "");
}

static void read_str_slot(const cJSON *obj, const char *key, char **slot) {
  const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
  if (cJSON_IsString(it) && it->valuestring) {
    ul_str_set(slot, it->valuestring);
  }
}

static void read_hex_field(const cJSON *obj, const char *key, char out[8]) {
  const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
  if (cJSON_IsString(it) && it->valuestring) {
    char norm[8];
    if (ul_hex_normalize(it->valuestring, norm)) {
      memcpy(out, norm, 8);
    }
  }
}

static int parse_doc_type(const char *s) {
  if (!s) return UL_DOC_RAPPORT;
  if (strcmp(s, "lettre") == 0) return UL_DOC_LETTRE;
  if (strcmp(s, "compte-rendu") == 0) return UL_DOC_COMPTE_RENDU;
  if (strcmp(s, "presentation") == 0) return UL_DOC_PRESENTATION;
  return UL_DOC_RAPPORT;
}

static int parse_preset(const char *s) {
  if (!s) return UL_PRESET_INSTITUTIONNEL;
  if (strcmp(s, "sobre") == 0) return UL_PRESET_SOBRE;
  if (strcmp(s, "contraste") == 0) return UL_PRESET_CONTRASTE;
  if (strcmp(s, "personnalise") == 0) return UL_PRESET_PERSONNALISE;
  return UL_PRESET_INSTITUTIONNEL;
}

static const char *preset_id_str(UlPresetId id) {
  switch (id) {
    case UL_PRESET_SOBRE: return "sobre";
    case UL_PRESET_CONTRASTE: return "contraste";
    case UL_PRESET_PERSONNALISE: return "personnalise";
    default: return "institutionnel";
  }
}

static int parse_beamer_theme(const char *s) {
  if (!s) return UL_BEAMER_PROJET;
  if (strcmp(s, "institutionnelClair") == 0) return UL_BEAMER_INST_CLAIR;
  if (strcmp(s, "institutionnelFonce") == 0) return UL_BEAMER_INST_FONCE;
  return UL_BEAMER_PROJET;
}

static int parse_font(const char *s, int fallback) {
  if (!s) return fallback;
  if (strcmp(s, "Spectral") == 0) return UL_FONT_SPECTRAL;
  if (strcmp(s, "Marianne") == 0) return UL_FONT_MARIANNE;
  return fallback;
}

char *ul_project_to_json(const UlProject *p, bool dark_mode, bool sidebar_collapsed) {
  if (!p) return nullptr;
  cJSON *root = cJSON_CreateObject();
  if (!root) return nullptr;

  cJSON_AddNumberToObject(root, "schema_version", 1);
  add_str(root, "university_id", p->university_id);
  add_str(root, "doc_type", ul_doc_type_id(p->doc_type));
  add_str(root, "language", ul_language_code(p->language));

  cJSON *ui = cJSON_AddObjectToObject(root, "ui");
  cJSON_AddBoolToObject(ui, "dark_mode", dark_mode);
  cJSON_AddBoolToObject(ui, "sidebar_collapsed", sidebar_collapsed);

  cJSON *st = cJSON_AddObjectToObject(root, "style");
  add_str(st, "preset", preset_id_str(p->style.preset));
  add_str(st, "fond", p->style.fond);
  add_str(st, "texte", p->style.texte);
  add_str(st, "structure", p->style.structure);
  add_str(st, "accent", p->style.accent);
  add_str(st, "surligneur", p->style.surligneur);
  add_str(st, "liens", p->style.liens);
  add_str(st, "cover_fond", p->style.cover_fond);
  add_str(st, "cover_bloc", p->style.cover_bloc);
  add_str(st, "cover_texte", p->style.cover_texte);
  cJSON_AddNumberToObject(st, "logo_variant", (int)p->style.logo_variant);
  cJSON_AddNumberToObject(st, "cover_logo_variant", (int)p->style.cover_logo_variant);
  cJSON_AddNumberToObject(st, "logo_height_cm", p->style.logo_height_cm);
  add_str(st, "main_font", ul_font_name(p->style.main_font));
  add_str(st, "sans_font", ul_font_name(p->style.sans_font));
  cJSON_AddNumberToObject(st, "font_size_pt", p->style.font_size_pt);
  cJSON_AddNumberToObject(st, "linespread", p->style.linespread);
  cJSON_AddBoolToObject(st, "twoside", p->style.twoside);
  add_str(st, "beamer_theme", ul_beamer_theme_option(p->style.beamer_theme));

  cJSON *meta = cJSON_AddObjectToObject(root, "meta");
  add_str(meta, "title", p->title);
  add_str(meta, "subtitle", p->subtitle);
  add_str(meta, "author", p->author);
  add_str(meta, "direction", p->direction);
  add_str(meta, "date", p->date);
  add_str(meta, "slug", p->slug);

  cJSON *rep = cJSON_AddObjectToObject(root, "rapport");
  add_str(rep, "subject", p->report_subject);
  cJSON_AddBoolToObject(rep, "toc", p->report_toc);
  cJSON *rep_secs = cJSON_AddArrayToObject(rep, "sections");
  for (size_t i = 0; i < p->report_section_count; i++) {
    cJSON *item = cJSON_CreateObject();
    add_str(item, "title", p->report_sections[i].title);
    add_str(item, "body", p->report_sections[i].body);
    cJSON_AddItemToArray(rep_secs, item);
  }

  cJSON *let = cJSON_AddObjectToObject(root, "lettre");
  add_str(let, "direction", p->letter_direction);
  add_str(let, "emitter", p->letter_emitter);
  add_str(let, "address", p->letter_address);
  add_str(let, "recipient", p->letter_recipient);
  add_str(let, "location_date", p->letter_location_date);
  add_str(let, "object", p->letter_object);
  add_str(let, "body", p->letter_body);
  add_str(let, "signature", p->letter_signature);

  cJSON *cr = cJSON_AddObjectToObject(root, "compte_rendu");
  add_str(cr, "title", p->cr_title);
  add_str(cr, "date", p->cr_date);
  add_str(cr, "location", p->cr_location);
  cJSON_AddBoolToObject(cr, "toc", p->cr_toc);
  cJSON *parts = cJSON_AddArrayToObject(cr, "participants");
  for (size_t i = 0; i < p->cr_participant_count; i++) {
    cJSON *item = cJSON_CreateObject();
    add_str(item, "name", p->cr_participants[i].name);
    add_str(item, "role", p->cr_participants[i].role);
    cJSON_AddBoolToObject(item, "present", p->cr_participants[i].present);
    cJSON_AddItemToArray(parts, item);
  }
  cJSON *cr_secs = cJSON_AddArrayToObject(cr, "sections");
  for (size_t i = 0; i < p->cr_section_count; i++) {
    cJSON *item = cJSON_CreateObject();
    add_str(item, "title", p->cr_sections[i].title);
    add_str(item, "body", p->cr_sections[i].body);
    cJSON_AddItemToArray(cr_secs, item);
  }

  cJSON *prez = cJSON_AddObjectToObject(root, "presentation");
  cJSON_AddBoolToObject(prez, "toc_sections", p->prez_toc_sections);
  cJSON *slides = cJSON_AddArrayToObject(prez, "slides");
  for (size_t i = 0; i < p->prez_slide_count; i++) {
    cJSON *item = cJSON_CreateObject();
    add_str(item, "section", p->prez_slides[i].section);
    add_str(item, "title", p->prez_slides[i].title);
    add_str(item, "subtitle", p->prez_slides[i].subtitle);
    add_str(item, "body", p->prez_slides[i].body);
    add_str(item, "alert_text", p->prez_slides[i].alert_text);
    add_str(item, "block_title", p->prez_slides[i].block_title);
    add_str(item, "block_body", p->prez_slides[i].block_body);
    cJSON_AddItemToArray(slides, item);
  }

  char *out = cJSON_Print(root);
  cJSON_Delete(root);
  return out;
}

bool ul_project_from_json(const char *json_str, UlProject *out_p,
                          bool *out_dark_mode, bool *out_sidebar_collapsed) {
  if (!json_str || !out_p) return false;
  cJSON *root = cJSON_Parse(json_str);
  if (!root || !cJSON_IsObject(root)) {
    cJSON_Delete(root);
    return false;
  }

  UlProject p;
  ul_project_init(&p);

  const cJSON *uid = cJSON_GetObjectItemCaseSensitive(root, "university_id");
  if (cJSON_IsString(uid) && uid->valuestring) {
    snprintf(p.university_id, sizeof(p.university_id), "%s", uid->valuestring);
  }
  const cJSON *dt = cJSON_GetObjectItemCaseSensitive(root, "doc_type");
  if (cJSON_IsString(dt)) p.doc_type = (UlDocType)parse_doc_type(dt->valuestring);

  const cJSON *lang = cJSON_GetObjectItemCaseSensitive(root, "language");
  if (cJSON_IsString(lang) && lang->valuestring && strcmp(lang->valuestring, "en") == 0) {
    p.language = UL_LANG_EN;
  } else {
    p.language = UL_LANG_FR;
  }

  ul_project_reset_content(&p, p.doc_type, p.language);
  ul_style_apply_preset(&p.style, UL_PRESET_INSTITUTIONNEL, (int)p.doc_type);

  const cJSON *ui = cJSON_GetObjectItemCaseSensitive(root, "ui");
  if (cJSON_IsObject(ui)) {
    const cJSON *dm = cJSON_GetObjectItemCaseSensitive(ui, "dark_mode");
    const cJSON *sc = cJSON_GetObjectItemCaseSensitive(ui, "sidebar_collapsed");
    if (out_dark_mode && cJSON_IsBool(dm)) *out_dark_mode = cJSON_IsTrue(dm);
    if (out_sidebar_collapsed && cJSON_IsBool(sc)) *out_sidebar_collapsed = cJSON_IsTrue(sc);
  }

  const cJSON *st = cJSON_GetObjectItemCaseSensitive(root, "style");
  if (cJSON_IsObject(st)) {
    const cJSON *pr = cJSON_GetObjectItemCaseSensitive(st, "preset");
    if (cJSON_IsString(pr)) {
      UlPresetId pid = (UlPresetId)parse_preset(pr->valuestring);
      ul_style_apply_preset(&p.style, pid, (int)p.doc_type);
    }
    read_hex_field(st, "fond", p.style.fond);
    read_hex_field(st, "texte", p.style.texte);
    read_hex_field(st, "structure", p.style.structure);
    read_hex_field(st, "accent", p.style.accent);
    read_hex_field(st, "surligneur", p.style.surligneur);
    read_hex_field(st, "liens", p.style.liens);
    read_hex_field(st, "cover_fond", p.style.cover_fond);
    read_hex_field(st, "cover_bloc", p.style.cover_bloc);
    read_hex_field(st, "cover_texte", p.style.cover_texte);

    const cJSON *lv = cJSON_GetObjectItemCaseSensitive(st, "logo_variant");
    if (cJSON_IsNumber(lv) && lv->valueint >= 0 && lv->valueint < UL_LOGO_COUNT) {
      p.style.logo_variant = (UlLogoVariant)lv->valueint;
    }
    const cJSON *clv = cJSON_GetObjectItemCaseSensitive(st, "cover_logo_variant");
    if (cJSON_IsNumber(clv) && clv->valueint >= 0 && clv->valueint < UL_LOGO_COUNT) {
      p.style.cover_logo_variant = (UlLogoVariant)clv->valueint;
    }
    const cJSON *lh = cJSON_GetObjectItemCaseSensitive(st, "logo_height_cm");
    if (cJSON_IsNumber(lh) && lh->valuedouble >= 0.5 && lh->valuedouble <= 6.0) {
      p.style.logo_height_cm = (float)lh->valuedouble;
    }
    const cJSON *mf = cJSON_GetObjectItemCaseSensitive(st, "main_font");
    if (cJSON_IsString(mf)) p.style.main_font = (UlFontChoice)parse_font(mf->valuestring, UL_FONT_MARIANNE);
    const cJSON *sf = cJSON_GetObjectItemCaseSensitive(st, "sans_font");
    if (cJSON_IsString(sf)) p.style.sans_font = (UlFontChoice)parse_font(sf->valuestring, UL_FONT_SPECTRAL);
    const cJSON *fs = cJSON_GetObjectItemCaseSensitive(st, "font_size_pt");
    if (cJSON_IsNumber(fs) && fs->valueint >= 8 && fs->valueint <= 12) {
      p.style.font_size_pt = fs->valueint;
    }
    const cJSON *ls = cJSON_GetObjectItemCaseSensitive(st, "linespread");
    if (cJSON_IsNumber(ls) && ls->valuedouble >= 0.9 && ls->valuedouble <= 2.2) {
      p.style.linespread = (float)ls->valuedouble;
    }
    const cJSON *tw = cJSON_GetObjectItemCaseSensitive(st, "twoside");
    if (cJSON_IsBool(tw)) p.style.twoside = cJSON_IsTrue(tw);
    const cJSON *bt = cJSON_GetObjectItemCaseSensitive(st, "beamer_theme");
    if (cJSON_IsString(bt)) p.style.beamer_theme = (UlBeamerTheme)parse_beamer_theme(bt->valuestring);
  }

  const cJSON *meta = cJSON_GetObjectItemCaseSensitive(root, "meta");
  if (cJSON_IsObject(meta)) {
    read_str_slot(meta, "title", &p.title);
    read_str_slot(meta, "subtitle", &p.subtitle);
    read_str_slot(meta, "author", &p.author);
    read_str_slot(meta, "direction", &p.direction);
    read_str_slot(meta, "date", &p.date);
    read_str_slot(meta, "slug", &p.slug);
  }

  const cJSON *rep = cJSON_GetObjectItemCaseSensitive(root, "rapport");
  if (cJSON_IsObject(rep)) {
    read_str_slot(rep, "subject", &p.report_subject);
    const cJSON *toc = cJSON_GetObjectItemCaseSensitive(rep, "toc");
    if (cJSON_IsBool(toc)) p.report_toc = cJSON_IsTrue(toc);
    const cJSON *secs = cJSON_GetObjectItemCaseSensitive(rep, "sections");
    if (cJSON_IsArray(secs) && cJSON_GetArraySize(secs) > 0) {
      while (p.report_section_count > 0) ul_project_remove_report_section(&p, 0);
      cJSON *item = nullptr;
      cJSON_ArrayForEach(item, secs) {
        if (!cJSON_IsObject(item)) continue;
        const cJSON *t = cJSON_GetObjectItemCaseSensitive(item, "title");
        const cJSON *b = cJSON_GetObjectItemCaseSensitive(item, "body");
        ul_project_add_report_section(&p,
            cJSON_IsString(t) ? t->valuestring : "",
            cJSON_IsString(b) ? b->valuestring : "");
      }
    }
  }

  const cJSON *let = cJSON_GetObjectItemCaseSensitive(root, "lettre");
  if (cJSON_IsObject(let)) {
    read_str_slot(let, "direction", &p.letter_direction);
    read_str_slot(let, "emitter", &p.letter_emitter);
    read_str_slot(let, "address", &p.letter_address);
    read_str_slot(let, "recipient", &p.letter_recipient);
    read_str_slot(let, "location_date", &p.letter_location_date);
    read_str_slot(let, "object", &p.letter_object);
    read_str_slot(let, "body", &p.letter_body);
    read_str_slot(let, "signature", &p.letter_signature);
  }

  const cJSON *cr = cJSON_GetObjectItemCaseSensitive(root, "compte_rendu");
  if (cJSON_IsObject(cr)) {
    read_str_slot(cr, "title", &p.cr_title);
    read_str_slot(cr, "date", &p.cr_date);
    read_str_slot(cr, "location", &p.cr_location);
    const cJSON *toc = cJSON_GetObjectItemCaseSensitive(cr, "toc");
    if (cJSON_IsBool(toc)) p.cr_toc = cJSON_IsTrue(toc);
    const cJSON *parts = cJSON_GetObjectItemCaseSensitive(cr, "participants");
    if (cJSON_IsArray(parts)) {
      while (p.cr_participant_count > 0) ul_project_remove_participant(&p, 0);
      cJSON *item = nullptr;
      cJSON_ArrayForEach(item, parts) {
        if (!cJSON_IsObject(item)) continue;
        const cJSON *n = cJSON_GetObjectItemCaseSensitive(item, "name");
        const cJSON *r = cJSON_GetObjectItemCaseSensitive(item, "role");
        const cJSON *pr = cJSON_GetObjectItemCaseSensitive(item, "present");
        ul_project_add_participant(&p,
            cJSON_IsString(n) ? n->valuestring : "",
            cJSON_IsString(r) ? r->valuestring : "",
            cJSON_IsBool(pr) && cJSON_IsTrue(pr));
      }
    }
    const cJSON *secs = cJSON_GetObjectItemCaseSensitive(cr, "sections");
    if (cJSON_IsArray(secs) && cJSON_GetArraySize(secs) > 0) {
      while (p.cr_section_count > 0) ul_project_remove_cr_section(&p, 0);
      cJSON *item = nullptr;
      cJSON_ArrayForEach(item, secs) {
        if (!cJSON_IsObject(item)) continue;
        const cJSON *t = cJSON_GetObjectItemCaseSensitive(item, "title");
        const cJSON *b = cJSON_GetObjectItemCaseSensitive(item, "body");
        ul_project_add_cr_section(&p,
            cJSON_IsString(t) ? t->valuestring : "",
            cJSON_IsString(b) ? b->valuestring : "");
      }
    }
  }

  const cJSON *prez = cJSON_GetObjectItemCaseSensitive(root, "presentation");
  if (cJSON_IsObject(prez)) {
    const cJSON *toc = cJSON_GetObjectItemCaseSensitive(prez, "toc_sections");
    if (cJSON_IsBool(toc)) p.prez_toc_sections = cJSON_IsTrue(toc);
    const cJSON *slides = cJSON_GetObjectItemCaseSensitive(prez, "slides");
    if (cJSON_IsArray(slides) && cJSON_GetArraySize(slides) > 0) {
      while (p.prez_slide_count > 0) ul_project_remove_slide(&p, 0);
      cJSON *item = nullptr;
      cJSON_ArrayForEach(item, slides) {
        if (!cJSON_IsObject(item)) continue;
        const cJSON *sec = cJSON_GetObjectItemCaseSensitive(item, "section");
        const cJSON *t = cJSON_GetObjectItemCaseSensitive(item, "title");
        const cJSON *sub = cJSON_GetObjectItemCaseSensitive(item, "subtitle");
        const cJSON *b = cJSON_GetObjectItemCaseSensitive(item, "body");
        const cJSON *al = cJSON_GetObjectItemCaseSensitive(item, "alert_text");
        const cJSON *bt = cJSON_GetObjectItemCaseSensitive(item, "block_title");
        const cJSON *bb = cJSON_GetObjectItemCaseSensitive(item, "block_body");
        ul_project_add_slide_full(&p,
            cJSON_IsString(sec) ? sec->valuestring : "",
            cJSON_IsString(t) ? t->valuestring : "",
            cJSON_IsString(sub) ? sub->valuestring : "",
            cJSON_IsString(b) ? b->valuestring : "",
            cJSON_IsString(al) ? al->valuestring : "",
            cJSON_IsString(bt) ? bt->valuestring : "",
            cJSON_IsString(bb) ? bb->valuestring : "");
      }
    }
  }

  cJSON_Delete(root);
  ul_project_free(out_p);
  *out_p = p;
  return true;
}
