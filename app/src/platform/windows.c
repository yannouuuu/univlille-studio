#if defined(_WIN32)

#include "platform/platform.h"

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static wchar_t *utf8_to_wide(const char *s) {
  if (!s) return nullptr;
  int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
  if (len <= 0) return nullptr;
  wchar_t *w = malloc((size_t)len * sizeof(wchar_t));
  if (!w) return nullptr;
  if (MultiByteToWideChar(CP_UTF8, 0, s, -1, w, len) <= 0) {
    free(w);
    return nullptr;
  }
  return w;
}

static char *wide_to_utf8(const wchar_t *w) {
  if (!w) return nullptr;
  int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  if (len <= 0) return nullptr;
  char *s = malloc((size_t)len);
  if (!s) return nullptr;
  if (WideCharToMultiByte(CP_UTF8, 0, w, -1, s, len, nullptr, nullptr) <= 0) {
    free(s);
    return nullptr;
  }
  return s;
}

void ul_path_normalize(char *path) {
  if (!path) return;
  for (char *p = path; *p; p++) {
    if (*p == '\\') *p = '/';
  }
  size_t len = strlen(path);
  while (len > 1 && path[len - 1] == '/') {
    if (len == 3 && path[1] == ':') break;
    path[--len] = '\0';
  }
}

bool ul_path_join(char *out, size_t cap, const char *a, const char *b) {
  if (!out || cap == 0 || !a || !b) return false;
  if (a[0] == '\0') {
    int n = snprintf(out, cap, "%s", b);
    if (n < 0 || (size_t)n >= cap) return false;
    ul_path_normalize(out);
    return true;
  }
  size_t alen = strlen(a);
  bool has_sep = (a[alen - 1] == '/' || a[alen - 1] == '\\');
  while (*b == '/' || *b == '\\') b++;
  int n = snprintf(out, cap, has_sep ? "%s%s" : "%s/%s", a, b);
  if (n < 0 || (size_t)n >= cap) return false;
  for (char *p = out; *p; p++) {
    if (*p == '\\') *p = '/';
  }
  return true;
}

bool ul_path_dirname(const char *path, char *out, size_t cap) {
  if (!path || !out || cap == 0) return false;
  size_t len = strlen(path);
  while (len > 1 && (path[len - 1] == '/' || path[len - 1] == '\\')) len--;
  const char *sep = nullptr;
  for (size_t i = len; i > 0; i--) {
    if (path[i - 1] == '/' || path[i - 1] == '\\') {
      sep = path + (i - 1);
      break;
    }
  }
  if (!sep) {
    if (cap < 2) return false;
    out[0] = '.';
    out[1] = '\0';
    return true;
  }
  size_t dlen = (size_t)(sep - path);
  if (dlen == 0) dlen = 1;
  if (dlen >= cap) return false;
  memcpy(out, path, dlen);
  out[dlen] = '\0';
  for (char *p = out; *p; p++) {
    if (*p == '\\') *p = '/';
  }
  return true;
}

bool ul_file_exists(const char *path) {
  if (!path || !path[0]) return false;
  wchar_t *w = utf8_to_wide(path);
  if (!w) return false;
  DWORD attr = GetFileAttributesW(w);
  free(w);
  return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

bool ul_dir_exists(const char *path) {
  if (!path || !path[0]) return false;
  wchar_t *w = utf8_to_wide(path);
  if (!w) return false;
  DWORD attr = GetFileAttributesW(w);
  free(w);
  return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

bool ul_mkdir_p(const char *path) {
  if (!path || !path[0]) return false;
  char buf[4096];
  int n = snprintf(buf, sizeof(buf), "%s", path);
  if (n < 0 || (size_t)n >= sizeof(buf)) return false;
  ul_path_normalize(buf);

  for (char *p = buf; *p; p++) {
    if (*p == '/' && p != buf) {
      if ((p - buf) == 2 && buf[1] == ':') continue;
      *p = '\0';
      wchar_t *w = utf8_to_wide(buf);
      if (w) {
        CreateDirectoryW(w, nullptr);
        free(w);
      }
      *p = '/';
    }
  }
  wchar_t *w = utf8_to_wide(buf);
  if (!w) return false;
  CreateDirectoryW(w, nullptr);
  free(w);
  return ul_dir_exists(buf);
}

bool ul_remove_tree(const char *path) {
  if (!path || !path[0]) return false;
  if (!ul_dir_exists(path)) {
    wchar_t *w = utf8_to_wide(path);
    if (!w) return false;
    BOOL ok = DeleteFileW(w);
    DWORD err = GetLastError();
    free(w);
    return ok || err == ERROR_FILE_NOT_FOUND;
  }
  char pat[4096];
  if (!ul_path_join(pat, sizeof(pat), path, "*")) return false;
  wchar_t *wp = utf8_to_wide(pat);
  if (!wp) return false;
  WIN32_FIND_DATAW ffd;
  HANDLE h = FindFirstFileW(wp, &ffd);
  free(wp);
  bool ok = true;
  if (h != INVALID_HANDLE_VALUE) {
    do {
      if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) continue;
      char *name = wide_to_utf8(ffd.cFileName);
      if (!name) {
        ok = false;
        break;
      }
      char child[4096];
      if (!ul_path_join(child, sizeof(child), path, name) || !ul_remove_tree(child)) {
        free(name);
        ok = false;
        break;
      }
      free(name);
    } while (FindNextFileW(h, &ffd));
    FindClose(h);
  }
  if (!ok) return false;
  wchar_t *wd = utf8_to_wide(path);
  if (!wd) return false;
  BOOL rok = RemoveDirectoryW(wd);
  free(wd);
  return rok != 0;
}

bool ul_read_file(const char *path, uint8_t **out_data, size_t *out_len) {
  if (!path || !out_data || !out_len) return false;
  *out_data = nullptr;
  *out_len = 0;
  wchar_t *w = utf8_to_wide(path);
  if (!w) return false;
  FILE *f = _wfopen(w, L"rb");
  free(w);
  if (!f) return false;
  if (_fseeki64(f, 0, SEEK_END) != 0) {
    fclose(f);
    return false;
  }
  __int64 sz = _ftelli64(f);
  if (sz < 0) {
    fclose(f);
    return false;
  }
  rewind(f);
  size_t len = (size_t)sz;
  uint8_t *buf = malloc(len + 1);
  if (!buf) {
    fclose(f);
    return false;
  }
  size_t rd = len > 0 ? fread(buf, 1, len, f) : 0;
  fclose(f);
  if (rd != len) {
    free(buf);
    return false;
  }
  buf[len] = '\0';
  *out_data = buf;
  *out_len = len;
  return true;
}

bool ul_write_file(const char *path, const void *data, size_t len) {
  if (!path || (!data && len > 0)) return false;
  char dir[4096];
  if (ul_path_dirname(path, dir, sizeof(dir)) && strcmp(dir, ".") != 0) {
    ul_mkdir_p(dir);
  }
  wchar_t *w = utf8_to_wide(path);
  if (!w) return false;
  FILE *f = _wfopen(w, L"wb");
  free(w);
  if (!f) return false;
  size_t wr = len > 0 ? fwrite(data, 1, len, f) : 0;
  int rc = fclose(f);
  return wr == len && rc == 0;
}

bool ul_copy_file(const char *src, const char *dst) {
  uint8_t *data = nullptr;
  size_t len = 0;
  if (!ul_read_file(src, &data, &len)) return false;
  bool ok = ul_write_file(dst, data, len);
  free(data);
  return ok;
}

bool ul_copy_dir(const char *src_dir, const char *dst_dir) {
  if (!ul_dir_exists(src_dir) || !ul_mkdir_p(dst_dir)) return false;
  char pat[4096];
  if (!ul_path_join(pat, sizeof(pat), src_dir, "*")) return false;
  wchar_t *wp = utf8_to_wide(pat);
  if (!wp) return false;
  WIN32_FIND_DATAW ffd;
  HANDLE h = FindFirstFileW(wp, &ffd);
  free(wp);
  if (h == INVALID_HANDLE_VALUE) return true;
  bool ok = true;
  do {
    if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) continue;
    char *name = wide_to_utf8(ffd.cFileName);
    if (!name) {
      ok = false;
      break;
    }
    char s[4096], t[4096];
    if (!ul_path_join(s, sizeof(s), src_dir, name) ||
        !ul_path_join(t, sizeof(t), dst_dir, name)) {
      free(name);
      ok = false;
      break;
    }
    free(name);
    if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
      if (!ul_copy_dir(s, t)) {
        ok = false;
        break;
      }
    } else {
      if (!ul_copy_file(s, t)) {
        ok = false;
        break;
      }
    }
  } while (FindNextFileW(h, &ffd));
  FindClose(h);
  return ok;
}

bool ul_temp_dir(char *out, size_t cap) {
  wchar_t w[MAX_PATH + 1];
  DWORD r = GetTempPathW(MAX_PATH, w);
  if (r == 0 || r >= MAX_PATH) return false;
  char *u = wide_to_utf8(w);
  if (!u) return false;
  int n = snprintf(out, cap, "%s", u);
  free(u);
  if (n < 0 || (size_t)n >= cap) return false;
  ul_path_normalize(out);
  return true;
}

bool ul_make_temp_dir(const char *prefix, char *out, size_t cap) {
  char tmp[4096];
  if (!ul_temp_dir(tmp, sizeof(tmp))) return false;
  const char *pfx = (prefix && prefix[0]) ? prefix : "ulille";
  DWORD pid = GetCurrentProcessId();
  uint64_t ticks = GetTickCount64();
  for (uint32_t i = 0; i < 64; i++) {
    int n = snprintf(out, cap, "%s/%s-%lu-%llu", tmp, pfx,
                     (unsigned long)pid, (unsigned long long)(ticks + i));
    if (n < 0 || (size_t)n >= cap) return false;
    wchar_t *w = utf8_to_wide(out);
    if (!w) return false;
    BOOL ok = CreateDirectoryW(w, nullptr);
    free(w);
    if (ok) return true;
  }
  return false;
}

bool ul_app_data_dir(const char *app_name, char *out, size_t cap) {
  if (!app_name || !out || cap == 0) return false;
  wchar_t *wbase = nullptr;
  if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_RoamingAppData, 0, nullptr, &wbase))) {
    char *base = wide_to_utf8(wbase);
    CoTaskMemFree(wbase);
    if (base) {
      bool ok = ul_path_join(out, cap, base, app_name);
      free(base);
      return ok;
    }
  }
  return false;
}

bool ul_exe_dir(char *out, size_t cap) {
  wchar_t w[4096];
  DWORD r = GetModuleFileNameW(nullptr, w, 4096);
  if (r == 0 || r >= 4096) return false;
  char *u = wide_to_utf8(w);
  if (!u) return false;
  bool ok = ul_path_dirname(u, out, cap);
  free(u);
  return ok;
}

bool ul_getcwd(char *out, size_t cap) {
  wchar_t w[4096];
  DWORD r = GetCurrentDirectoryW(4096, w);
  if (r == 0 || r >= 4096) return false;
  char *u = wide_to_utf8(w);
  if (!u) return false;
  int n = snprintf(out, cap, "%s", u);
  free(u);
  if (n < 0 || (size_t)n >= cap) return false;
  ul_path_normalize(out);
  return true;
}

bool ul_find_in_path(const char *exe_name, char *out, size_t cap) {
  if (!exe_name || !exe_name[0] || !out || cap == 0) return false;
  wchar_t *wname = utf8_to_wide(exe_name);
  if (!wname) return false;
  wchar_t found[4096];
  DWORD r = SearchPathW(nullptr, wname, L".exe", 4096, found, nullptr);
  free(wname);
  if (r == 0 || r >= 4096) return false;
  char *u = wide_to_utf8(found);
  if (!u) return false;
  int n = snprintf(out, cap, "%s", u);
  free(u);
  if (n < 0 || (size_t)n >= cap) return false;
  ul_path_normalize(out);
  return true;
}

bool ul_open_folder(const char *path) {
  if (!path || !path[0]) return false;
  wchar_t *w = utf8_to_wide(path);
  if (!w) return false;
  HINSTANCE h = ShellExecuteW(nullptr, L"open", w, nullptr, nullptr, SW_SHOWNORMAL);
  free(w);
  return (intptr_t)h > 32;
}

static bool buf_ensure(char **buf, size_t *len, size_t *cap, size_t add) {
  if (*len + add + 1 <= *cap) return true;
  size_t ncap = (*cap == 0 ? 256 : *cap * 2);
  while (ncap < *len + add + 1) ncap *= 2;
  char *nb = realloc(*buf, ncap);
  if (!nb) return false;
  *buf = nb;
  *cap = ncap;
  return true;
}

static void buf_push_char(char **buf, size_t *len, size_t *cap, char c) {
  if (buf_ensure(buf, len, cap, 1)) (*buf)[(*len)++] = c;
}

static void append_quoted_arg(char **buf, size_t *len, size_t *cap, const char *arg) {
  bool need_quotes = (arg[0] == '\0');
  for (const char *p = arg; *p; p++) {
    if (*p == ' ' || *p == '\t' || *p == '"') {
      need_quotes = true;
      break;
    }
  }
  if (!need_quotes) {
    size_t alen = strlen(arg);
    if (buf_ensure(buf, len, cap, alen)) {
      memcpy(*buf + *len, arg, alen);
      *len += alen;
    }
    if (*buf) (*buf)[*len] = '\0';
    return;
  }
  buf_push_char(buf, len, cap, '"');
  size_t bs = 0;
  for (const char *p = arg; *p; p++) {
    if (*p == '\\') {
      bs++;
    } else if (*p == '"') {
      for (size_t i = 0; i < bs * 2 + 1; i++) buf_push_char(buf, len, cap, '\\');
      buf_push_char(buf, len, cap, '"');
      bs = 0;
    } else {
      for (size_t i = 0; i < bs; i++) buf_push_char(buf, len, cap, '\\');
      bs = 0;
      buf_push_char(buf, len, cap, *p);
    }
  }
  for (size_t i = 0; i < bs * 2; i++) buf_push_char(buf, len, cap, '\\');
  buf_push_char(buf, len, cap, '"');
  if (*buf) (*buf)[*len] = '\0';
}

bool ul_spawn(const UlSpawnOpts *opts, UlSpawnResult *res) {
  if (!opts || !opts->exe || !opts->argv || !res) return false;
  memset(res, 0, sizeof(*res));
  res->exit_code = -1;

  char *cmd = nullptr;
  size_t cmd_len = 0, cmd_cap = 0;
  for (size_t i = 0; opts->argv[i]; i++) {
    if (i > 0) {
      if (cmd_len + 2 > cmd_cap) {
        size_t ncap = cmd_cap ? cmd_cap * 2 : 256;
        char *nb = realloc(cmd, ncap);
        if (!nb) { free(cmd); res->spawn_failed = true; return false; }
        cmd = nb; cmd_cap = ncap;
      }
      cmd[cmd_len++] = ' ';
      cmd[cmd_len] = '\0';
    }
    append_quoted_arg(&cmd, &cmd_len, &cmd_cap, opts->argv[i]);
  }

  wchar_t *wexe = utf8_to_wide(opts->exe);
  wchar_t *wcmd = utf8_to_wide(cmd ? cmd : "");
  wchar_t *wcwd = (opts->cwd && opts->cwd[0]) ? utf8_to_wide(opts->cwd) : nullptr;
  free(cmd);
  if (!wcmd) {
    free(wexe); free(wcwd);
    res->spawn_failed = true;
    return false;
  }

  SECURITY_ATTRIBUTES sa = {.nLength = sizeof(sa), .bInheritHandle = TRUE};
  HANDLE rd_pipe = nullptr, wr_pipe = nullptr;
  if (!CreatePipe(&rd_pipe, &wr_pipe, &sa, 0)) {
    free(wexe); free(wcmd); free(wcwd);
    res->spawn_failed = true;
    return false;
  }
  SetHandleInformation(rd_pipe, HANDLE_FLAG_INHERIT, 0);

  STARTUPINFOW si = {0};
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;
  si.hStdInput = INVALID_HANDLE_VALUE;
  si.hStdOutput = wr_pipe;
  si.hStdError = wr_pipe;

  PROCESS_INFORMATION pi = {0};
  BOOL ok = CreateProcessW(
      (strchr(opts->exe, '/') || strchr(opts->exe, '\\')) ? wexe : nullptr,
      wcmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
      nullptr, wcwd, &si, &pi);
  CloseHandle(wr_pipe);
  free(wexe);
  free(wcmd);
  free(wcwd);

  if (!ok) {
    CloseHandle(rd_pipe);
    res->spawn_failed = true;
    return false;
  }

  size_t out_cap = 4096, out_len = 0;
  char *out_buf = malloc(out_cap);
  if (out_buf) out_buf[0] = '\0';

  uint64_t start_ms = ul_now_ms();
  for (;;) {
    if (opts->cancel_flag && *opts->cancel_flag) {
      res->cancelled = true;
      TerminateProcess(pi.hProcess, 130);
      break;
    }
    if (opts->timeout_ms > 0 && (ul_now_ms() - start_ms) >= opts->timeout_ms) {
      res->timed_out = true;
      TerminateProcess(pi.hProcess, 124);
      break;
    }
    DWORD avail = 0;
    while (PeekNamedPipe(rd_pipe, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
      char tmp[2048];
      DWORD got = 0;
      if (!ReadFile(rd_pipe, tmp, sizeof(tmp), &got, nullptr) || got == 0) break;
      if (out_buf) {
        if (out_len + got + 1 > out_cap) {
          size_t ncap = out_cap * 2;
          while (ncap < out_len + got + 1) ncap *= 2;
          char *nb = realloc(out_buf, ncap);
          if (nb) { out_buf = nb; out_cap = ncap; }
        }
        if (out_len + got + 1 <= out_cap) {
          memcpy(out_buf + out_len, tmp, got);
          out_len += got;
          out_buf[out_len] = '\0';
        }
      }
    }
    DWORD w = WaitForSingleObject(pi.hProcess, 25);
    if (w == WAIT_OBJECT_0) break;
  }

  WaitForSingleObject(pi.hProcess, 2000);
  DWORD avail = 0;
  while (PeekNamedPipe(rd_pipe, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
    char tmp[2048];
    DWORD got = 0;
    if (!ReadFile(rd_pipe, tmp, sizeof(tmp), &got, nullptr) || got == 0) break;
    if (out_buf && out_len + got + 1 <= out_cap) {
      memcpy(out_buf + out_len, tmp, got);
      out_len += got;
      out_buf[out_len] = '\0';
    }
  }
  CloseHandle(rd_pipe);

  DWORD code = 1;
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);

  if (res->timed_out) res->exit_code = 124;
  else if (res->cancelled) res->exit_code = 130;
  else res->exit_code = (int)code;

  res->output = out_buf;
  res->output_len = out_len;
  return !res->spawn_failed && !res->timed_out && !res->cancelled && res->exit_code == 0;
}

void ul_spawn_result_free(UlSpawnResult *res) {
  if (!res) return;
  free(res->output);
  res->output = nullptr;
  res->output_len = 0;
}

uint64_t ul_now_ms(void) {
  return GetTickCount64();
}

void ul_sleep_ms(uint32_t ms) {
  Sleep(ms);
}

struct UlThread {
  HANDLE h;
  void (*fn)(void *);
  void *arg;
};

static DWORD WINAPI win_thread_trampoline(LPVOID p) {
  UlThread *t = p;
  t->fn(t->arg);
  return 0;
}

UlThread *ul_thread_start(void (*fn)(void *arg), void *arg) {
  if (!fn) return nullptr;
  UlThread *t = calloc(1, sizeof(*t));
  if (!t) return nullptr;
  t->fn = fn;
  t->arg = arg;
  t->h = CreateThread(nullptr, 0, win_thread_trampoline, t, 0, nullptr);
  if (!t->h) {
    free(t);
    return nullptr;
  }
  return t;
}

void ul_thread_join(UlThread *t) {
  if (!t) return;
  WaitForSingleObject(t->h, INFINITE);
  CloseHandle(t->h);
  free(t);
}

struct UlMutex {
  CRITICAL_SECTION cs;
};

UlMutex *ul_mutex_new(void) {
  UlMutex *m = calloc(1, sizeof(*m));
  if (m) InitializeCriticalSection(&m->cs);
  return m;
}

void ul_mutex_free(UlMutex *m) {
  if (!m) return;
  DeleteCriticalSection(&m->cs);
  free(m);
}

void ul_mutex_lock(UlMutex *m) {
  if (m) EnterCriticalSection(&m->cs);
}

void ul_mutex_unlock(UlMutex *m) {
  if (m) LeaveCriticalSection(&m->cs);
}

struct UlCond {
  CONDITION_VARIABLE cv;
};

UlCond *ul_cond_new(void) {
  UlCond *c = calloc(1, sizeof(*c));
  if (c) InitializeConditionVariable(&c->cv);
  return c;
}

void ul_cond_free(UlCond *c) {
  free(c);
}

void ul_cond_wait(UlCond *c, UlMutex *m) {
  if (c && m) SleepConditionVariableCS(&c->cv, &m->cs, INFINITE);
}

bool ul_cond_timedwait(UlCond *c, UlMutex *m, uint32_t timeout_ms) {
  if (!c || !m) return false;
  return SleepConditionVariableCS(&c->cv, &m->cs, timeout_ms) != 0;
}

void ul_cond_signal(UlCond *c) {
  if (c) WakeConditionVariable(&c->cv);
}

void ul_cond_broadcast(UlCond *c) {
  if (c) WakeAllConditionVariable(&c->cv);
}

void *ul_dlopen(const char *path) {
  if (!path || !path[0]) return nullptr;
  wchar_t *w = utf8_to_wide(path);
  if (!w) return nullptr;
  HMODULE h = LoadLibraryW(w);
  free(w);
  return h;
}

void *ul_dlsym(void *handle, const char *symbol) {
  if (!handle || !symbol) return nullptr;
  return (void *)GetProcAddress((HMODULE)handle, symbol);
}

void ul_dlclose(void *handle) {
  if (handle) FreeLibrary((HMODULE)handle);
}

#endif
