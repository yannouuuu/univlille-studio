#include "io/log.h"
#include "platform/platform.h"

#include <stdarg.h>
#include <stdio.h>

static UlMutex *g_log_mutex = nullptr;

static void ensure_mutex(void) {
  if (!g_log_mutex) g_log_mutex = ul_mutex_new();
}

void ul_log(UlLogLevel level, const char *fmt, ...) {
  ensure_mutex();
  const char *tag = "INFO";
  if (level == UL_LOG_WARN) tag = "WARN";
  else if (level == UL_LOG_ERROR) tag = "ERR ";

  ul_mutex_lock(g_log_mutex);
  fprintf(stderr, "[ulille %s] ", tag);
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fprintf(stderr, "\n");
  ul_mutex_unlock(g_log_mutex);
}
