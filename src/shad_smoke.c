/* Emulator-only entry point. Never included in the installable package. */
#include "probe.h"
#include <stdio.h>
#include <string.h>
int main(void) {
    FoldProbe p;
    char report[1024];
    fold_probe(&p);
    int n=fold_report(&p,report,sizeof(report));
    if(n<0 || (size_t)n>=sizeof(report)) return 2;
    FILE *f=fopen("/data/foldps4-emulator-smoke.txt","w");
    if(!f) return 3;
    int ok=fputs(report,f)>=0;
    if(fclose(f)!=0) ok=0;
    if(!ok) return 4;
    puts(report);
    puts(p.passed?"FOLDPS4_EMULATOR_SMOKE_PASS":"FOLDPS4_EMULATOR_SMOKE_FAIL");
    return p.passed?0:1;
}
