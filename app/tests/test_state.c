#include "io/json.h"
#include "state.h"
#include "test_assert.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  size_t n_univ = 0;
  const UlUniversity *univs = ul_universities(&n_univ);
  UL_CHECK(n_univ >= 1);
  UL_CHECK(strcmp(univs[0].id, "ulille") == 0);

  UlProject p;
  ul_project_init(&p);
  UL_CHECK(p.doc_type == UL_DOC_RAPPORT);
  UL_CHECK(ul_project_validate(&p).valid);

  /* Couleur invalide -> erreur de validation */
  snprintf(p.style.accent, sizeof(p.style.accent), "ZZZZZZ");
  UlValidationResult vr = ul_project_validate(&p);
  UL_CHECK(!vr.valid);
  UL_CHECK(vr.error_count >= 1);

  /* Retour preset Sobre */
  ul_style_apply_preset(&p.style, UL_PRESET_SOBRE, p.doc_type);
  UL_CHECK(ul_project_validate(&p).valid);

  /* Participants compte-rendu */
  ul_project_reset_content(&p, UL_DOC_COMPTE_RENDU, UL_LANG_FR);
  size_t before = p.cr_participant_count;
  UL_CHECK(ul_project_add_participant(&p, "Jean Test", "Membre", true));
  UL_CHECK(p.cr_participant_count == before + 1);
  UL_CHECK(ul_project_remove_participant(&p, before));
  UL_CHECK(p.cr_participant_count == before);

  /* Roundtrip JSON */
  bool dm = true, sc = true;
  char *json = ul_project_to_json(&p, dm, sc);
  UL_CHECK(json != nullptr);

  UlProject p2;
  ul_project_init(&p2);
  bool dm2 = false, sc2 = false;
  UL_CHECK(ul_project_from_json(json, &p2, &dm2, &sc2));
  UL_CHECK(dm2 == true && sc2 == true);
  UL_CHECK(p2.doc_type == UL_DOC_COMPTE_RENDU);
  UL_CHECK(p2.cr_participant_count == p.cr_participant_count);
  UL_CHECK(strcmp(p2.cr_title, p.cr_title) == 0);

  free(json);
  ul_project_free(&p2);
  ul_project_free(&p);
  printf("PASS test_state\n");
  return 0;
}
