#ifndef FOLD_PROBE_H
#define FOLD_PROBE_H
#include <stddef.h>
typedef struct {
    char vendor[13];
    unsigned family, model, stepping;
    int sse2, sse41, avx_cpu, avx_os, avx2;
    unsigned steps;
    double max_energy_error, seconds;
    int passed;
} FoldProbe;
typedef void (*FoldStage)(const char *stage, int rc);
void fold_probe_observed(FoldProbe *p, FoldStage stage);
void fold_probe(FoldProbe *p);
int fold_report(const FoldProbe *p, char *buf, size_t size);
#endif
