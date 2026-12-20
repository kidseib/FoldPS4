#include "probe.h"
#include <stdio.h>
int main(void) {
    FoldProbe p; char report[1024];
    fold_probe(&p);
    int n=fold_report(&p,report,sizeof(report));
    if(n<0||(size_t)n>=sizeof(report)) return 2;
    fputs(report,stdout);
    return p.passed?0:1;
}
