#include "probe.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <orbis/libkernel.h>
#include <orbis/CommonDialog.h>
#include <orbis/MsgDialog.h>
#include <orbis/Sysmodule.h>
/* Best-effort breadcrumb: distinct from numerical report and earlier builds. */
static void startup_log(const char *stage, int rc) {
    if(mkdir("/data/FoldPS4",0755)<0 && errno!=EEXIST) return;
    FILE *f=fopen("/data/FoldPS4/alpha-0.3-launch.txt","a");
    if(!f) return;
    fprintf(f,"%s: %d\n",stage,rc);
    fclose(f);
}
/* Common dialog ABI initialization follows OpenOrbis dialog sample. */
static int dialog(const char *message,int yesno) {
    OrbisMsgDialogParam p;
    OrbisMsgDialogUserMessageParam u;
    /* Extra aligned storage protects the stack against result ABI padding
       differences. Fields still use the SDK-declared layout. */
    struct { OrbisMsgDialogResult value; unsigned char padding[128]; } r
        __attribute__((aligned(16)));
    memset(&p,0,sizeof(p)); memset(&u,0,sizeof(u)); memset(&r,0,sizeof(r));
    p.size=sizeof(p);
    p.baseParam.size=sizeof(p.baseParam);
    p.baseParam.magic=(uint32_t)(ORBIS_COMMON_DIALOG_MAGIC_NUMBER+(uintptr_t)&p.baseParam);
    p.mode=ORBIS_MSG_DIALOG_MODE_USER_MSG;
    u.msg=message;
    u.buttonType=yesno?ORBIS_MSG_DIALOG_BUTTON_TYPE_YESNO_FOCUS_NO:ORBIS_MSG_DIALOG_BUTTON_TYPE_OK;
    p.userMsgParam=&u;
    int rc=sceMsgDialogInitialize();
    startup_log("dialog initialize",rc);
    if(rc<0) return -1;
    rc=sceMsgDialogOpen(&p);
    startup_log("dialog open",rc);
    if(rc<0) { sceMsgDialogTerminate(); return -1; }
    for(;;) {
        int status=sceMsgDialogUpdateStatus();
        if(status==ORBIS_COMMON_DIALOG_STATUS_FINISHED) { startup_log("dialog finished",status); break; }
        if(status<0) { sceMsgDialogClose(); sceMsgDialogTerminate(); return -1; }
        sceKernelUsleep(16667);
    }
    startup_log("get result begin",0);
    rc=sceMsgDialogGetResult(&r.value);
    startup_log("get result returned",rc);
    if(rc>=0) startup_log("button ID",r.value.buttonId);
    int term=sceMsgDialogTerminate();
    startup_log("dialog terminate",term);
    if(rc<0 || term<0) return -1;
    return r.value.buttonId==ORBIS_MSG_DIALOG_BUTTON_ID_YES;
}
static int save(const char *report) {
    if(mkdir("/data/FoldPS4",0755)<0 && errno!=EEXIST) return 0;
    FILE *f=fopen("/data/FoldPS4/compatibility.txt.tmp","w");
    if(!f) return 0;
    int ok=fputs(report,f)>=0;
    if(fclose(f)!=0) ok=0;
    if(ok && rename("/data/FoldPS4/compatibility.txt.tmp","/data/FoldPS4/compatibility.txt")==0) return 1;
    remove("/data/FoldPS4/compatibility.txt.tmp");
    return 0;
}
int main(void) {
    startup_log("main entered",0);
    int rc=sceSysmoduleLoadModule(ORBIS_SYSMODULE_MESSAGE_DIALOG);
    startup_log("message dialog module",rc);
    if(rc<0) return 1;
    rc=sceCommonDialogInitialize();
    startup_log("common dialog",rc);
    if(rc<0) return 1;
    rc=dialog("FoldPS4 - Alpha 0.3\n\nRun a short offline CPU and numerical compatibility test?\nNo medical work or network requests are performed.",1);
    startup_log("consent dialog",rc);
    if(rc!=1) return 0;
    FoldProbe p; char report[1024],screen[1400];
    fold_probe_observed(&p,startup_log);
    startup_log("report format begin",0);
    int n=fold_report(&p,report,sizeof(report));
    startup_log("report format done",n);
    if(n<0 || (size_t)n>=sizeof(report)) return 2;
    int saved=save(report);
    startup_log("report saved",saved);
    snprintf(screen,sizeof(screen),"%s\n%s",report,saved?"Saved: /data/FoldPS4/compatibility.txt":"Report could not be saved. Photograph this screen.");
    startup_log("result dialog begin",0);
    dialog(screen,0);
    startup_log("exiting",0);
    return p.passed?0:1;
}
