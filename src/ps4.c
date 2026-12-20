/* FoldPS4 Alpha 0.4: original, bounded, no-system-dialog recovery UI.
 * Video allocation and pad initialization follow OpenOrbis sample conventions.
 * No filesystem, networking, CPUID/XGETBV, timers or printf in the UI path. */
#include "probe.h"
#include "recovery_ui.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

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
static int video=-1, pad=-1, registered=0, allocated=0, user_initialized=0;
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
    allocated=1;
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
    registered=1;
    sceVideoOutSetFlipRate(video,0);
    return 1;
}
static int present(const char *state,const char *line1,const char *line2,
                   const char *hint,uint32_t accent) {
    uint32_t *fb=frames[current];
    rect(fb,0,0,W,H,BG);
    rect(fb,96,96,1728,8,BLUE);
    text(fb,120,150,"FOLDPS4  ALPHA 0.4",10,WHITE);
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
static void cleanup(void) {
    if(pad>=0) scePadClose(pad);
    if(user_initialized) sceUserServiceTerminate();
    if(registered) sceVideoOutUnregisterBuffers(video,0);
    if(video>=0) sceVideoOutClose(video);
    if(mapped) sceKernelMunmap(mapped,MEM_BYTES);
    if(allocated) sceKernelReleaseDirectMemory(offset,MEM_BYTES);
}
static uint32_t buttons(void) {
    struct { OrbisPadData value; unsigned char extra[128]; } data={0};
    if(scePadReadState(pad,&data.value)<0 || !data.value.connected) return 0;
    return data.value.buttons;
}
int main(void) {
    if(!init_video()) { cleanup(); return 1; }
    if(!present("READY","SHORT OFFLINE DIAGNOSTIC","X RUN TEST   CIRCLE EXIT",
                "INITIALIZING CONTROLLER",BLUE)) { cleanup(); return 2; }
    OrbisUserServiceInitializeParams param={0};
    param.priority=ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    int32_t uid=-1;
    if(sceUserServiceInitialize(&param)>=0) user_initialized=1;
    if(scePadInit()<0 || sceUserServiceGetInitialUser(&uid)<0 ||
       (pad=scePadOpen(uid,0,0,NULL))<0) {
        present("CONTROLLER ERROR","PAD INITIALIZATION FAILED","CLOSE APP WITH PS BUTTON",
                "NO TEST WAS RUN",RED);
        for(int i=0;i<600;i++) sceKernelUsleep(100000);
        cleanup(); return 3;
    }
    if(!present("READY","SHORT OFFLINE DIAGNOSTIC","X RUN TEST   CIRCLE EXIT",
                "PRESS X TO START",BLUE)) { cleanup(); return 2; }
    enum FoldScreen screen=FOLD_WELCOME;
    uint32_t prev=buttons();
    int passed=0, display_failed=0;
    for(;;) {
        uint32_t now=buttons();
        if(fold_new_press(prev,now,ORBIS_PAD_BUTTON_CIRCLE)) break;
        if(fold_new_press(prev,now,ORBIS_PAD_BUTTON_CROSS)) {
            if(screen==FOLD_WELCOME) {
                if(!present("INTEGER TEST","RUNNING 1000 STEPS","PLEASE WAIT",
                            "OFFLINE TEST",BLUE)) { display_failed=1; break; }
                int ok=fold_integer_check();
                screen=ok?FOLD_INTEGER_OK:FOLD_INTEGER_FAIL;
                if(!present(ok?"INTEGER PASS":"INTEGER FAIL",
                            ok?"CONTROLLER AND INTEGER MATH WORK":"INTEGER CHECK FAILED",
                            ok?"X RUN DOUBLE PRECISION TEST":"CIRCLE EXIT",
                            ok?"NEXT STAGE IS NUMERICAL":"PHOTOGRAPH THIS SCREEN",ok?GREEN:RED)) { display_failed=1; break; }
            } else if(screen==FOLD_INTEGER_OK) {
                screen=FOLD_MATH_RUNNING;
                if(!present("DOUBLE PRECISION TEST","RUNNING 2000000 STEPS","PLEASE WAIT",
                            "NO CPU FEATURE OR CLOCK CALLS",BLUE)) { display_failed=1; break; }
                FoldProbe p;
                fold_probe(&p);
                passed=p.passed;
                screen=passed?FOLD_MATH_PASS:FOLD_MATH_FAIL;
                if(!present(passed?"DIAGNOSTIC PASS":"DIAGNOSTIC FAIL",
                            passed?"2000000 STEPS COMPLETED":"NUMERICAL CHECK FAILED",
                            passed?"ENERGY DRIFT BELOW 3 PPM":"PHOTOGRAPH THIS SCREEN",
                            "CIRCLE EXIT   REPORT THIS RESULT",passed?GREEN:RED)) { display_failed=1; break; }
            }
        }
        prev=now;
        sceKernelUsleep(16667);
    }
    cleanup();
    if(display_failed) return 2;
    return (screen==FOLD_MATH_FAIL || screen==FOLD_INTEGER_FAIL)?1:0;
}
