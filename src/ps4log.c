#include "ps4log.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef O_SYNC
#define O_SYNC 0
#endif

static void join_path(char *out, size_t size, const char *dir,
                      const char *file) {
    if (!dir || !dir[0]) {
        snprintf(out, size, "%s", file);
    } else {
        size_t n = strlen(dir);
        if (dir[n - 1] == '/') snprintf(out, size, "%s%s", dir, file);
        else snprintf(out, size, "%s/%s", dir, file);
    }
}

/* Open with O_SYNC so each write reaches the filesystem before close. Some
   filesystems reject O_SYNC; retry once without it in that case. */
static int open_sync(const char *path, int flags, int mode) {
    int fd = open(path, flags | O_SYNC, mode);
    if (fd < 0 && O_SYNC != 0 && (errno == EINVAL || errno == ENOSYS)) {
        fd = open(path, flags, mode);
    }
    return fd;
}

static int write_all(int fd, const char *data, size_t length) {
    while (length > 0) {
        ssize_t n = write(fd, data, length);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) {
            errno = EIO;
            return -1;
        }
        data += (size_t)n;
        length -= (size_t)n;
    }
    return 0;
}

int fold_file_write(const char *path, const char *text, int append) {
    int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    int fd = open_sync(path, flags, 0644);
    if (fd < 0) return -1;
    int rc = write_all(fd, text, strlen(text));
    int saved_errno = errno;
    if (close(fd) < 0 && rc == 0) {
        rc = -1;
        saved_errno = errno;
    }
    errno = saved_errno;
    return rc;
}

int fold_log_open(FoldLogTarget *target, const FoldLogCandidate *candidates,
                  int count) {
    if (!target) return -1;
    memset(target, 0, sizeof(*target));
    if (!candidates || count < 1) {
        snprintf(target->primary_error, sizeof(target->primary_error),
                 "no log path candidates");
        return -1;
    }
    for (int i = 0; i < count; i++) {
        const char *dir = candidates[i].dir ? candidates[i].dir : "";
        const char *file = candidates[i].file ? candidates[i].file : "";
        char path[192];
        char why[192] = "";
        int failed = 0;
        join_path(path, sizeof(path), dir, file);
        if (dir[0] && mkdir(dir, 0755) < 0 && errno != EEXIST) {
            snprintf(why, sizeof(why), "mkdir %.140s errno=%d", dir, errno);
            failed = 1;
        }
        if (!failed) {
            int fd = open_sync(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) {
                snprintf(why, sizeof(why), "open %.140s errno=%d", path, errno);
                failed = 1;
            } else {
                close(fd);
            }
        }
        if (!failed) {
            snprintf(target->dir, sizeof(target->dir), "%s", dir);
            snprintf(target->path, sizeof(target->path), "%s", path);
            target->fallback = i > 0;
            target->usable = 1;
            return i;
        }
        if (i == 0) {
            snprintf(target->primary_error, sizeof(target->primary_error),
                     "%s", why);
        }
    }
    return -1;
}

int fold_log_write(FoldLogTarget *target, const char *text) {
    if (!target) return -1;
    if (!target->usable) {
        errno = ENOENT;
        target->last_errno = ENOENT;
        return -1;
    }
    if (fold_file_write(target->path, text, 1) != 0) {
        target->last_errno = errno;
        return -1;
    }
    return 0;
}

int fold_log_write_line(FoldLogTarget *target, const char *stage, int rc) {
    char line[256];
    int n = snprintf(line, sizeof(line), "%s: %d\n", stage, rc);
    if (n < 0 || (size_t)n >= sizeof(line)) return -1;
    return fold_log_write(target, line);
}

int fold_log_write_kv(FoldLogTarget *target, const char *key,
                      const char *value) {
    char line[384];
    int n = snprintf(line, sizeof(line), "%s: %s\n", key, value ? value : "");
    if (n < 0 || (size_t)n >= sizeof(line)) return -1;
    return fold_log_write(target, line);
}
