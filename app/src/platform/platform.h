#ifndef ULILLE_PLATFORM_H
#define ULILLE_PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* Abstraction plateforme (POSIX / Windows UTF-8)                             */
/* Aucun appel a system(), uniquement posix_spawn / CreateProcessW.           */
/* ========================================================================== */

bool ul_path_join(char *out, size_t cap, const char *a, const char *b);
bool ul_path_dirname(const char *path, char *out, size_t cap);
void ul_path_normalize(char *path);

bool ul_file_exists(const char *path);
bool ul_dir_exists(const char *path);
bool ul_mkdir_p(const char *path);
bool ul_remove_tree(const char *path);

bool ul_read_file(const char *path, uint8_t **out_data, size_t *out_len);
bool ul_write_file(const char *path, const void *data, size_t len);
bool ul_copy_file(const char *src, const char *dst);
bool ul_copy_dir(const char *src_dir, const char *dst_dir);

bool ul_temp_dir(char *out, size_t cap);
bool ul_make_temp_dir(const char *prefix, char *out, size_t cap);
bool ul_app_data_dir(const char *app_name, char *out, size_t cap);
bool ul_exe_dir(char *out, size_t cap);
bool ul_getcwd(char *out, size_t cap);
bool ul_find_in_path(const char *exe_name, char *out, size_t cap);

bool ul_open_folder(const char *path);

/* Sous-processus securises */
typedef struct {
  const char *exe;
  const char *const *argv;   /* argv[0] inclus, termine par NULL */
  const char *cwd;           /* optionnel */
  const char *const *env_kv; /* paires "KEY=VAL" optionnelles, termine par NULL */
  uint32_t timeout_ms;       /* 0 = sans timeout */
  volatile const bool *cancel_flag; /* optionnel */
} UlSpawnOpts;

typedef struct {
  int exit_code;
  bool timed_out;
  bool cancelled;
  bool spawn_failed;
  char *output; /* stdout + stderr combines, alloue via malloc (NULL si vide) */
  size_t output_len;
} UlSpawnResult;

bool ul_spawn(const UlSpawnOpts *opts, UlSpawnResult *res);
void ul_spawn_result_free(UlSpawnResult *res);

/* Temps */
uint64_t ul_now_ms(void);
void ul_sleep_ms(uint32_t ms);

/* Threads et synchronisation */
typedef struct UlThread UlThread;
typedef struct UlMutex UlMutex;
typedef struct UlCond UlCond;

UlThread *ul_thread_start(void (*fn)(void *arg), void *arg);
void ul_thread_join(UlThread *t);

UlMutex *ul_mutex_new(void);
void ul_mutex_free(UlMutex *m);
void ul_mutex_lock(UlMutex *m);
void ul_mutex_unlock(UlMutex *m);

UlCond *ul_cond_new(void);
void ul_cond_free(UlCond *c);
void ul_cond_wait(UlCond *c, UlMutex *m);
bool ul_cond_timedwait(UlCond *c, UlMutex *m, uint32_t timeout_ms);
void ul_cond_signal(UlCond *c);
void ul_cond_broadcast(UlCond *c);

/* Chargement dynamique de bibliotheques (.dylib / .so / .dll) */
void *ul_dlopen(const char *path);
void *ul_dlsym(void *handle, const char *symbol);
void ul_dlclose(void *handle);

#endif
