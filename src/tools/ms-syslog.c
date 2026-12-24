/* Mirror BusyBox syslog without making syslogd wait for the card. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

#include "motionsense/board.h"
#include "motionsense/utils.h"

#ifndef SOURCE
#define SOURCE "/var/log/messages"
#endif
#define LOG_NAME "system.log"
#define LIMIT (2 * 1024 * 1024)

static volatile sig_atomic_t stopping;

static void stop(int sig)
{
    stopping = 1;
}

static int log_directory(void)
{
    int root = open(g_board.storage_root, O_DIRECTORY | O_RDONLY | O_NOFOLLOW);
    if (root < 0)
        return -1;

    /* Pin the mount before checking it so removal cannot redirect writes to flash. */
    int dir = -1;
    struct stat here, parent;
    if (g_board.storage_removable &&
        (fstat(root, &here) || fstatat(root, "..", &parent, 0) ||
         here.st_dev == parent.st_dev))
        goto done;
    if (mkdirat(root, "MotionSense", 0755) == 0)
        fsync(root);
    else if (errno != EEXIST)
        goto done;
    dir = openat(root, "MotionSense", O_DIRECTORY | O_RDONLY | O_NOFOLLOW);
done:
    close(root);
    return dir;
}

static int append(int dir, const char *buf, size_t len)
{
    struct stat st;
    if (fstatat(dir, LOG_NAME, &st, AT_SYMLINK_NOFOLLOW) == 0) {
        if (!S_ISREG(st.st_mode) || st.st_nlink != 1)
            return -1;
        if (st.st_size + (off_t)len > LIMIT &&
            renameat(dir, LOG_NAME, dir, LOG_NAME ".1") < 0)
            return -1;
    } else if (errno != ENOENT) {
        return -1;
    }

    int fd = openat(dir, LOG_NAME, O_WRONLY | O_CREAT | O_APPEND |
                    O_NOFOLLOW | O_NONBLOCK, 0600);
    if (fd < 0)
        return -1;
    int rc = write_all(fd, buf, len);
    if (rc == 0)
        rc = fsync(fd);
    close(fd);
    if (rc == 0)
        fsync(dir);
    return rc;
}

static int copy_new(int src)
{
    struct stat st;
    off_t pos = lseek(src, 0, SEEK_CUR);
    if (pos < 0 || fstat(src, &st) < 0)
        return -1;
    if (pos > st.st_size && (pos = lseek(src, 0, SEEK_SET)) < 0)
        return -1;
    if (pos == st.st_size)
        return 0;

    int dir = log_directory();
    if (dir < 0)
        return -1;
    char buf[16384];
    while (pos < st.st_size) {
        ssize_t n = pread(src, buf, sizeof(buf), pos);
        if (n <= 0 || append(dir, buf, n) < 0) {
            close(dir);
            return -1;
        }
        pos += n;
        if (lseek(src, pos, SEEK_SET) < 0) {
            close(dir);
            return -1;
        }
    }
    close(dir);
    return 0;
}

static void mirror(int *src)
{
    int next = open(SOURCE, O_RDONLY | O_NOFOLLOW);
    if (next < 0)
        return;
    if (*src < 0)
        *src = open(SOURCE ".0", O_RDONLY | O_NOFOLLOW);
    if (*src >= 0) {
        struct stat old, current;
        /* Drain the old inode even when syslogd has already renamed it. */
        if (copy_new(*src) < 0 || fstat(*src, &old) || fstat(next, &current) ||
            (old.st_dev == current.st_dev && old.st_ino == current.st_ino)) {
            close(next);
            return;
        }
        close(*src);
    }
    *src = next;
    copy_new(*src);
}

int main(void)
{
    signal(SIGTERM, stop);
    signal(SIGINT, stop);
    openlog("ms-syslog", LOG_PID, LOG_DAEMON);
    ms_board_load();
    int src = -1;
    for (;;) {
        bool last = stopping;
        if (ms_storage_present())
            mirror(&src);
        if (last)
            break;
        if (!stopping)
            sleep(2);
    }
    if (src >= 0)
        close(src);
    return 0;
}
