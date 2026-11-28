#if !defined(_WIN32)

#include "platform/platform.h"

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

extern char **environ;

void ul_path_normalize(char *path) {
  if (!path) return;
  size_t len = strlen(path);
  while (len > 1 && path[len - 1] == '/') {
    path[--len] = '\0';
  }
}

bool ul_path_join(char *out, size_t cap, const char *a, const char *b) {
  if (!out || cap == 0 || !a || !b) return false;
  if (a[0] == '\0') {
    int n = snprintf(out, cap, "%s", b);
    return n >= 0 && (size_t)n < cap;
  }
  size_t alen = strlen(a);
  bool has_sep = (a[alen - 1] == '/');
  while (*b == '/') b++;
  int n = snprintf(out, cap, has_sep ? "%s%s" : "%s/%s", a, b);
  return n >= 0 && (size_t)n < cap;
}

bool ul_path_dirname(const char *path, char *out, size_t cap) {
  if (!path || !out || cap == 0) return false;
  size_t len = strlen(path);
  while (len > 1 && path[len - 1] == '/') len--;
  const char *slash = nullptr;
  for (size_t i = len; i > 0; i--) {
    if (path[i - 1] == '/') {
      slash = path + (i - 1);
      break;
    }
  }
  if (!slash) {
    if (cap < 2) return false;
    out[0] = '.';
    out[1] = '\0';
    return true;
  }
  size_t dlen = (size_t)(slash - path);
  if (dlen == 0) dlen = 1;
  if (dlen >= cap) return false;
  memcpy(out, path, dlen);
  out[dlen] = '\0';
  return true;
}

bool ul_file_exists(const char *path) {
  if (!path || !path[0]) return false;
  struct stat st;
  return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

bool ul_dir_exists(const char *path) {
  if (!path || !path[0]) return false;
  struct stat st;
  return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

bool ul_mkdir_p(const char *path) {
  if (!path || !path[0]) return false;
  char buf[PATH_MAX];
  size_t len = strlen(path);
  if (len >= sizeof(buf)) return false;
  memcpy(buf, path, len + 1);
  ul_path_normalize(buf);

  for (char *p = buf + 1; *p; p++) {
    if (*p == '/') {
      *p = '\0';
      if (mkdir(buf, 0o755) != 0 && errno != EEXIST) return false;
      *p = '/';
    }
  }
  if (mkdir(buf, 0o755) != 0 && errno != EEXIST) return false;
  return ul_dir_exists(buf);
}

bool ul_remove_tree(const char *path) {
  if (!path || !path[0]) return false;
  struct stat st;
  if (lstat(path, &st) != 0) return errno == ENOENT;
  if (!S_ISDIR(st.st_mode)) {
    return unlink(path) == 0;
  }
  DIR *d = opendir(path);
  if (!d) return false;
  bool ok = true;
  struct dirent *ent;
  while ((ent = readdir(d)) != nullptr) {
    if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
    char child[PATH_MAX];
    if (!ul_path_join(child, sizeof(child), path, ent->d_name)) {
      ok = false;
      break;
    }
    if (!ul_remove_tree(child)) {
      ok = false;
      break;
    }
  }
  closedir(d);
  if (ok && rmdir(path) != 0) ok = false;
  return ok;
}

bool ul_read_file(const char *path, uint8_t **out_data, size_t *out_len) {
  if (!path || !out_data || !out_len) return false;
  *out_data = nullptr;
  *out_len = 0;
  FILE *f = fopen(path, "rb");
  if (!f) return false;
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return false;
  }
  long sz = ftell(f);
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
  char dir[PATH_MAX];
  if (ul_path_dirname(path, dir, sizeof(dir)) && strcmp(dir, ".") != 0) {
    ul_mkdir_p(dir);
  }
  FILE *f = fopen(path, "wb");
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
  if (!ul_dir_exists(src_dir)) return false;
  if (!ul_mkdir_p(dst_dir)) return false;
  DIR *d = opendir(src_dir);
  if (!d) return false;
  bool ok = true;
  struct dirent *ent;
  while ((ent = readdir(d)) != nullptr) {
    if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
    char s[PATH_MAX], t[PATH_MAX];
    if (!ul_path_join(s, sizeof(s), src_dir, ent->d_name) ||
        !ul_path_join(t, sizeof(t), dst_dir, ent->d_name)) {
      ok = false;
      break;
    }
    struct stat st;
    if (stat(s, &st) != 0) {
      ok = false;
      break;
    }
    if (S_ISDIR(st.st_mode)) {
      if (!ul_copy_dir(s, t)) {
        ok = false;
        break;
      }
    } else if (S_ISREG(st.st_mode)) {
      if (!ul_copy_file(s, t)) {
        ok = false;
        break;
      }
    }
  }
  closedir(d);
  return ok;
}

bool ul_temp_dir(char *out, size_t cap) {
  const char *tmp = getenv("TMPDIR");
  if (!tmp || !tmp[0]) tmp = "/tmp";
  int n = snprintf(out, cap, "%s", tmp);
  if (n < 0 || (size_t)n >= cap) return false;
  ul_path_normalize(out);
  return true;
}

bool ul_make_temp_dir(const char *prefix, char *out, size_t cap) {
  char tmp[PATH_MAX];
  if (!ul_temp_dir(tmp, sizeof(tmp))) return false;
  const char *pfx = (prefix && prefix[0]) ? prefix : "ulille";
  int n = snprintf(out, cap, "%s/%s-XXXXXX", tmp, pfx);
  if (n < 0 || (size_t)n >= cap) return false;
  return mkdtemp(out) != nullptr;
}

bool ul_app_data_dir(const char *app_name, char *out, size_t cap) {
  if (!app_name || !out || cap == 0) return false;
#if defined(__APPLE__)
  const char *home = getenv("HOME");
  if (!home || !home[0]) return false;
  int n = snprintf(out, cap, "%s/Library/Application Support/%s", home, app_name);
  return n >= 0 && (size_t)n < cap;
#else
  const char *xdg = getenv("XDG_DATA_HOME");
  if (xdg && xdg[0]) {
    int n = snprintf(out, cap, "%s/%s", xdg, app_name);
    return n >= 0 && (size_t)n < cap;
  }
  const char *home = getenv("HOME");
  if (!home || !home[0]) return false;
  int n = snprintf(out, cap, "%s/.local/share/%s", home, app_name);
  return n >= 0 && (size_t)n < cap;
#endif
}

bool ul_exe_dir(char *out, size_t cap) {
  if (!out || cap == 0) return false;
  char raw[PATH_MAX];
#if defined(__APPLE__)
  uint32_t sz = (uint32_t)sizeof(raw);
  if (_NSGetExecutablePath(raw, &sz) != 0) return false;
#else
  ssize_t r = readlink("/proc/self/exe", raw, sizeof(raw) - 1);
  if (r <= 0) return false;
  raw[r] = '\0';
#endif
  char resolved[PATH_MAX];
  const char *use = realpath(raw, resolved) ? resolved : raw;
  return ul_path_dirname(use, out, cap);
}

bool ul_getcwd(char *out, size_t cap) {
  if (!out || cap == 0) return false;
  return getcwd(out, cap) != nullptr;
}

bool ul_find_in_path(const char *exe_name, char *out, size_t cap) {
  if (!exe_name || !exe_name[0] || !out || cap == 0) return false;
  if (strchr(exe_name, '/')) {
    if (access(exe_name, X_OK) == 0) {
      int n = snprintf(out, cap, "%s", exe_name);
      return n >= 0 && (size_t)n < cap;
    }
    return false;
  }
  const char *path_env = getenv("PATH");
  if (!path_env) return false;
  char *copy = strdup(path_env);
  if (!copy) return false;
  bool found = false;
  char *save = nullptr;
  for (char *tok = strtok_r(copy, ":", &save); tok;
       tok = strtok_r(nullptr, ":", &save)) {
    char cand[PATH_MAX];
    if (ul_path_join(cand, sizeof(cand), tok, exe_name) &&
        access(cand, X_OK) == 0) {
      int n = snprintf(out, cap, "%s", cand);
      found = (n >= 0 && (size_t)n < cap);
      break;
    }
  }
  free(copy);
  return found;
}

bool ul_open_folder(const char *path) {
  if (!path || !path[0]) return false;
#if defined(__APPLE__)
  const char *exe = "/usr/bin/open";
#else
  char xdg_open[PATH_MAX];
  if (!ul_find_in_path("xdg-open", xdg_open, sizeof(xdg_open))) return false;
  const char *exe = xdg_open;
#endif
  const char *argv[] = {exe, path, nullptr};
  pid_t pid = 0;
  int rc = posix_spawn(&pid, exe, nullptr, nullptr, (char *const *)argv, environ);
  return rc == 0;
}

static char **build_envp(const char *const *env_kv) {
  size_t base_count = 0;
  if (environ) {
    while (environ[base_count]) base_count++;
  }
  size_t extra_count = 0;
  if (env_kv) {
    while (env_kv[extra_count]) extra_count++;
  }
  char **envp = calloc(base_count + extra_count + 1, sizeof(char *));
  if (!envp) return nullptr;

  size_t out_idx = 0;
  for (size_t i = 0; i < base_count; i++) {
    const char *eq = strchr(environ[i], '=');
    size_t klen = eq ? (size_t)(eq - environ[i]) : strlen(environ[i]);
    bool overridden = false;
    for (size_t j = 0; j < extra_count; j++) {
      const char *eeq = strchr(env_kv[j], '=');
      size_t eklen = eeq ? (size_t)(eeq - env_kv[j]) : strlen(env_kv[j]);
      if (eklen == klen && strncmp(environ[i], env_kv[j], klen) == 0) {
        overridden = true;
        break;
      }
    }
    if (!overridden) envp[out_idx++] = environ[i];
  }
  for (size_t j = 0; j < extra_count; j++) {
    envp[out_idx++] = (char *)env_kv[j];
  }
  envp[out_idx] = nullptr;
  return envp;
}

bool ul_spawn(const UlSpawnOpts *opts, UlSpawnResult *res) {
  if (!opts || !opts->exe || !opts->argv || !res) return false;
  memset(res, 0, sizeof(*res));
  res->exit_code = -1;

  int pipefd[2] = {-1, -1};
  if (pipe(pipefd) != 0) {
    res->spawn_failed = true;
    return false;
  }
  fcntl(pipefd[0], F_SETFL, O_NONBLOCK);
  fcntl(pipefd[0], F_SETFD, FD_CLOEXEC);
  fcntl(pipefd[1], F_SETFD, FD_CLOEXEC);

  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_addclose(&actions, pipefd[0]);
  posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
  posix_spawn_file_actions_adddup2(&actions, pipefd[1], STDOUT_FILENO);
  posix_spawn_file_actions_adddup2(&actions, pipefd[1], STDERR_FILENO);
  posix_spawn_file_actions_addclose(&actions, pipefd[1]);
  if (opts->cwd && opts->cwd[0]) {
#if defined(__APPLE__)
  #if defined(ULILLE_HAS_SPAWN_ADDCHDIR)
    if (__builtin_available(macOS 26.0, *)) {
      posix_spawn_file_actions_addchdir(&actions, opts->cwd);
    } else
  #endif
    {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
      posix_spawn_file_actions_addchdir_np(&actions, opts->cwd);
#pragma clang diagnostic pop
    }
#elif defined(ULILLE_HAS_SPAWN_ADDCHDIR)
    posix_spawn_file_actions_addchdir(&actions, opts->cwd);
#else
    posix_spawn_file_actions_addchdir_np(&actions, opts->cwd);
#endif
  }

  char **envp = opts->env_kv ? build_envp(opts->env_kv) : nullptr;
  pid_t pid = 0;
  int rc = posix_spawnp(&pid, opts->exe, &actions, nullptr,
                        (char *const *)opts->argv,
                        envp ? envp : environ);
  posix_spawn_file_actions_destroy(&actions);
  free(envp);
  close(pipefd[1]);

  if (rc != 0) {
    close(pipefd[0]);
    res->spawn_failed = true;
    return false;
  }

  size_t cap = 4096;
  char *buf = malloc(cap);
  size_t len = 0;
  if (buf) buf[0] = '\0';

  uint64_t start_ms = ul_now_ms();
  bool reaped = false;
  int status = 0;
  bool pipe_open = true;

  while (pipe_open || !reaped) {
    if (opts->cancel_flag && *opts->cancel_flag) {
      res->cancelled = true;
      kill(pid, SIGTERM);
      break;
    }
    if (opts->timeout_ms > 0 && (ul_now_ms() - start_ms) >= opts->timeout_ms) {
      res->timed_out = true;
      kill(pid, SIGTERM);
      break;
    }

    if (pipe_open) {
      struct pollfd pfd = {.fd = pipefd[0], .events = POLLIN};
      int pr = poll(&pfd, 1, 40);
      if (pr > 0) {
        char tmp[2048];
        for (;;) {
          ssize_t r = read(pipefd[0], tmp, sizeof(tmp));
          if (r > 0) {
            if (buf) {
              if (len + (size_t)r + 1 > cap) {
                size_t ncap = cap * 2;
                while (ncap < len + (size_t)r + 1) ncap *= 2;
                char *nb = realloc(buf, ncap);
                if (nb) {
                  buf = nb;
                  cap = ncap;
                }
              }
              if (len + (size_t)r + 1 <= cap) {
                memcpy(buf + len, tmp, (size_t)r);
                len += (size_t)r;
                buf[len] = '\0';
              }
            }
          } else if (r == 0) {
            pipe_open = false;
            break;
          } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            pipe_open = false;
            break;
          }
        }
      }
    } else {
      ul_sleep_ms(20);
    }

    if (!reaped) {
      pid_t w = waitpid(pid, &status, WNOHANG);
      if (w == pid) reaped = true;
    }
  }

  if (!reaped) {
    for (int i = 0; i < 10; i++) {
      if (waitpid(pid, &status, WNOHANG) == pid) {
        reaped = true;
        break;
      }
      ul_sleep_ms(10);
    }
    if (!reaped) {
      kill(pid, SIGKILL);
      waitpid(pid, &status, 0);
      reaped = true;
    }
  }

  /* Drain restant apres fin du processus */
  if (pipe_open) {
    char tmp[1024];
    ssize_t r;
    while ((r = read(pipefd[0], tmp, sizeof(tmp))) > 0) {
      if (buf && len + (size_t)r + 1 > cap) {
        size_t ncap = cap * 2;
        while (ncap < len + (size_t)r + 1) ncap *= 2;
        char *nb = realloc(buf, ncap);
        if (nb) {
          buf = nb;
          cap = ncap;
        }
      }
      if (buf && len + (size_t)r + 1 <= cap) {
        memcpy(buf + len, tmp, (size_t)r);
        len += (size_t)r;
        buf[len] = '\0';
      }
    }
  }
  close(pipefd[0]);

  if (res->timed_out) {
    res->exit_code = 124;
  } else if (res->cancelled) {
    res->exit_code = 130;
  } else if (WIFEXITED(status)) {
    res->exit_code = WEXITSTATUS(status);
  } else if (WIFSIGNALED(status)) {
    res->exit_code = 128 + WTERMSIG(status);
  }

  res->output = buf;
  res->output_len = len;
  return !res->spawn_failed && !res->timed_out && !res->cancelled && res->exit_code == 0;
}

void ul_spawn_result_free(UlSpawnResult *res) {
  if (!res) return;
  free(res->output);
  res->output = nullptr;
  res->output_len = 0;
}

uint64_t ul_now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)(ts.tv_nsec / 1000000ull);
}

void ul_sleep_ms(uint32_t ms) {
  struct timespec req = {
    .tv_sec = (time_t)(ms / 1000u),
    .tv_nsec = (long)(ms % 1000u) * 1000000L
  };
  while (nanosleep(&req, &req) == -1 && errno == EINTR) {}
}

struct UlThread {
  pthread_t id;
  void (*fn)(void *);
  void *arg;
};

static void *thread_trampoline(void *p) {
  UlThread *t = p;
  t->fn(t->arg);
  return nullptr;
}

UlThread *ul_thread_start(void (*fn)(void *arg), void *arg) {
  if (!fn) return nullptr;
  UlThread *t = calloc(1, sizeof(*t));
  if (!t) return nullptr;
  t->fn = fn;
  t->arg = arg;
  if (pthread_create(&t->id, nullptr, thread_trampoline, t) != 0) {
    free(t);
    return nullptr;
  }
  return t;
}

void ul_thread_join(UlThread *t) {
  if (!t) return;
  pthread_join(t->id, nullptr);
  free(t);
}

struct UlMutex {
  pthread_mutex_t m;
};

UlMutex *ul_mutex_new(void) {
  UlMutex *m = calloc(1, sizeof(*m));
  if (m) pthread_mutex_init(&m->m, nullptr);
  return m;
}

void ul_mutex_free(UlMutex *m) {
  if (!m) return;
  pthread_mutex_destroy(&m->m);
  free(m);
}

void ul_mutex_lock(UlMutex *m) {
  if (m) pthread_mutex_lock(&m->m);
}

void ul_mutex_unlock(UlMutex *m) {
  if (m) pthread_mutex_unlock(&m->m);
}

struct UlCond {
  pthread_cond_t c;
};

UlCond *ul_cond_new(void) {
  UlCond *c = calloc(1, sizeof(*c));
  if (c) pthread_cond_init(&c->c, nullptr);
  return c;
}

void ul_cond_free(UlCond *c) {
  if (!c) return;
  pthread_cond_destroy(&c->c);
  free(c);
}

void ul_cond_wait(UlCond *c, UlMutex *m) {
  if (c && m) pthread_cond_wait(&c->c, &m->m);
}

bool ul_cond_timedwait(UlCond *c, UlMutex *m, uint32_t timeout_ms) {
  if (!c || !m) return false;
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  uint64_t ns = (uint64_t)ts.tv_nsec + (uint64_t)timeout_ms * 1000000ull;
  ts.tv_sec += (time_t)(ns / 1000000000ull);
  ts.tv_nsec = (long)(ns % 1000000000ull);
  int rc = pthread_cond_timedwait(&c->c, &m->m, &ts);
  return rc == 0;
}

void ul_cond_signal(UlCond *c) {
  if (c) pthread_cond_signal(&c->c);
}

void ul_cond_broadcast(UlCond *c) {
  if (c) pthread_cond_broadcast(&c->c);
}

void *ul_dlopen(const char *path) {
  if (!path || !path[0]) return nullptr;
  return dlopen(path, RTLD_LAZY | RTLD_LOCAL);
}

void *ul_dlsym(void *handle, const char *symbol) {
  if (!handle || !symbol) return nullptr;
  return dlsym(handle, symbol);
}

void ul_dlclose(void *handle) {
  if (handle) dlclose(handle);
}

#endif
