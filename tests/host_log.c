/* Host check for the PS4 startup log path logic: fallback selection,
   append per line and error reporting. Usage: log-host <existing dir> */
#include "ps4log.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check(int condition, const char *name) {
    if (condition) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s\n", name);
        failures++;
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("usage: log-host <existing-dir>\n");
        return 2;
    }
    char missing[256], primary[256], alt[256];
    snprintf(missing, sizeof(missing), "%s/missing-parent/primary", argv[1]);
    snprintf(primary, sizeof(primary), "%s/primary", argv[1]);
    snprintf(alt, sizeof(alt), "%s/alt", argv[1]);

    FoldLogCandidate fallback_candidates[] = {
        { missing, "alpha-0.5-launch.txt" },
        { primary, "alpha-0.5-launch.txt" },
        { alt, "alpha-0.5-launch.txt" },
    };
    FoldLogTarget target;
    int index = fold_log_open(&target, fallback_candidates,
                              (int)(sizeof(fallback_candidates) / sizeof(fallback_candidates[0])));
    check(index == 1, "second candidate selected when first mkdir fails");
    check(target.usable && target.fallback, "fallback flag set");
    check(strstr(target.path, "/primary/alpha-0.5-launch.txt") != NULL,
          "fallback path recorded");
    check(strstr(target.primary_error, "mkdir ") == target.primary_error &&
              strlen(target.primary_error) > 0,
          "primary failure reason recorded");
    check(fold_log_write_line(&target, "main entered", 0) == 0,
          "first line write succeeds");
    check(fold_log_write_line(&target, "button ID", 2) == 0,
          "second line write succeeds");
    check(fold_log_write_kv(&target, "log path", target.path) == 0,
          "key/value write succeeds");

    char content[512] = "";
    FILE *f = fopen(target.path, "r");
    int read_ok = f && fread(content, 1, sizeof(content) - 1, f) > 0;
    if (f) fclose(f);
    check(read_ok && strstr(content, "main entered: 0\n") != NULL &&
              strstr(content, "button ID: 2\n") != NULL &&
              strstr(content, "log path: ") != NULL,
          "both lines are stored in the fallback file");

    FoldLogCandidate all_bad[] = {
        { missing, "x.txt" },
        { missing, "y.txt" },
    };
    FoldLogTarget bad;
    int bad_index = fold_log_open(&bad, all_bad, 2);
    check(bad_index == -1 && !bad.usable, "no usable path reported");
    check(bad.primary_error[0] != '\0', "unusable path reason kept");
    check(fold_log_write_line(&bad, "main entered", 0) == -1,
          "write without usable path fails without crashing");

    FoldLogCandidate good[] = { { primary, "direct.txt" } };
    FoldLogTarget direct;
    int direct_index = fold_log_open(&direct, good, 1);
    check(direct_index == 0 && direct.usable && !direct.fallback,
          "primary path used without fallback");
    check(fold_log_write_line(&direct, "ok", 1) == 0,
          "direct write succeeds");

    printf(failures ? "LOG TEST FAIL\n" : "LOG TEST PASS\n");
    return failures ? 1 : 0;
}
