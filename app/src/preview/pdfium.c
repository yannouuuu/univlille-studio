#include "preview/pdfium.h"
#include "io/log.h"
#include "platform/platform.h"
#include "ui/design.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Types ABI PDFium chromium/8179 (chargement dynamique via ul_dlopen/ul_dlsym) */
typedef void *FPDF_DOCUMENT;
typedef void *FPDF_PAGE;
typedef void *FPDF_BITMAP;
typedef int FPDF_BOOL;

typedef struct {
  int version;
  const char **m_pUserFontPaths;
  void *m_pIsolate;
  unsigned int m_v8EmbedderSlot;
} FPDF_LIBRARY_CONFIG_V2;

enum {
  UL_FPDF_BITMAP_BGRA = 4,
  UL_FPDF_ANNOT = 0x01,
  UL_FPDF_LCD_TEXT = 0x02,
};

typedef struct {
  void *lib;
  void (*InitLibraryWithConfig)(const FPDF_LIBRARY_CONFIG_V2 *cfg);
  void (*DestroyLibrary)(void);
  FPDF_DOCUMENT (*LoadMemDocument)(const void *data_buf, int size, const char *password);
  void (*CloseDocument)(FPDF_DOCUMENT doc);
  int (*GetPageCount)(FPDF_DOCUMENT doc);
  FPDF_PAGE (*LoadPage)(FPDF_DOCUMENT doc, int page_index);
  void (*ClosePage)(FPDF_PAGE page);
  float (*GetPageWidthF)(FPDF_PAGE page);
  float (*GetPageHeightF)(FPDF_PAGE page);
  FPDF_BITMAP (*BitmapCreateEx)(int width, int height, int format, void *first_scan, int stride);
  FPDF_BOOL (*BitmapFillRect)(FPDF_BITMAP bitmap, int left, int top, int width, int height, unsigned long color);
  void (*RenderPageBitmap)(FPDF_BITMAP bitmap, FPDF_PAGE page, int start_x, int start_y,
                           int size_x, int size_y, int rotate, int flags);
  void (*BitmapDestroy)(FPDF_BITMAP bitmap);
  bool loaded;
} PdfiumApi;

struct UlPdfViewer {
  PdfiumApi api;
  UlMutex *mu;
  UlCond *cv;
  UlThread *worker;
  bool stop;

  /* Document courant (copie sur le worker) */
  uint8_t *pending_pdf;
  size_t pending_pdf_len;
  uint64_t pdf_gen;
  int req_page;
  uint32_t req_max_dim;
  uint64_t req_seq;

  /* Resultat rendu par le worker (pret pour upload main thread) */
  bool ready_frame;
  uint8_t *ready_rgba;
  uint32_t ready_w;
  uint32_t ready_h;
  int ready_page;
  int ready_page_count;
  float ready_aspect;
  char ready_error[256];

  /* Etat main thread (textures civue) */
  civue_texture cur_tex;
  uint32_t cur_w;
  uint32_t cur_h;
  civue_texture prev_tex;
  double fade_start;
  int cur_page;
  int cur_page_count;
  float cur_aspect;
  bool rendering;
  bool has_doc;
  char error_msg[256];
  uint32_t textures_allocated;
  uint32_t textures_freed;
};

static bool try_load_pdfium_at(PdfiumApi *api, const char *path) {
  if (!path || !path[0] || !ul_file_exists(path)) return false;
  void *h = ul_dlopen(path);
  if (!h) return false;

  api->lib = h;
  api->InitLibraryWithConfig = ul_dlsym(h, "FPDF_InitLibraryWithConfig");
  api->DestroyLibrary        = ul_dlsym(h, "FPDF_DestroyLibrary");
  api->LoadMemDocument       = ul_dlsym(h, "FPDF_LoadMemDocument");
  api->CloseDocument         = ul_dlsym(h, "FPDF_CloseDocument");
  api->GetPageCount          = ul_dlsym(h, "FPDF_GetPageCount");
  api->LoadPage              = ul_dlsym(h, "FPDF_LoadPage");
  api->ClosePage             = ul_dlsym(h, "FPDF_ClosePage");
  api->GetPageWidthF         = ul_dlsym(h, "FPDF_GetPageWidthF");
  api->GetPageHeightF        = ul_dlsym(h, "FPDF_GetPageHeightF");
  api->BitmapCreateEx        = ul_dlsym(h, "FPDFBitmap_CreateEx");
  api->BitmapFillRect        = ul_dlsym(h, "FPDFBitmap_FillRect");
  api->RenderPageBitmap      = ul_dlsym(h, "FPDF_RenderPageBitmap");
  api->BitmapDestroy         = ul_dlsym(h, "FPDFBitmap_Destroy");

  if (!api->InitLibraryWithConfig || !api->DestroyLibrary ||
      !api->LoadMemDocument || !api->CloseDocument ||
      !api->GetPageCount || !api->LoadPage || !api->ClosePage ||
      !api->GetPageWidthF || !api->GetPageHeightF ||
      !api->BitmapCreateEx || !api->BitmapFillRect ||
      !api->RenderPageBitmap || !api->BitmapDestroy) {
    ul_dlclose(h);
    memset(api, 0, sizeof(*api));
    return false;
  }

  FPDF_LIBRARY_CONFIG_V2 cfg = {.version = 2};
  api->InitLibraryWithConfig(&cfg);
  api->loaded = true;
  return true;
}

static void load_pdfium(PdfiumApi *api) {
  memset(api, 0, sizeof(*api));
  if (getenv("ULILLE_DISABLE_PDFIUM")) return;

  const char *env_path = getenv("ULILLE_PDFIUM_PATH");
  if (try_load_pdfium_at(api, env_path)) return;

#if defined(_WIN32)
  const char *libname = "pdfium.dll";
#elif defined(__APPLE__)
  const char *libname = "libpdfium.dylib";
#else
  const char *libname = "libpdfium.so";
#endif

  char exe_dir[4096];
  if (ul_exe_dir(exe_dir, sizeof(exe_dir))) {
    char cand[4096];
    if (ul_path_join(cand, sizeof(cand), exe_dir, libname) &&
        try_load_pdfium_at(api, cand)) {
      return;
    }
#if defined(__APPLE__)
    snprintf(cand, sizeof(cand), "%s/../Frameworks/%s", exe_dir, libname);
    if (try_load_pdfium_at(api, cand)) return;
#endif
  }
}

/* Convertit BGRA non premultiplie (PDFium) vers RGBA8 premultiplie (civue). */
static void convert_bgra_to_premul_rgba(const uint8_t *bgra, uint8_t *rgba, size_t pixels) {
  for (size_t i = 0; i < pixels; i++) {
    uint8_t b = bgra[i * 4 + 0];
    uint8_t g = bgra[i * 4 + 1];
    uint8_t r = bgra[i * 4 + 2];
    uint8_t a = bgra[i * 4 + 3];
    if (a == 255) {
      rgba[i * 4 + 0] = r;
      rgba[i * 4 + 1] = g;
      rgba[i * 4 + 2] = b;
      rgba[i * 4 + 3] = 255;
    } else if (a == 0) {
      rgba[i * 4 + 0] = 0;
      rgba[i * 4 + 1] = 0;
      rgba[i * 4 + 2] = 0;
      rgba[i * 4 + 3] = 0;
    } else {
      rgba[i * 4 + 0] = (uint8_t)(((uint32_t)r * a + 127u) / 255u);
      rgba[i * 4 + 1] = (uint8_t)(((uint32_t)g * a + 127u) / 255u);
      rgba[i * 4 + 2] = (uint8_t)(((uint32_t)b * a + 127u) / 255u);
      rgba[i * 4 + 3] = a;
    }
  }
}

static void pdf_worker_main(void *arg) {
  UlPdfViewer *v = arg;
  uint8_t *doc_bytes = nullptr;
  size_t doc_len = 0;
  uint64_t doc_gen = 0;
  FPDF_DOCUMENT doc = nullptr;
  uint64_t handled_seq = 0;

  for (;;) {
    int page_idx = 0;
    uint32_t max_dim = 1200;
    uint8_t *new_bytes = nullptr;
    size_t new_len = 0;
    uint64_t new_gen = 0;
    bool has_new_pdf = false;

    ul_mutex_lock(v->mu);
    while (!v->stop && v->req_seq == handled_seq) {
      ul_cond_wait(v->cv, v->mu);
    }
    if (v->stop) {
      ul_mutex_unlock(v->mu);
      break;
    }
    handled_seq = v->req_seq;
    page_idx = v->req_page;
    max_dim = v->req_max_dim > 128 ? v->req_max_dim : 1200;
    if (v->pdf_gen != doc_gen) {
      new_gen = v->pdf_gen;
      new_len = v->pending_pdf_len;
      if (v->pending_pdf && new_len > 0) {
        new_bytes = malloc(new_len);
        if (new_bytes) memcpy(new_bytes, v->pending_pdf, new_len);
      }
      has_new_pdf = true;
    }
    ul_mutex_unlock(v->mu);

    if (has_new_pdf) {
      if (doc) {
        v->api.CloseDocument(doc);
        doc = nullptr;
      }
      free(doc_bytes);
      doc_bytes = new_bytes;
      doc_len = new_len;
      doc_gen = new_gen;
      if (doc_bytes && doc_len > 0) {
        doc = v->api.LoadMemDocument(doc_bytes, (int)doc_len, nullptr);
      }
    }

    uint8_t *out_rgba = nullptr;
    uint32_t out_w = 0, out_h = 0;
    int out_count = 0, out_page = 0;
    float out_aspect = 210.0f / 297.0f;
    char err_msg[256] = {0};

    if (!doc) {
      snprintf(err_msg, sizeof(err_msg), "Document PDF illisible par PDFium.");
    } else {
      out_count = v->api.GetPageCount(doc);
      if (out_count <= 0) {
        snprintf(err_msg, sizeof(err_msg), "Le PDF généré ne contient aucune page.");
      } else {
        if (page_idx < 0) page_idx = 0;
        if (page_idx >= out_count) page_idx = out_count - 1;
        out_page = page_idx;

        FPDF_PAGE page = v->api.LoadPage(doc, page_idx);
        if (!page) {
          snprintf(err_msg, sizeof(err_msg), "Impossible de charger la page %d.", page_idx + 1);
        } else {
          float pw = v->api.GetPageWidthF(page);
          float ph = v->api.GetPageHeightF(page);
          if (pw <= 1.0f || ph <= 1.0f) {
            pw = 595.0f;
            ph = 842.0f;
          }
          out_aspect = pw / ph;
          if (pw >= ph) {
            out_w = max_dim;
            out_h = (uint32_t)(max_dim * (ph / pw) + 0.5f);
          } else {
            out_h = max_dim;
            out_w = (uint32_t)(max_dim * (pw / ph) + 0.5f);
          }
          if (out_w < 64) out_w = 64;
          if (out_h < 64) out_h = 64;

          size_t nbytes = (size_t)out_w * (size_t)out_h * 4u;
          uint8_t *bgra = malloc(nbytes);
          out_rgba = malloc(nbytes);
          if (bgra && out_rgba) {
            FPDF_BITMAP bmp = v->api.BitmapCreateEx(
                (int)out_w, (int)out_h, UL_FPDF_BITMAP_BGRA, bgra, (int)out_w * 4);
            if (bmp) {
              v->api.BitmapFillRect(bmp, 0, 0, (int)out_w, (int)out_h, 0xFFFFFFFFUL);
              v->api.RenderPageBitmap(bmp, page, 0, 0, (int)out_w, (int)out_h,
                                      0, UL_FPDF_ANNOT | UL_FPDF_LCD_TEXT);
              v->api.BitmapDestroy(bmp);
              convert_bgra_to_premul_rgba(bgra, out_rgba, (size_t)out_w * (size_t)out_h);
            } else {
              free(out_rgba);
              out_rgba = nullptr;
              snprintf(err_msg, sizeof(err_msg), "Échec d'allocation bitmap PDFium.");
            }
          } else {
            free(out_rgba);
            out_rgba = nullptr;
          }
          free(bgra);
          v->api.ClosePage(page);
        }
      }
    }

    ul_mutex_lock(v->mu);
    free(v->ready_rgba);
    v->ready_rgba = out_rgba;
    v->ready_w = out_w;
    v->ready_h = out_h;
    v->ready_page = out_page;
    v->ready_page_count = out_count;
    v->ready_aspect = out_aspect;
    snprintf(v->ready_error, sizeof(v->ready_error), "%s", err_msg);
    v->ready_frame = true;
    ul_mutex_unlock(v->mu);

    civue_window_wake();
  }

  if (doc) v->api.CloseDocument(doc);
  free(doc_bytes);
}

UlPdfViewer *ul_pdf_viewer_new(void) {
  UlPdfViewer *v = calloc(1, sizeof(*v));
  if (!v) return nullptr;
  v->cur_aspect = 210.0f / 297.0f;
  load_pdfium(&v->api);
  v->mu = ul_mutex_new();
  v->cv = ul_cond_new();
  if (v->api.loaded) {
    v->worker = ul_thread_start(pdf_worker_main, v);
  } else {
    ul_log(UL_LOG_WARN, "PDFium non disponible — aperçu vectoriel désactivé.");
  }
  return v;
}

void ul_pdf_viewer_free(UlPdfViewer *v, civue_gfx *gfx) {
  if (!v) return;
  if (v->worker) {
    ul_mutex_lock(v->mu);
    v->stop = true;
    ul_cond_broadcast(v->cv);
    ul_mutex_unlock(v->mu);
    ul_thread_join(v->worker);
  }
  if (gfx) {
    if (v->cur_tex) {
      civue_gfx_free_texture(gfx, v->cur_tex);
      v->textures_freed++;
      v->cur_tex = 0;
    }
    if (v->prev_tex) {
      civue_gfx_free_texture(gfx, v->prev_tex);
      v->textures_freed++;
      v->prev_tex = 0;
    }
  }
  free(v->pending_pdf);
  free(v->ready_rgba);
  ul_cond_free(v->cv);
  ul_mutex_free(v->mu);
  if (v->api.loaded) {
    v->api.DestroyLibrary();
    ul_dlclose(v->api.lib);
  }
  free(v);
}

bool ul_pdf_viewer_is_available(const UlPdfViewer *v) {
  return v && v->api.loaded;
}

void ul_pdf_viewer_set_pdf(UlPdfViewer *v, const uint8_t *bytes, size_t len,
                           int page_index, uint32_t max_dim_px) {
  if (!v || !v->api.loaded || !bytes || len == 0) return;
  uint8_t *copy = malloc(len);
  if (!copy) return;
  memcpy(copy, bytes, len);

  ul_mutex_lock(v->mu);
  free(v->pending_pdf);
  v->pending_pdf = copy;
  v->pending_pdf_len = len;
  v->pdf_gen++;
  v->req_page = page_index;
  v->req_max_dim = max_dim_px;
  v->req_seq++;
  v->rendering = true;
  ul_cond_signal(v->cv);
  ul_mutex_unlock(v->mu);
}

void ul_pdf_viewer_request_page(UlPdfViewer *v, int page_index, uint32_t max_dim_px) {
  if (!v || !v->api.loaded) return;
  ul_mutex_lock(v->mu);
  if (v->pending_pdf && v->pending_pdf_len > 0) {
    v->req_page = page_index;
    v->req_max_dim = max_dim_px;
    v->req_seq++;
    v->rendering = true;
    ul_cond_signal(v->cv);
  }
  ul_mutex_unlock(v->mu);
}

UlPdfViewState ul_pdf_viewer_poll(UlPdfViewer *v, civue_ui *ui) {
  UlPdfViewState st = {.page_aspect = 210.0f / 297.0f};
  if (!v) return st;
  st.available = v->api.loaded;

  uint8_t *new_rgba = nullptr;
  uint32_t nw = 0, nh = 0;
  int npage = 0, ncount = 0;
  float naspect = 210.0f / 297.0f;
  char nerr[256] = {0};
  bool got = false;
  bool still_rendering = false;

  ul_mutex_lock(v->mu);
  if (v->ready_frame) {
    new_rgba = v->ready_rgba;
    v->ready_rgba = nullptr;
    nw = v->ready_w;
    nh = v->ready_h;
    npage = v->ready_page;
    ncount = v->ready_page_count;
    naspect = v->ready_aspect;
    snprintf(nerr, sizeof(nerr), "%s", v->ready_error);
    v->ready_frame = false;
    got = true;
  }
  still_rendering = v->rendering && !got;
  ul_mutex_unlock(v->mu);

  if (got) {
    v->rendering = false;
    v->cur_page = npage;
    v->cur_page_count = ncount;
    v->cur_aspect = naspect;
    snprintf(v->error_msg, sizeof(v->error_msg), "%s", nerr);

    if (new_rgba && ui && ui->gfx) {
      if (v->prev_tex) {
        civue_gfx_free_texture(ui->gfx, v->prev_tex);
        v->textures_freed++;
        v->prev_tex = 0;
      }
      if (v->cur_tex) {
        v->prev_tex = v->cur_tex;
      }
      v->cur_tex = civue_gfx_upload_image(ui->gfx, nw, nh, new_rgba);
      if (v->cur_tex) {
        v->textures_allocated++;
        v->cur_w = nw;
        v->cur_h = nh;
        v->has_doc = true;
        v->fade_start = ui->now;
      }
    }
    free(new_rgba);
  }

  float crossfade = 1.0f;
  if (v->prev_tex) {
    if (!ui || ui->reduce_motion) {
      if (ui && ui->gfx) {
        civue_gfx_free_texture(ui->gfx, v->prev_tex);
        v->textures_freed++;
      }
      v->prev_tex = 0;
    } else {
      double elapsed = ui->now - v->fade_start;
      if (elapsed >= UL_MOTION_SLOW) {
        if (ui->gfx) {
          civue_gfx_free_texture(ui->gfx, v->prev_tex);
          v->textures_freed++;
        }
        v->prev_tex = 0;
        crossfade = 1.0f;
      } else {
        crossfade = civue_cubic_bezier(0.22f, 1.0f, 0.36f, 1.0f,
                                       (float)(elapsed / UL_MOTION_SLOW));
        civue_request_repaint(ui);
      }
    }
  }

  st.current_tex = v->cur_tex;
  st.current_w = v->cur_w;
  st.current_h = v->cur_h;
  st.prev_tex = v->prev_tex;
  st.crossfade = crossfade;
  st.page_index = v->cur_page;
  st.page_count = v->cur_page_count;
  st.page_aspect = v->cur_aspect;
  st.rendering = still_rendering;
  st.has_document = v->has_doc;
  snprintf(st.error_msg, sizeof(st.error_msg), "%s", v->error_msg);
  st.textures_allocated = v->textures_allocated;
  st.textures_freed = v->textures_freed;
  return st;
}
