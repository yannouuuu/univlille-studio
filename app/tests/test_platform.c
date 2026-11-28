#include "platform/platform.h"
#include "test_assert.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  UlMutex *m;
  UlCond *c;
  int value;
} ThreadTestCtx;

static void worker_fn(void *arg) {
  ThreadTestCtx *ctx = arg;
  ul_mutex_lock(ctx->m);
  ctx->value = 42;
  ul_cond_signal(ctx->c);
  ul_mutex_unlock(ctx->m);
}

int main(void) {
  char tmp[4096];
  UL_CHECK(ul_make_temp_dir("ulille-plat-été", tmp, sizeof(tmp)));
  UL_CHECK(ul_dir_exists(tmp));

  char sub[4096], f1[4096], f2[4096];
  UL_CHECK(ul_path_join(sub, sizeof(sub), tmp, "dossier espaces/éàü"));
  UL_CHECK(ul_mkdir_p(sub));
  UL_CHECK(ul_path_join(f1, sizeof(f1), sub, "fichier été.txt"));
  const char *payload = "Université de Lille ✓ 你好";
  UL_CHECK(ul_write_file(f1, payload, strlen(payload)));
  UL_CHECK(ul_file_exists(f1));

  UL_CHECK(ul_path_join(f2, sizeof(f2), sub, "copie été.txt"));
  UL_CHECK(ul_copy_file(f1, f2));
  uint8_t *rd = nullptr;
  size_t rd_len = 0;
  UL_CHECK(ul_read_file(f2, &rd, &rd_len));
  UL_CHECK(rd_len == strlen(payload));
  UL_CHECK(memcmp(rd, payload, rd_len) == 0);
  free(rd);

  /* Threads + cond */
  ThreadTestCtx ctx = {
    .m = ul_mutex_new(),
    .c = ul_cond_new(),
    .value = 0,
  };
  UlThread *th = ul_thread_start(worker_fn, &ctx);
  UL_CHECK(th != nullptr);
  ul_mutex_lock(ctx.m);
  while (ctx.value == 0) ul_cond_wait(ctx.c, ctx.m);
  UL_CHECK(ctx.value == 42);
  ul_mutex_unlock(ctx.m);
  ul_thread_join(th);
  ul_cond_free(ctx.c);
  ul_mutex_free(ctx.m);

  /* Spawn basique sans shell */
#if defined(_WIN32)
  const char *argv[] = {"cmd.exe", "/c", "echo", "hello-ulille", nullptr};
  UlSpawnOpts opts = {.exe = "cmd.exe", .argv = argv, .timeout_ms = 5000};
#else
  const char *argv[] = {"/bin/echo", "hello-ulille", nullptr};
  UlSpawnOpts opts = {.exe = "/bin/echo", .argv = argv, .timeout_ms = 5000};
#endif
  UlSpawnResult sp = {0};
  UL_CHECK(ul_spawn(&opts, &sp));
  UL_CHECK(sp.exit_code == 0);
  UL_CHECK(sp.output != nullptr && strstr(sp.output, "hello-ulille") != nullptr);
  ul_spawn_result_free(&sp);

  UL_CHECK(ul_remove_tree(tmp));
  UL_CHECK(!ul_dir_exists(tmp));
  printf("PASS test_platform\n");
  return 0;
}
