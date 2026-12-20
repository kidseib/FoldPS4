/* Emulator-only entry point for the offline physics kernel check.
   Never included in the installable package. */
#include "lj.h"
#include <stdio.h>
#include <string.h>
int main(void) {
    FoldLjResult r;
    char report[1024];
    fold_lj_selfcheck(&r);
    int n = fold_lj_report(&r, report, sizeof(report));
    if (n < 0 || (size_t)n >= sizeof(report)) return 2;
    FILE *f = fopen("/data/foldps4-emulator-physics.txt", "w");
    if (!f) return 3;
    int ok = fputs(report, f) >= 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok) return 4;
    puts(report);
    puts(r.passed ? "FOLDPS4_PHYSICS_CHECK_PASS" : "FOLDPS4_PHYSICS_CHECK_FAIL");
    return r.passed ? 0 : 1;
}
