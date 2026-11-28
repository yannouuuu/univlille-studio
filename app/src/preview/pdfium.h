#ifndef ULILLE_PREVIEW_PDFIUM_H
#define ULILLE_PREVIEW_PDFIUM_H

#include <civue/civue.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct UlPdfViewer UlPdfViewer;

typedef struct {
  civue_texture current_tex;
  uint32_t current_w;
  uint32_t current_h;
  civue_texture prev_tex;
  float crossfade; /* 0..1 */
  int page_index;
  int page_count;
  float page_aspect; /* width / height */
  bool available;
  bool rendering;
  bool has_document;
  char error_msg[256];
  uint32_t textures_allocated;
  uint32_t textures_freed;
} UlPdfViewState;

UlPdfViewer *ul_pdf_viewer_new(void);
void ul_pdf_viewer_free(UlPdfViewer *v, civue_gfx *gfx);

bool ul_pdf_viewer_is_available(const UlPdfViewer *v);

/* Charge de nouveaux octets PDF (copies en interne) et lance le rendu de page_index. */
void ul_pdf_viewer_set_pdf(UlPdfViewer *v, const uint8_t *bytes, size_t len,
                           int page_index, uint32_t max_dim_px);

/* Demande le rendu d'une autre page ou d'une nouvelle resolution. */
void ul_pdf_viewer_request_page(UlPdfViewer *v, int page_index, uint32_t max_dim_px);

/* A appeler sur le thread UI a chaque frame pour uploader la texture prete et avancer le crossfade. */
UlPdfViewState ul_pdf_viewer_poll(UlPdfViewer *v, civue_ui *ui);

#endif
