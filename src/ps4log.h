#ifndef FOLD_PS4LOG_H
#define FOLD_PS4LOG_H
#include <stddef.h>

/* One possible log location. dir is created if missing; file is written
   inside dir. An empty dir writes file in the current directory. */
typedef struct {
    const char *dir;
    const char *file;
} FoldLogCandidate;

typedef struct {
    char dir[96];
    char path[192];
    char primary_error[192];
    int fallback; /* 1 when the first candidate failed and a later one was used */
    int usable;   /* 1 when a log path was opened successfully */
    int last_errno;
} FoldLogTarget;

/* Pick the first usable candidate (creating its directory if needed).
   Returns the candidate index, or -1 if none is usable. The primary
   failure reason is kept in primary_error even when a fallback works. */
int fold_log_open(FoldLogTarget *target, const FoldLogCandidate *candidates,
                  int count);
/* Append one line and close the file again. Returns 0 on success, -1 on
   error (errno is kept in target->last_errno and in errno). */
int fold_log_write(FoldLogTarget *target, const char *text);
int fold_log_write_line(FoldLogTarget *target, const char *stage, int rc);
int fold_log_write_kv(FoldLogTarget *target, const char *key,
                      const char *value);
/* Append (append != 0) or create/truncate a file, sync on open when the
   filesystem supports O_SYNC, and close it before returning. */
int fold_file_write(const char *path, const char *text, int append);
#endif
