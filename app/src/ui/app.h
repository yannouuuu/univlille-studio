#ifndef ULILLE_UI_APP_H
#define ULILLE_UI_APP_H

#include "build/job.h"
#include "preview/pdfium.h"
#include "studio.h"
#include "ui/design.h"
#include <civue/civue.h>

typedef struct {
  char message[256];
  bool is_error;
  bool visible;
  double shown_at;
  float duration_s;
} UlToast;

typedef struct {
  UlStudioCore core;
  UlDesign design;

  /* Etat UI */
  bool help_open;
  bool log_drawer_open;
  bool dirty_build;
  bool dirty_persist;
  uint64_t revision;
  double last_edit_time;
  double last_persist_time;
  double step_changed_at;
  int last_step;

  /* Toast */
  UlToast toast;

  /* Export & statut */
  char last_export_path[4096];
  char last_export_dir[4096];
  bool export_in_progress;
  void *pdf_export_thread;
  volatile bool pdf_export_done;
  bool pdf_export_ok;
  char pdf_export_dst[4096];
  char pdf_export_msg[256];
  bool disable_persist;

  /* Compilation asynchrone et apercu PDFium */
  UlBuildManager *builder;
  UlPdfViewer *pdf;
  UlBuildStatus build_status;
  UlPdfViewState pdf_view;
  float preview_zoom;
  bool preview_fit;
  int preview_page;

  /* Etat de l'apercu / erreurs */
  bool compiler_missing;
  bool pdfium_missing;
  char compiler_summary[256];
  char *compiler_log;
  char current_pdf_path[4096];
  uint8_t *current_pdf_bytes;
  size_t current_pdf_len;

  /* Navigation clavier */
  civue_id focus_ring_ids[128];
  size_t focus_ring_count;
} UlApp;

void ul_app_toast(UlApp *app, const char *msg, bool is_error);
void ul_app_mark_dirty(UlApp *app);
void ul_app_set_step(UlApp *app, UlStep step, civue_ui *ui);

void ul_sidebar_draw(civue_ui *ui, UlApp *app, civue_rect r);
void ul_shell_draw(civue_ui *ui, UlApp *app);
void ul_step_document_draw(civue_ui *ui, UlApp *app, float content_w);
void ul_step_style_draw(civue_ui *ui, UlApp *app, float content_w);
void ul_step_content_draw(civue_ui *ui, UlApp *app, float content_w);
void ul_step_export_draw(civue_ui *ui, UlApp *app, float content_w);
void ul_preview_draw(civue_ui *ui, UlApp *app, civue_rect r);

/* Actions d'export (impl. Phase 6, stubs surs en Phase 4/5) */
void ul_export_action_zip(UlApp *app);
void ul_export_action_dir(UlApp *app);
void ul_export_action_pdf(UlApp *app);
void ul_export_action_copy_latex(UlApp *app);
void ul_export_action_open_folder(UlApp *app);

#endif
