#include "lj.h"
#include <stdio.h>
int main(void) {
    FoldLjResult r;
    char report[1024];
    fold_lj_selfcheck(&r);
    int n = fold_lj_report(&r, report, sizeof(report));
    if (n < 0 || (size_t)n >= sizeof(report)) return 2;
    fputs(report, stdout);
    return r.passed ? 0 : 1;
}
