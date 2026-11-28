#include "build/job.h"
#include "latex/project.h"
#include "platform/platform.h"

#include <civue/civue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static constexpr uint32_t UL_DEBOUNCE_MS = 450;

struct UlBuildManager {
  char assets_root[4096];
  char work_dir[4096];

  UlMutex *mu;
  UlCond *cv;
  UlThread *worker;
  bool stop;
  volatile bool cancel_current;

  /* Requete en attente */
  bool has_request;
  UlProject req_project;
  uint64_t req_rev;
  uint64_t req_due_ms;

  /* Etat courant */
  UlBuildStatus status;
  UlCompilerKind compiler_used;
  uint64_t done_rev;
  bool pdf_dirty;
  uint8_t *pdf_bytes;
  size_t pdf_len;
  char pdf_path[4096];
  char summary[256];
  char *log;
};

static void build_worker_main(void *arg) {
  UlBuildManager *bm = arg;

  for (;;) {
    UlProject job_proj;
    memset(&job_proj, 0, sizeof(job_proj));
    uint64_t job_rev = 0;

    ul_mutex_lock(bm->mu);
    for (;;) {
      if (bm->stop) {
        ul_mutex_unlock(bm->mu);
        return;
      }
      if (!bm->has_request) {
        ul_cond_wait(bm->cv, bm->mu);
        continue;
      }
      uint64_t now = ul_now_ms();
      if (now < bm->req_due_ms) {
        uint32_t wait_ms = (uint32_t)(bm->req_due_ms - now);
        if (wait_ms > 50) wait_ms = 50;
        ul_cond_timedwait(bm->cv, bm->mu, wait_ms);
        continue;
      }
      /* On prend le job */
      ul_project_copy(&job_proj, &bm->req_project);
      job_rev = bm->req_rev;
      bm->has_request = false;
      bm->cancel_current = false;
      bm->status = UL_BUILD_RUNNING;
      snprintf(bm->summary, sizeof(bm->summary),
               "Compilation LaTeX en cours…");
      ul_mutex_unlock(bm->mu);
      break;
    }

    civue_window_wake();

    UlCompilerInfo ci = ul_detect_compiler(false);
    if (ci.kind == UL_COMPILER_NONE) {
      ul_mutex_lock(bm->mu);
      bm->status = UL_BUILD_NO_COMPILER;
      bm->compiler_used = UL_COMPILER_NONE;
      bm->done_rev = job_rev;
      snprintf(bm->summary, sizeof(bm->summary),
               "Tectonic et LuaLaTeX absents — aperçu PDF indisponible (export ZIP actif).");
      free(bm->log);
      bm->log = nullptr;
      ul_mutex_unlock(bm->mu);
      ul_project_free(&job_proj);
      civue_window_wake();
      continue;
    }

    bool staged = ul_project_stage_build_dir(&job_proj, bm->assets_root, bm->work_dir);
    UlCompileResult cr = {0};
    bool ok = false;
    if (staged) {
      ok = ul_compile_project_dir(bm->work_dir, false, 120000, &bm->cancel_current, &cr);
    } else {
      snprintf(cr.summary, sizeof(cr.summary), "Impossible de préparer le dossier de compilation.");
    }

    uint8_t *pdf_data = nullptr;
    size_t pdf_len = 0;
    if (ok) {
      if (!ul_read_file(cr.pdf_path, &pdf_data, &pdf_len) || pdf_len == 0) {
        ok = false;
        free(pdf_data);
        pdf_data = nullptr;
        pdf_len = 0;
        snprintf(cr.summary, sizeof(cr.summary), "PDF compilé introuvable.");
      }
    }

    ul_mutex_lock(bm->mu);
    if (!bm->cancel_current && !bm->has_request) {
      bm->compiler_used = cr.used_compiler;
      bm->done_rev = job_rev;
      free(bm->log);
      bm->log = cr.log ? strdup(cr.log) : nullptr;
      snprintf(bm->summary, sizeof(bm->summary), "%s", cr.summary);
      if (ok && pdf_data) {
        free(bm->pdf_bytes);
        bm->pdf_bytes = pdf_data;
        bm->pdf_len = pdf_len;
        pdf_data = nullptr;
        snprintf(bm->pdf_path, sizeof(bm->pdf_path), "%s", cr.pdf_path);
        bm->pdf_dirty = true;
        bm->status = UL_BUILD_OK;
      } else if (!cr.cancelled) {
        bm->status = UL_BUILD_ERROR;
      }
    }
    ul_mutex_unlock(bm->mu);

    free(pdf_data);
    ul_compile_result_free(&cr);
    ul_project_free(&job_proj);
    civue_window_wake();
  }
}

UlBuildManager *ul_build_manager_new(const char *assets_root) {
  UlBuildManager *bm = calloc(1, sizeof(*bm));
  if (!bm) return nullptr;
  if (assets_root) snprintf(bm->assets_root, sizeof(bm->assets_root), "%s", assets_root);
  if (!ul_make_temp_dir("ulille-live", bm->work_dir, sizeof(bm->work_dir))) {
    free(bm);
    return nullptr;
  }
  bm->mu = ul_mutex_new();
  bm->cv = ul_cond_new();
  bm->worker = ul_thread_start(build_worker_main, bm);
  return bm;
}

void ul_build_manager_free(UlBuildManager *bm) {
  if (!bm) return;
  ul_mutex_lock(bm->mu);
  bm->stop = true;
  bm->cancel_current = true;
  ul_cond_broadcast(bm->cv);
  ul_mutex_unlock(bm->mu);
  if (bm->worker) ul_thread_join(bm->worker);
  ul_project_free(&bm->req_project);
  free(bm->pdf_bytes);
  free(bm->log);
  ul_cond_free(bm->cv);
  ul_mutex_free(bm->mu);
  if (bm->work_dir[0]) ul_remove_tree(bm->work_dir);
  free(bm);
}

void ul_build_manager_request(UlBuildManager *bm, const UlProject *p,
                              uint64_t revision, bool immediate) {
  if (!bm || !p) return;
  ul_mutex_lock(bm->mu);
  ul_project_copy(&bm->req_project, p);
  bm->req_rev = revision;
  bm->req_due_ms = ul_now_ms() + (immediate ? 0u : UL_DEBOUNCE_MS);
  bm->has_request = true;
  bm->cancel_current = true;
  if (bm->status != UL_BUILD_RUNNING) {
    bm->status = UL_BUILD_QUEUED;
    snprintf(bm->summary, sizeof(bm->summary),
             immediate ? "Préparation de la compilation…" : "Mise à jour planifiée…");
  }
  ul_cond_signal(bm->cv);
  ul_mutex_unlock(bm->mu);
}

UlBuildSnapshot ul_build_manager_poll(UlBuildManager *bm) {
  UlBuildSnapshot snap = {0};
  if (!bm) return snap;
  ul_mutex_lock(bm->mu);
  snap.status = bm->status;
  snap.compiler_used = bm->compiler_used;
  snap.revision = bm->done_rev;
  snprintf(snap.pdf_path, sizeof(snap.pdf_path), "%s", bm->pdf_path);
  snprintf(snap.summary, sizeof(snap.summary), "%s", bm->summary);
  if (bm->pdf_dirty && bm->pdf_bytes && bm->pdf_len > 0) {
    snap.pdf_bytes = malloc(bm->pdf_len);
    if (snap.pdf_bytes) {
      memcpy(snap.pdf_bytes, bm->pdf_bytes, bm->pdf_len);
      snap.pdf_len = bm->pdf_len;
      snap.pdf_updated = true;
      bm->pdf_dirty = false;
    }
  }
  if (bm->log) snap.log = strdup(bm->log);
  ul_mutex_unlock(bm->mu);
  return snap;
}
