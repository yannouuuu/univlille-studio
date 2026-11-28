#ifndef ULILLE_BUILD_JOB_H
#define ULILLE_BUILD_JOB_H

#include "build/tectonic.h"
#include "state.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
  UL_BUILD_IDLE = 0,
  UL_BUILD_QUEUED = 1,
  UL_BUILD_RUNNING = 2,
  UL_BUILD_OK = 3,
  UL_BUILD_ERROR = 4,
  UL_BUILD_NO_COMPILER = 5
} UlBuildStatus;

typedef struct UlBuildManager UlBuildManager;

typedef struct {
  UlBuildStatus status;
  UlCompilerKind compiler_used;
  uint64_t revision;
  bool pdf_updated;      /* true une fois apres un nouveau PDF reussi */
  uint8_t *pdf_bytes;    /* copie malloc'd quand pdf_updated == true (caller free()) */
  size_t pdf_len;
  char pdf_path[4096];
  char summary[256];
  char *log;             /* copie malloc'd quand non NULL (caller free()) */
} UlBuildSnapshot;

UlBuildManager *ul_build_manager_new(const char *assets_root);
void ul_build_manager_free(UlBuildManager *bm);

/* Planifie une compilation (avec debounce 450 ms si immediate == false). */
void ul_build_manager_request(UlBuildManager *bm, const UlProject *p,
                              uint64_t revision, bool immediate);

/* A appeler sur le thread UI a chaque frame. */
UlBuildSnapshot ul_build_manager_poll(UlBuildManager *bm);

#endif
