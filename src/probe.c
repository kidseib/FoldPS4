#include "probe.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static void cpu(unsigned leaf, unsigned sub, unsigned *a, unsigned *b, unsigned *c, unsigned *d) {
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(sub));
}
static unsigned xcr0(void) {
    unsigned a,d;
    __asm__ volatile("xgetbv": "=a"(a), "=d"(d): "c"(0));
    return a;
}
static double elapsed(struct timespec a, struct timespec b) {
    return (double)(b.tv_sec-a.tv_sec)+(double)(b.tv_nsec-a.tv_nsec)*1e-9;
}
static double absolute(double x) { return x < 0 ? -x : x; }
void fold_probe(FoldProbe *p) {
    unsigned a,b,c,d,max;
    memset(p,0,sizeof(*p));
    cpu(0,0,&max,&b,&c,&d);
    memcpy(p->vendor,&b,4); memcpy(p->vendor+4,&d,4); memcpy(p->vendor+8,&c,4);
    if(max>=1) {
        cpu(1,0,&a,&b,&c,&d);
        unsigned family=(a>>8)&15, model=(a>>4)&15;
        p->family=family+(family==15?((a>>20)&255):0);
        p->model=model+((family==6||family==15)?(((a>>16)&15)<<4):0);
        p->stepping=a&15;
        p->sse2=(d>>26)&1; p->sse41=(c>>19)&1; p->avx_cpu=(c>>28)&1;
        p->avx_os=p->avx_cpu && ((c>>27)&1) && ((xcr0()&6)==6);
    }
    if(max>=7) { cpu(7,0,&a,&b,&c,&d); p->avx2=p->avx_os && ((b>>5)&1); }
    /* Local numerical test only: velocity-Verlet integration of one
       dimensionless harmonic oscillator, not a Folding@home work unit. */
    double x=1.0,v=0.0,dt=0.002, maxerr=0.0;
    struct timespec start={0},end={0};
    int clock_ok=clock_gettime(CLOCK_MONOTONIC,&start)==0;
    p->steps=2000000;
    int finite=1;
    for(unsigned i=0;i<p->steps;i++) {
        v-=0.5*dt*x;
        x+=dt*v;
        v-=0.5*dt*x;
        double error=absolute(x*x+v*v-1.0);
        if(!(error>=0.0 && error<1.0)) { finite=0; break; }
        if(error>maxerr) maxerr=error;
    }
    if(clock_gettime(CLOCK_MONOTONIC,&end)==0 && clock_ok) p->seconds=elapsed(start,end);
    p->max_energy_error=maxerr;
    p->passed=finite && p->sse2 && maxerr<0.000003;
}
int fold_report(const FoldProbe *p,char *buf,size_t size) {
    return snprintf(buf,size,
        "FoldPS4 alpha 0.1 - OFFLINE diagnostic\n"
        "CPU: %s family %u model %u stepping %u\n"
        "SSE2: %s | SSE4.1: %s\n"
        "AVX CPU: %s | AVX OS: %s | AVX2: %s\n"
        "Velocity-Verlet local test: %s\n"
        "Steps: %u | Time: %.3f s\n"
        "Max relative energy error: %.9g\n"
        "No network, work units, or scientific submissions.\n",
        p->vendor,p->family,p->model,p->stepping,
        p->sse2?"yes":"no",p->sse41?"yes":"no",
        p->avx_cpu?"yes":"no",p->avx_os?"yes":"no",p->avx2?"yes":"no",
        p->passed?"PASS":"FAIL",p->steps,p->seconds,p->max_energy_error);
}
