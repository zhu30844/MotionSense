#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <syslog.h>
#include <unistd.h>


// App headers
#include "motionsense/app_ctx.h"
#include "motionsense/board.h"
#include "motionsense/config.h"
#include "motionsense/media.h"
#include "motionsense/storage.h"
#include "motionsense/utils.h"
#include "motionsense/watchdog.h"

#include "log.h"
#include "ms_version.h"

static app_ctx_t g_ctx;

static void on_signal(int signo)
{
    (void)signo;
    atomic_store(&g_ctx.is_running, false);
}

/* ------------------------------------------------------------------ */
int app_ctx_init(app_ctx_t *ctx)
{
    memset(ctx, 0, sizeof(*ctx));
    atomic_init(&ctx->is_running,   true);
    atomic_init(&ctx->motion_state, MOTION_UNDETECTED);
    atomic_init(&ctx->current_fps,  CFG_FPS_LOW);

    ctx->vq = fq_create(CFG_FQ_CAPACITY);
    if (!ctx->vq) return -1;
    return 0;
}

void app_ctx_deinit(app_ctx_t *ctx)
{
    if (ctx->vq) { fq_destroy(ctx->vq); ctx->vq = NULL; }
}

/* Wait for storage, then set up what lives on it besides recordings. */
static int storage_wait(void)
{
    if (!ms_storage_present())
        MS_LOG_WARN("waiting for storage at %s\n", g_board.storage_root);
    while (!ms_storage_present())
    {
        if (!atomic_load(&g_ctx.is_running)) return -1;
        sleep(1);
    }

    if (ensure_dir(g_board.data_dir) != 0)
    {
        MS_LOG_ERROR("mkdir %s failed\n", g_board.data_dir);
        return -1;
    }

    /* The vendor libraries print to stderr. */
    char log[MS_PATH_MAX * 2];
    snprintf(log, sizeof(log), "%s/motionsense.log", g_board.data_dir);
    if (!freopen(log, "a", stderr))
        MS_LOG_WARN("cannot open %s\n", log);
    return 0;
}

/* False when another copy holds the lock. The lock goes with the process. */
static bool single_instance(void)
{
    int fd = open(CFG_LOCK_PATH, O_RDONLY | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0)
    {
        MS_LOG_WARN("cannot open %s: %s\n", CFG_LOCK_PATH, strerror(errno));
        return true;
    }
    return flock(fd, LOCK_EX | LOCK_NB) == 0;
}

/* ------------------------------------------------------------------ */
int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0)
    {
        puts(MS_VERSION);
        return 0;
    }
    if (argc > 1)
    {
        fprintf(stderr, "usage: %s [--version]\n", argv[0]);
        return 2;
    }

    openlog(LOG_TAG, LOG_PID | LOG_CONS, LOG_DAEMON);
    setlogmask(LOG_UPTO(LOG_DEBUG));   /* let DEBUG/INFO through to syslog */

    if (!single_instance())
    {
        fprintf(stderr, "%s is already running\n", argv[0]);
        MS_LOG_ERROR("another copy is running, not starting\n");
        return 1;
    }

    struct sigaction sa = {0};
    sa.sa_handler = on_signal;
    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    if (app_ctx_init(&g_ctx) != 0) {
        MS_LOG_ERROR("app_ctx_init failed\n");
        return 1;
    }

    ms_board_load();
    if (storage_wait() != 0) goto err_ctx;
    ms_config_load(g_board.config_path);

    if (storage_init(&g_ctx) != 0) { MS_LOG_ERROR("storage_init failed\n"); goto err_ctx; }
    if (media_init  (&g_ctx) != 0) { MS_LOG_ERROR("media_init failed\n");   goto err_storage; }

    MS_LOG_INFO("MotionSense running (pid %d)\n", getpid());
    /* Fed only while frames reach storage, so a stalled pipeline resets the
     * board the same as a hung process. */
    ms_watchdog_start();
    unsigned stored = 0;
    while (atomic_load(&g_ctx.is_running))
    {
        unsigned n = atomic_load(&g_ctx.frames_stored);
        if (n != stored) { stored = n; ms_watchdog_feed(); }
        sleep(1);
    }
    MS_LOG_INFO("shutting down\n");

    /* Still armed during teardown: a shutdown that hangs resets too. */
    ms_watchdog_feed();
    media_stop(&g_ctx);
    storage_stop(&g_ctx);

    media_deinit(&g_ctx);
    storage_deinit(&g_ctx);
    ms_watchdog_stop();
    app_ctx_deinit(&g_ctx);
    closelog();
    return 0;

err_storage: storage_deinit(&g_ctx);
err_ctx:     app_ctx_deinit(&g_ctx);
    return 1;
}
