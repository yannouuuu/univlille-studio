#ifndef ULILLE_IO_LOG_H
#define ULILLE_IO_LOG_H

typedef enum {
  UL_LOG_INFO = 0,
  UL_LOG_WARN = 1,
  UL_LOG_ERROR = 2,
} UlLogLevel;

void ul_log(UlLogLevel level, const char *fmt, ...);

#endif
