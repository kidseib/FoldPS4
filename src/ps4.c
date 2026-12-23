/* FoldPS4 Alpha 0.5: original controller-screen recovery UI (VideoOut + Pad)
 * with a disk-flushed startup log, safe report save and system-service exit.
 * UI screens and tests are unchanged from the hardware-passing Alpha 0.4.
 * No system message dialogs, networking, CPUID/XGETBV or timers are used. */
#include "probe.h"
#include "ps4log.h"
#include "recovery_ui.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>

#define W 1920
#define H 1080
#define FRAME_BYTES ((size_t)W*H*4)
#define ALIGNMENT 0x200000
#define MEM_BYTES ((2*FRAME_BYTES+ALIGNMENT-1)&~(size_t)(ALIGNMENT-1))
#define BG 0xff10172aU
#define PANEL 0xff1c2944U
#define WHITE 0xffedf5ffU
#define MUTED 0xffa7b7d1U
#define BLUE 0xff70aaffU
#define GREEN 0xff59d9a1U
#define RED 0xffff8290U

/* Startup log path order. The primary failure and any fallback are recorded
   in the log itself and shown indirectly by the report save status on screen. */
static const FoldLogCandidate log_candidates[] = {
    { "/data/FoldPS4", "alpha-0.5-launch.txt" },
    { "/data", "FoldPS4-alpha-0.5-launch.txt" },
    { "/data/FOLD00001", "alpha-0.5-launch.txt" },
    { "/temp0/FoldPS4", "alpha-0.5-launch.txt" },
    { "/temp0", "FoldPS4-alpha-0.5-launch.txt" },
};
static FoldLogTarget g_log;

static void startup_log(const char *stage, int rc) {
    fold_log_write_line(&g_log, stage, rc);
}

/* Original 5x7 pixel glyphs, upper-case and numeric subset. */
static const uint8_t glyphs[36][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14}
};
static void rect(uint32_t *fb,int x,int y,int w,int h,uint32_t col) {
    if(x<0||y<0||w<0||h<0||x>W-w||y>H-h) return;
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) fb[(size_t)(y+j)*W+x+i]=col;
}
static void text(uint32_t *fb,int x,int y,const char *s,int scale,uint32_t col) {
    for(;*s;s++,x+=6*scale) {
        if(x>W-6*scale) break;
        int n=*s>='A'&&*s<='Z'?*s-'A':*s>='0'&&*s<='9'?26+*s-'0':-1;
        if(n>=0) {
            for(int r=0;r<7;r++) for(int c=0;c<5;c++)
                if(glyphs[n][r]&(1u<<(4-c))) rect(fb,x+c*scale,y+r*scale,scale,scale,col);
        } else if(*s=='.') rect(fb,x+2*scale,y+6*scale,scale,scale,col);
        else if(*s=='-') rect(fb,x+scale,y+3*scale,3*scale,scale,col);
        else if(*s==':') {rect(fb,x+2*scale,y+2*scale,scale,scale,col);rect(fb,x+2*scale,y+5*scale,scale,scale,col);}
    }
}
static int video=-1, pad=-1;
static void *mapped;
static off_t offset;
static uint32_t *frames[2];
static int current=0;
static int64_t flip_id=1;
static int init_video(void) {
    video=sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN,ORBIS_VIDEO_OUT_BUS_MAIN,0,NULL);
    if(video<0) return 0;
    if(sceKernelAllocateDirectMemory(0,sceKernelGetDirectMemorySize(),
                                   MEM_BYTES,ALIGNMENT,3,&offset)<0) return 0;
    if(sceKernelMapDirectMemory(&mapped,MEM_BYTES,0x33,0,offset,ALIGNMENT)<0) {
        mapped=NULL; return 0;
    }
    frames[0]=(uint32_t*)mapped;
    frames[1]=(uint32_t*)((char*)mapped+FRAME_BYTES);
    OrbisVideoOutBufferAttribute attr={0};
    sceVideoOutSetBufferAttribute(&attr,0x80000000,ORBIS_VIDEO_OUT_TILING_MODE_LINEAR,
                                 ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,W,H,W);
    void *ptrs[2]={frames[0],frames[1]};
    if(sceVideoOutRegisterBuffers(video,0,ptrs,2,&attr)<0) return 0;
    sceVideoOutSetFlipRate(video,0);
    return 1;
}
static int present(const char *state,const char *line1,const char *line2,
                   const char *hint,uint32_t accent) {
    uint32_t *fb=frames[current];
    rect(fb,0,0,W,H,BG);
    rect(fb,96,96,1728,8,BLUE);
    text(fb,120,150,"FOLDPS4  ALPHA 0.5",10,WHITE);
    text(fb,120,245,"OFFLINE HARDWARE RECOVERY",5,MUTED);
    rect(fb,100,330,1720,475,PANEL);
    rect(fb,100,330,12,475,accent);
    text(fb,155,390,state,8,accent);
    text(fb,155,535,line1,5,WHITE);
    text(fb,155,620,line2,5,WHITE);
    text(fb,120,860,hint,5,BLUE);
    text(fb,120,955,"NO NETWORK OR SCIENTIFIC SUBMISSIONS",4,MUTED);
    int64_t id=flip_id++;
    if(sceVideoOutSubmitFlip(video,current,ORBIS_VIDEO_OUT_FLIP_VSYNC,id)<0) return 0;
    /* Bounded polling rather than an indefinite equeue wait. */
    for(int i=0;i<500;i++) {
        OrbisVideoOutFlipStatus st={0};
        if(sceVideoOutGetFlipStatus(video,&st)<0) return 0;
        if(st.flipArg==id) { current^=1; return 1; }
        sceKernelUsleep(10000);
    }
    return 0;
}

/* Safe exit: request shell termination through the system service and never
   return to the C runtime. Returning from main caused the Alpha 0.3 crash
   (CE-34878-0) and the Alpha 0.4 Circle-exit crash/power-off. Manual VideoOut
   and direct-memory teardown before this call is avoided so scanout resources
   are released only after the service ends the process. If the request ever
   returns, stay alive sleeping instead of falling through to libc exit. */
static void safe_exit(int code) __attribute__((noreturn));
static void safe_exit(int code) {
    startup_log("exit begin",code);
    uint32_t module=sceSysmoduleLoadModuleInternal(
        ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE);
    startup_log("system service module",(int)module);
    int rc=sceSystemServiceLoadExec("exit",NULL);
    startup_log("exit request returned",rc);
    for(;;) sceKernelUsleep(1000000);
}

typedef struct {
    char path[192];
    char error[192];
} SaveInfo;

/* Low-level report save with fallback directories. Never crashes on failure;
   returns the error text for the on-screen status and the log. */
static int save_report(const char *report, SaveInfo *out) {
    const char *dirs[6];
    int count=0;
    memset(out,0,sizeof(*out));
    if(g_log.usable && g_log.dir[0]) dirs[count++]=g_log.dir;
    dirs[count++]="/data/FoldPS4";
    dirs[count++]="/data";
    dirs[count++]="/temp0/FoldPS4";
    dirs[count++]="/temp0";
    for(int i=0;i<count;i++) {
        const char *dir=dirs[i];
        int duplicate=0;
        for(int j=0;j<i;j++) if(strcmp(dirs[j],dir)==0) duplicate=1;
        if(duplicate) continue;
        if(dir[0] && mkdir(dir,0755)<0 && errno!=EEXIST) {
            if(!out->error[0])
                snprintf(out->error,sizeof(out->error),"mkdir %s errno=%d",dir,errno);
            continue;
        }
        char tmp[192],final[192];
        snprintf(tmp,sizeof(tmp),"%s/compatibility.txt.tmp",dir);
        snprintf(final,sizeof(final),"%s/compatibility.txt",dir);
        if(fold_file_write(tmp,report,0)!=0) {
            if(!out->error[0])
                snprintf(out->error,sizeof(out->error),"write %s errno=%d",tmp,errno);
            continue;
        }
        if(rename(tmp,final)==0) {
            snprintf(out->path,sizeof(out->path),"%s",final);
            return 1;
        }
        int rename_errno=errno;
        remove(tmp);
        if(fold_file_write(final,report,0)==0) {
            snprintf(out->path,sizeof(out->path),"%s",final);
            return 1;
        }
        if(!out->error[0])
            snprintf(out->error,sizeof(out->error),"rename %s errno=%d",final,rename_errno);
    }
    if(!out->error[0])
        snprintf(out->error,sizeof(out->error),"no writable report path");
    return 0;
}

static uint32_t buttons(void) {
    struct { OrbisPadData value; unsigned char extra[128]; } data={0};
    if(scePadReadState(pad,&data.value)<0 || !data.value.connected) return 0;
    return data.value.buttons;
}
int main(void) {
    /* First action: pick a writable log path and persist the first line. */
    fold_log_open(&g_log,log_candidates,
                  (int)(sizeof(log_candidates)/sizeof(log_candidates[0])));
    startup_log("main entered",0);
    if(g_log.usable) {
        fold_log_write_kv(&g_log,"version","FoldPS4 Alpha 0.5 (FOLD00001, SFO 01.00)");
        fold_log_write_kv(&g_log,"log path",g_log.path);
        if(g_log.fallback) {
            fold_log_write(&g_log,"primary log path failed; fallback log path in use\n");
            fold_log_write_kv(&g_log,"primary error",g_log.primary_error);
        }
    }
    startup_log("video init begin",0);
    if(!init_video()) {
        startup_log("video init failed",0);
        safe_exit(1);
    }
    startup_log("video init done",0);
    if(!present("READY","SHORT OFFLINE DIAGNOSTIC","X RUN TEST   CIRCLE EXIT",
                "INITIALIZING CONTROLLER",BLUE)) {
        startup_log("initial ready screen failed",0);
        safe_exit(2);
    }
    startup_log("initial ready screen shown",0);
    OrbisUserServiceInitializeParams param={0};
    param.priority=ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    startup_log("user service init begin",0);
    int user_rc=sceUserServiceInitialize(&param);
    startup_log("user service init",user_rc);
    startup_log("pad init begin",0);
    int pad_init=scePadInit();
    startup_log("pad init",pad_init);
    int32_t uid=-1;
    int get_rc=pad_init>=0?sceUserServiceGetInitialUser(&uid):-1;
    startup_log("initial user",get_rc>=0?(int)uid:get_rc);
    startup_log("pad open begin",0);
    if(pad_init<0 || get_rc<0 || (pad=scePadOpen(uid,0,0,NULL))<0) {
        startup_log("controller error",0);
        present("CONTROLLER ERROR","PAD INITIALIZATION FAILED","CLOSE APP WITH PS BUTTON",
                "NO TEST WAS RUN",RED);
        for(int i=0;i<600;i++) sceKernelUsleep(100000);
        startup_log("controller error wait finished",3);
        safe_exit(3);
    }
    startup_log("pad opened",0);
    if(!present("READY","SHORT OFFLINE DIAGNOSTIC","X RUN TEST   CIRCLE EXIT",
                "PRESS X TO START",BLUE)) {
        startup_log("ready screen failed",0);
        safe_exit(2);
    }
    startup_log("ready screen shown",0);
    enum FoldScreen screen=FOLD_WELCOME;
    uint32_t prev=buttons();
    int display_failed=0;
    for(;;) {
        uint32_t now=buttons();
        if(fold_new_press(prev,now,ORBIS_PAD_BUTTON_CIRCLE)) {
            startup_log("circle exit pressed",(int)screen);
            break;
        }
        if(fold_new_press(prev,now,ORBIS_PAD_BUTTON_CROSS)) {
            startup_log("cross pressed",(int)screen);
            if(screen==FOLD_WELCOME) {
                startup_log("integer test begin",0);
                if(!present("INTEGER TEST","RUNNING 1000 STEPS","PLEASE WAIT",
                            "OFFLINE TEST",BLUE)) { display_failed=1; break; }
                int ok=fold_integer_check();
                screen=ok?FOLD_INTEGER_OK:FOLD_INTEGER_FAIL;
                startup_log("integer test result",ok);
                if(!present(ok?"INTEGER PASS":"INTEGER FAIL",
                            ok?"CONTROLLER AND INTEGER MATH WORK":"INTEGER CHECK FAILED",
                            ok?"X RUN DOUBLE PRECISION TEST":"CIRCLE EXIT",
                            ok?"NEXT STAGE IS NUMERICAL":"PHOTOGRAPH THIS SCREEN",ok?GREEN:RED)) { display_failed=1; break; }
            } else if(screen==FOLD_INTEGER_OK) {
                screen=FOLD_MATH_RUNNING;
                startup_log("double precision test begin",0);
                if(!present("DOUBLE PRECISION TEST","RUNNING 2000000 STEPS","PLEASE WAIT",
                            "NO CPU FEATURE OR CLOCK CALLS",BLUE)) { display_failed=1; break; }
                FoldProbe p;
                startup_log("probe begin",0);
                fold_probe_observed(&p,startup_log);
                int passed=p.passed;
                screen=passed?FOLD_MATH_PASS:FOLD_MATH_FAIL;
                startup_log("double precision test result",passed);
                SaveInfo saved;
                int saved_ok=0;
                char report[1024];
                startup_log("report format begin",0);
                int n=fold_report(&p,report,sizeof(report));
                startup_log("report format done",n);
                if(n>=0 && (size_t)n<sizeof(report)) {
                    startup_log("report save begin",0);
                    saved_ok=save_report(report,&saved);
                    startup_log("report saved",saved_ok);
                    if(saved_ok) {
                        fold_log_write_kv(&g_log,"report path",saved.path);
                    } else {
                        fold_log_write_kv(&g_log,"report error",saved.error);
                        startup_log("report write failed",0);
                    }
                } else {
                    fold_log_write_kv(&g_log,"report error","format failed");
                    startup_log("report write failed",0);
                }
                const char *hint=saved_ok?"REPORT SAVED   CIRCLE EXIT":
                                           "REPORT NOT SAVED   PHOTOGRAPH";
                if(!present(passed?"DIAGNOSTIC PASS":"DIAGNOSTIC FAIL",
                            passed?"2000000 STEPS COMPLETED":"NUMERICAL CHECK FAILED",
                            passed?"ENERGY DRIFT BELOW 3 PPM":"PHOTOGRAPH THIS SCREEN",
                            hint,passed?GREEN:RED)) { display_failed=1; break; }
                startup_log("diagnostic screen shown",saved_ok);
            }
        }
        prev=now;
        sceKernelUsleep(16667);
    }
    startup_log("main loop ended",display_failed);
    int exit_code=display_failed?2:
        ((screen==FOLD_MATH_FAIL || screen==FOLD_INTEGER_FAIL)?1:0);
    safe_exit(exit_code);
}
