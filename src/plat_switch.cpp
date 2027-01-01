#include <mutex>
#include <condition_variable>
// Switch: real games, settings and sensors through libnx. Does not touch the HOME menu or system files.
#include "plat.h"
#include "media.h"
#include "prof.h"
#include <map>
#include <cstdarg>
#include <cmath>
#include <thread>
#include <atomic>
extern "C"{
#include "tune.h"
}
void mediaPull(int16_t*,int);
static void audioInit();static void audioExit();static std::atomic<bool> okTune{false},sndOk{false};static bool tuneAlive();
#include <switch.h>
#ifdef KEION_DEV
#define ROMFS_ "sdmc:/slaunch/keion/room-sys.romfs"   /* for testing our build next to the working one */
#else
#define ROMFS_ "sdmc:/slaunch/keion/room.romfs"
#endif
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <pulsar.h>
#include <dirent.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <exception>
#include <new>
#include <malloc.h>
#include <signal.h>
#define DIR_ "sdmc:/switch/keion-room"
static EGLDisplay D;static EGLContext C;static EGLSurface S;static PadState pad;static HidSixAxisSensorHandle six;static bool sixOk=false;static AccountUid uid{};static bool uidOk=false;static float gx=0,gy=0;static uint32_t rep=0;static u64 repT=0;static bool quitReq=false;
static bool okNs,okPdm,okLbl,okAud,okPsm,okSet,okNifm,okCaps,okBtm,okBtmDrv,okSpsm,okPls;static PLSR_PlayerSoundId snd[S_NUM];static FILE*logFile=nullptr;
/* before the first frame the log is collected in memory: every write to the card cost milliseconds. Milestones still go to the black box at once */
static std::mutex logM;static std::string logBuf;
static void logOut(){std::string s;{std::lock_guard<std::mutex> l(logM);if(!logFile)return;s.swap(logBuf);}if(!s.empty()){fputs(s.c_str(),logFile);fflush(logFile);}}
/* from the first live frame lines go to a background thread: a write to the card takes milliseconds */
static void logLine(const char*b){bool e;{std::lock_guard<std::mutex> l(logM);if(logBuf.size()>65536)return;e=logBuf.empty();logBuf+=b;logBuf+='\n';if(!logFile)return;}if(!bgLive)logOut();else if(e)bgRun(logOut);}
static void logOpen(){{std::lock_guard<std::mutex> l(logM);if(logFile)return;mkdir("sdmc:/switch",0777);mkdir(DIR_,0777);remove(DIR_"/log.prev.txt");rename(DIR_"/log.txt",DIR_"/log.prev.txt");logFile=fopen(DIR_"/log.txt","w");}logOut();}
#define LOG(...) platLog(__VA_ARGS__)
static void trace(bool now,const char*f,...);
#ifdef KEION_SHELL
/* ---- black box: trace.txt, 256 lines of 128 bytes in a circle, the file does not grow. fflush does not reach the card (fsdev writes without Flush), so milestones are written with raw fs and Flush. A separate thread writes, the room does not wait for the card. It is also the watchdog: it sees when frames stop. ---- */
static const int TN=256,TL=128;static FsFileSystem tFs;static FsFile tF;static bool tOk=false;static std::atomic<u32> tSeq{0},beat{0};static std::atomic<int> busy{0};static std::atomic<const char*> step{"init"};
static Mutex tM;static CondVar tC;static char tQ[48][TL];static int tHead=0,tCnt=0;static Thread wT;static bool wOn=false;static std::atomic<bool> wStop{false};
extern "C" char _start[];
static u32 traceFmt(char*o,const char*t){char b[TL+1];u32 q=tSeq++;int n=snprintf(b,sizeof b,"%08x %9llu %s",(unsigned)q,(unsigned long long)(armTicksToNs(armGetSystemTick())/1000000),t);if(n>TL-1)n=TL-1;memcpy(o,b,n);memset(o+n,' ',TL-1-n);o[TL-1]='\n';return q;}
static void traceOut(const char*l){if(!tOk)return;u32 q=(u32)strtoul(std::string(l,8).c_str(),0,16);fsFileWrite(&tF,(s64)(q%TN)*TL,l,TL,FsWriteOption_Flush);}
/* for crashes: no heap and no stdio */
static void traceRaw(const char*t){if(!tOk)return;char l[TL];u32 q=traceFmt(l,t);fsFileWrite(&tF,(s64)(q%TN)*TL,l,TL,FsWriteOption_Flush);}
static void trace(bool now,const char*f,...){beat++;if(!tOk)return;char t[TL];va_list a;va_start(a,f);vsnprintf(t,sizeof t,f,a);va_end(a);if(now||!wOn){traceRaw(t);return;}
    mutexLock(&tM);if(tCnt<48)traceFmt(tQ[(tHead+tCnt++)%48],t);mutexUnlock(&tM);condvarWakeOne(&tC);}
static void traceDrain(){while(true){char l[TL];mutexLock(&tM);bool g=tCnt>0;if(g){memcpy(l,tQ[tHead],TL);tHead=(tHead+1)%48;tCnt--;}mutexUnlock(&tM);if(!g)return;traceOut(l);}}
/* die quietly: svcExitProcess closes only the room and the daemon starts it again. An unhandled exception would send creport into a full-screen fatal error */
[[noreturn]] static void die(const char*w){static std::atomic<bool> in{false};if(!in.exchange(true)){char t[TL];snprintf(t,sizeof t,"DIE %s, step %s",w,step.load());traceRaw(t);}svcExitProcess();__builtin_unreachable();}
static bool canRead(u64 p){MemoryInfo m;u32 pg;return p&&!(p&7)&&R_SUCCEEDED(svcQueryMemory(&m,&pg,p))&&(m.perm&Perm_R)&&p+16<=m.addr+m.size;}
static void traceStack(const char*w,u64 pc,u64 lr,u64 fp){char t[TL];u64 b=(u64)_start;int n=snprintf(t,sizeof t,"%s pc %llx lr %llx bt",w,(unsigned long long)(pc-b),(unsigned long long)(lr-b));for(int i=0;i<7&&canRead(fp)&&n<TL-32;i++){u64*q=(u64*)fp;n+=snprintf(t+n,sizeof t-n," %llx",(unsigned long long)(q[1]-b));if(q[0]<=fp)break;fp=q[0];}traceRaw(t);}
extern "C"{alignas(16) u8 __nx_exception_stack[0x4000];u64 __nx_exception_stack_size=sizeof(__nx_exception_stack);
void __libnx_exception_handler(ThreadExceptionDump*c){char t[TL];snprintf(t,sizeof t,"CRASH type %x far %llx esr %x",c->error_desc,(unsigned long long)c->far.x,c->esr);traceRaw(t);traceStack("CRASH",c->pc.x,c->lr.x,c->fp.x);die("exception");}}
/* libEGL from portlibs calls fatalThrow on any frame queue error, which is a fatal screen and a dead console. Replaced: only the room goes down */
extern "C" void NX_NORETURN fatalThrow(Result r){char t[TL];snprintf(t,sizeof t,"EGL FATAL %x (%04d-%04d)",r,2000+R_MODULE(r),R_DESCRIPTION(r));traceRaw(t);traceStack("EGL",(u64)__builtin_return_address(0),0,(u64)__builtin_frame_address(0));die("egl");}
static void watch(void*){int miss=0;u32 last=beat;Handle mt=envGetMainThreadHandle();while(!wStop){mutexLock(&tM);if(!tCnt)condvarWaitTimeout(&tC,&tM,500000000ull);mutexUnlock(&tM);traceDrain();
    /* we count our own wake-ups, not the clock: while the console sleeps the thread stands still with everyone else */
    static u64 pt=0;u64 n=armTicksToNs(armGetSystemTick());if(n-pt<450000000ull)continue;pt=n;u32 b=beat;if(b!=last||busy>0){last=b;miss=0;continue;}miss++;
    if(miss==8){ThreadContext c;bool ok=false;if(R_SUCCEEDED(svcSetThreadActivity(mt,ThreadActivity_Paused))){ok=R_SUCCEEDED(svcGetThreadContext3(&c,mt));svcSetThreadActivity(mt,ThreadActivity_Runnable);}
        char t[TL];snprintf(t,sizeof t,"STALL 4 s, step %s",step.load());traceRaw(t);if(ok)traceStack("STALL",c.pc.x,c.lr,c.fp);}
    if(miss==60)die("stalled 30 s");}
    traceDrain();}
static void traceOpen(){std::set_terminate([]{die("terminate");});std::set_new_handler([]{die("out of memory");});signal(SIGABRT,[](int){die("abort");});static const char*F="/switch/keion-room/trace.txt";if(R_FAILED(fsOpenSdCardFileSystem(&tFs)))return;s64 z=0;Result r=fsFsOpenFile(&tFs,F,FsOpenMode_Read|FsOpenMode_Write,&tF);if(R_SUCCEEDED(r)&&(R_FAILED(fsFileGetSize(&tF,&z))||z!=TN*TL)){fsFileClose(&tF);fsFsDeleteFile(&tFs,F);r=1;}
    static char b[TN*TL+1];if(R_FAILED(r)){if(R_FAILED(fsFsCreateFile(&tFs,F,TN*TL,0))||R_FAILED(fsFsOpenFile(&tFs,F,FsOpenMode_Read|FsOpenMode_Write,&tF))){fsFsClose(&tFs);return;}memset(b,' ',TN*TL);for(int i=1;i<=TN;i++)b[i*TL-1]='\n';fsFileWrite(&tF,0,b,TN*TL,FsWriteOption_Flush);}
    else{u64 g=0;fsFileRead(&tF,0,b,TN*TL,FsReadOption_None,&g);u32 m=0;for(int i=0;i<TN;i++){char h[9]={};memcpy(h,b+i*TL,8);char*e;u32 q=(u32)strtoul(h,&e,16);if(e==h+8&&q>=m)m=q+1;}tSeq=m;}
    tOk=true;mutexInit(&tM);condvarInit(&tC);
    wOn=R_SUCCEEDED(threadCreate(&wT,watch,nullptr,nullptr,0x8000,0x2B,1));if(wOn&&R_FAILED(threadStart(&wT))){threadClose(&wT);wOn=false;}}
static void traceClose(){if(!tOk)return;if(wOn){wStop=true;condvarWakeOne(&tC);threadWaitForExit(&wT);threadClose(&wT);wOn=false;}traceRaw("exit: platform closed");tOk=false;fsFileClose(&tF);fsFsClose(&tFs);}
struct Busy{Busy(const char*s){busy++;step=s;}~Busy(){step="frame";busy--;}};   // the watchdog ignores long system calls
#define STEP(s) (step=(s))
/* the room peaks at 176..195 MB. Everything above this limit stays free: Switch Frame Tap borrows 42 MB from the same pool and keeps 48 MB more for system windows, or the menu is not streamed */
static constexpr u64 HEAP_MAX=0x12000000;
/* all applet memory went into the room's heap: nothing was left for system windows above it (hbloader keeps a reserve for the same reason). The retry is needed if the previous applet has not returned its memory yet */
extern "C"{extern char*fake_heap_start,*fake_heap_end;void __libnx_initheap(void){void*a=nullptr;size_t z=0;Result r=1;for(int i=0;i<30&&R_FAILED(r);i++){if(i)svcSleepThread(100000000ull);u64 t=0,u=0;svcGetInfo(&t,InfoType_TotalMemorySize,CUR_PROCESS_HANDLE,0);svcGetInfo(&u,InfoType_UsedMemorySize,CUR_PROCESS_HANDLE,0);if(t<=u+0x200000)continue;u64 f=t-u;if(f<0x14000000&&i<20)continue;z=std::min<u64>(f-(f>0x16000000?0x3000000:0x200000),HEAP_MAX)&~0x1FFFFFull;r=svcSetHeapSize(&a,z);}
    if(R_FAILED(r))diagAbortWithResult(MAKERESULT(Module_Libnx,LibnxError_HeapAllocFailed));fake_heap_start=(char*)a;fake_heap_end=(char*)a+z;}}
#else
static void trace(bool,const char*,...){}struct Busy{Busy(const char*){}};
#define STEP(s) ((void)0)
#endif
static std::recursive_mutex svM;void platLock(bool on){if(on)svM.lock();else svM.unlock();}
time_t platNow(){
#ifdef KEION_SHELL
    extern time_t shellNow();return shellNow();
#else
    return time(0);
#endif
}
static bool glOk=false;u64 bornTick=0;
/* Mesa enables hardware ASTC only for chip 0x12b (GM20B, which is the Tegra X1), but the Switch libdrm calls it 0x120. Without the fix Mesa silently unpacks pictures on the CPU: the first frame waited 2.4 s. -Wl,--wrap in the Makefile */
extern "C"{struct nouveau_object;struct nouveau_device;int __real_nouveau_device_new(nouveau_object*,int32_t,void*,uint32_t,nouveau_device**);
int __wrap_nouveau_device_new(nouveau_object*p,int32_t c,void*d,uint32_t z,nouveau_device**o);}
#include <nouveau.h>
int __wrap_nouveau_device_new(nouveau_object*p,int32_t c,void*d,uint32_t z,nouveau_device**o){int r=__real_nouveau_device_new(p,c,d,z,o);struct stat q;if(!r&&o&&*o&&(*o)->chipset==0x120&&stat(DIR_"/no_astc",&q))(*o)->chipset=0x12b;return r;}
double platTime(){return armTicksToNs(armGetSystemTick())/1e9;}
std::string platRes(const std::string&f){return"romfs:/"+f;}
static void initSound(){static const char*const Q[S_NUM][3]={{"SeGameIconFocus","SeBtnFocus",0},{"SeBtnDecide","SeNaviDecide",0},{"SeFooterDecideBack","SeBtnDecide",0},{"SeNaviFocus","SeBtnFocus",0},{"StartupMenu_Game","SeBtnDecide",0},{"SeGameIconLimit","SeKeyErrorCursor",0},{"SeNaviDecide","SeBtnDecide",0},{"SeToggleBtnOn","SeBtnDecide",0},{"SeSliderTickOver","SeBtnFocus",0},{0},{0},{0},{0},{0},{0},{0},{0}};static const char*W[S_NUM]={"focus","ok","back","zone","game","edge","open","toggle","knob","step","pop","grow","crash","shrink","shutter","tape","home"};
    int own=0;for(int i=0;i<S_NUM;i++)own+=sfxLoad(i,std::string(DIR_"/sounds/")+W[i]+".wav")||sfxLoad(i,std::string("romfs:/snd/")+W[i]+".wav");LOG("sound: own %d/%d",own,(int)S_NUM);for(auto&s:snd)s=PLSR_PLAYER_INVALID_SOUND;if(own==S_NUM)return;if(PLSR_RC_FAILED(plsrPlayerInit())){LOG("sound: init failed");return;}okPls=true;PLSR_BFSAR b;bool q=R_SUCCEEDED(romfsMountDataStorageFromProgram(0x0100000000001000,"qlaunch"));bool o=q&&PLSR_RC_SUCCEEDED(plsrBFSAROpen("qlaunch:/sound/qlaunch.bfsar",&b));LOG("sound: qlaunch %d bfsar %d",q,o);
    for(int i=0;i<S_NUM;i++){if(o)for(int k=0;k<3&&Q[i][k];k++)if(PLSR_RC_SUCCEEDED(plsrPlayerLoadSoundByName(&b,Q[i][k],&snd[i])))break;}if(o)plsrBFSARClose(&b);if(q)romfsUnmount("qlaunch");}
bool platSoundReady(){return sndOk;}
void platSound(Snd s){if(!sndOk)return;if(sfxPlay(s))return;if(okPls&&snd[s]!=PLSR_PLAYER_INVALID_SOUND)plsrPlayerPlay(snd[s]);}
static Shell shell_;Shell&platShell(){return shell_;}static const char*QL="sdmc:/atmosphere/contents/0100000000001000/exefs",*QO="sdmc:/atmosphere/contents/0100000000001000/exefs_off";
#ifdef KEION_SHELL
static Result timeRc[3]={1,1,1};static bool dispHeld=false;
extern "C"{AppletType __nx_applet_type=AppletType_LibraryApplet;u64 __nx_heap_size=0;extern TimeServiceType __nx_time_service_type;void __libnx_init_time(void);void __libnx_init_cwd(void);void __attribute__((weak)) __nx_win_init(void);
/* like libnx, but a failure of the time service does not kill the menu: next to a running game time:u may have no free sessions */
extern "C++"{extern u64 bornTick;}void __appInit(void){bornTick=armGetSystemTick();auto need=[](Result(*f)(),u32 e){Result r=1;for(int i=0;i<20;i++){if(R_SUCCEEDED(r=f()))return;svcSleepThread(100000000ull);}diagAbortWithResult(MAKERESULT(Module_Libnx,e));};need(smInitialize,LibnxError_InitFail_SM);
    if(!hosversionGet()&&R_SUCCEEDED(setsysInitialize())){SetSysFirmwareVersion f;if(R_SUCCEEDED(setsysGetFirmwareVersion(&f)))hosversionSet(MAKEHOSVERSION(f.major,f.minor,f.micro));setsysExit();}
    need(appletInitialize,LibnxError_InitFail_AM);need(hidInitialize,LibnxError_InitFail_HID);
    const TimeServiceType T[]={TimeServiceType_User,TimeServiceType_Menu,TimeServiceType_System};for(int i=0;i<3;i++){__nx_time_service_type=T[i];if(R_SUCCEEDED(timeRc[i]=timeInitialize())){__libnx_init_time();break;}}
    need(fsInitialize,LibnxError_InitFail_FS);fsdevMountSdmc();{struct stat q;if(!stat("sdmc:/slaunch/keion/hold_display",&q))dispHeld=R_SUCCEEDED(appletSetHandlesRequestToDisplay(true));}/* experiment, by a file: let am keep the previous picture until the room has its own */__libnx_init_cwd();if(__nx_win_init)__nx_win_init();}}
static bool smi(u32 cmd,const void*p=nullptr,size_t n=0){AppletStorage st;if(R_FAILED(appletCreateStorage(&st,0x4000))){LOG("smi: no storage");return false;}u32 h[2]={0x214C4D53,cmd};appletStorageWrite(&st,0,h,8);if(n)appletStorageWrite(&st,8,p,n);Result r=appletPushOutData(&st);LOG("smi %u: %x",cmd,r);appletStorageClose(&st);return R_SUCCEEDED(r);}
struct Status{AccountUid user;u64 app;bool has;u8 pad[3];u32 add,del;};struct BackSt{u64 magic;u32 ver,back;u64 app;u32 secs,rc;s32 tz;u32 reason;u64 rsv[3];};static_assert(sizeof(BackSt)==64,"back");static u32 dmnVer=0;static s32 clkTz=0;   /* sl::smi::BackStatus */
static s64 clkLocal=0;static u64 clkTick=0;static void shellStatus(){for(int i=0;i<4;i++){AppletStorage st;if(R_FAILED(appletPopInData(&st)))break;s64 z=0;appletStorageGetSize(&st,&z);if(z==(s64)sizeof(Status)){Status s{};appletStorageRead(&st,0,&s,sizeof s);shell_.on=true;shell_.cold=false;shell_.running=s.has?s.app:0;shell_.lock=s.has&&s.pad[0]==1;if(accountUidIsValid(&s.user)){uid=s.user;uidOk=true;}}else if(z==16){u64 c[2]={};appletStorageRead(&st,0,c,16);if(c[0]-0x4D49544E4F49454BULL<2){shell_.cold=c[0]!=0x4D49544E4F49454BULL;if(c[1]){clkLocal=(s64)c[1];clkTick=armGetSystemTick();}}}else if(z==(s64)sizeof(BackSt)){BackSt b{};appletStorageRead(&st,0,&b,sizeof b);if(b.magic==0x4B4341424E4F454BULL){dmnVer=b.ver;clkTz=b.tz;shell_.back=(int)b.back;shell_.backApp=b.app;shell_.backSecs=(int)b.secs;shell_.backRc=b.rc;LOG("daemon %u: back %u app %016lx secs %u rc %x reason %u tz %d",b.ver,b.back,b.app,b.secs,b.rc,b.reason,b.tz);}}appletStorageClose(&st);}LOG("clock from daemon %ld",(long)clkLocal);LOG("shell %d, suspended %016lx",shell_.on,shell_.running);}
/* the clock comes from the daemon if there are no time service sessions left; the time zone is already applied */
static bool ownClock(){return R_SUCCEEDED(timeRc[0])||R_SUCCEEDED(timeRc[1])||R_SUCCEEDED(timeRc[2])||!clkLocal;}
time_t shellNow(){return ownClock()?time(0):(time_t)(clkLocal+(s64)(armTicksToNs(armGetSystemTick()-clkTick)/1000000000ull));}
static double wokeT=0;double platWoke(){return wokeT;}static bool homeReq=false;static void shellPoll(){static bool sleep=false;auto pump=[]{AppletStorage st;while(R_SUCCEEDED(appletPopInData(&st))){u32 h[2]={};appletStorageRead(&st,0,h,8);appletStorageClose(&st);if(h[0]!=0x214C4D53)continue;LOG("shell event %u",h[1]);if(h[1]==7)sleep=true;else if(h[1]==6)sleep=false;else if(h[1]==1){homeReq=true;smi(23);}}};
    pump();if(!sleep)return;STEP("sleep");bool pl=medInfo().open&&medInfo().playing;if(pl)medPause(true);glFinish();LOG("sleep: drawing stopped");
    /* 20 s awake, not by the clock: the tick counter runs during sleep and the room started drawing before vi woke up */
    for(int i=0;sleep&&!quitReq&&i<660;i++){beat++;svcSleepThread(30000000);if(!appletMainLoop()){quitReq=true;break;}pump();}LOG("sleep: drawing again%s",sleep?" (no wake event)":"");wokeT=platTime();sleep=false;if(pl)medPause(false);}   /* no drawing while the console is falling asleep */
#endif
/* services, game list and sound are started by a separate thread; stage: 1 services, 2 games, 3 console state */
static std::mutex upM;static std::condition_variable upC;static int upStage=0;static bool upOn=false;static std::atomic<bool> shown{false},upEnd{false};static Thread upT;static std::vector<App> upApps;static Sys upSys;static void sysRead(Sys&);static void brightRestore();static void upWait(int n){if(!upOn)return;std::unique_lock<std::mutex> l(upM);upC.wait(l,[&]{return upStage>=n;});}static void upSet(int n){{std::lock_guard<std::mutex> l(upM);upStage=n;}upC.notify_all();LOG("load services %d  %.0f ms",n,(platTime()-platBorn())*1000);}static void appsList(std::vector<App>&);static bool uidSent=false;
double platBorn(){return armTicksToNs(bornTick)/1e9;}
static void upMain(void*);
bool platInit(){
#ifdef KEION_SHELL
    traceOpen();
#endif
    LOG("start, applet type %d, fw %u.%u.%u",(int)appletGetAppletType(),HOSVER_MAJOR(hosversionGet()),HOSVER_MINOR(hosversionGet()),HOSVER_MICRO(hosversionGet()));
    
#ifdef KEION_SHELL
    LOG("time: u %x a %x s %x",timeRc[0],timeRc[1],timeRc[2]);
    {Result r=romfsMountFromFsdev(ROMFS_,0,"romfs");if(R_FAILED(r)){LOG("romfs: %x",r);return false;}}
#else
    if(R_FAILED(romfsInit())){LOG("romfs failed");return false;}
#endif
    {u64 t=0,u=0;svcGetInfo(&t,InfoType_TotalMemorySize,CUR_PROCESS_HANDLE,0);svcGetInfo(&u,InfoType_UsedMemorySize,CUR_PROCESS_HANDLE,0);LOG("memory: %lu MB, used %lu",t>>20,u>>20);}
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);hidInitializeTouchScreen();   /* at once: presses made while loading are needed already */
#ifdef KEION_SHELL
    shellStatus();if(shell_.on&&uidOk){smi(1,&uid,sizeof uid);uidSent=true;}
#endif
    upOn=R_SUCCEEDED(threadCreate(&upT,upMain,NULL,NULL,0x40000,0x2D,1));if(upOn&&R_FAILED(threadStart(&upT))){threadClose(&upT);upOn=false;}if(!upOn){shown=true;upMain(nullptr);}LOG("load card %.0f ms",(platTime()-platBorn())*1000);return true;}
static EGLConfig winCf;
#ifdef KEION_SHELL
/* Switch Frame Tap starts after the menu, so it has not seen this window being made and cannot read its frames. When a viewer connects it leaves a request file: open the window once more, now through the module. Textures and the context stay. If that fails, the daemon opens the menu again */
extern "C" void __attribute__((weak)) __nx_win_exit(void);
static void winAgain(){static const char*const ASK="sdmc:/config/switch-frame-tap/need_capture_remount";static bool done=false;static int n=0;if(done||!glOk||++n%30)return;struct stat q;if(stat(ASK,&q))return;done=true;if(!__nx_win_exit||!__nx_win_init)return;
    Busy b("window again");double t=platTime();glFinish();eglMakeCurrent(D,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroySurface(D,S);S=EGL_NO_SURFACE;__nx_win_exit();__nx_win_init();
    NWindow*w=nwindowGetDefault();if(nwindowIsValid(w)){nwindowSetDimensions(w,1280,720);S=eglCreateWindowSurface(D,winCf,w,0);}
    if(S&&eglMakeCurrent(D,S,S,C)){eglSwapInterval(D,1);LOG("window opened again for the stream, %.0f ms",(platTime()-t)*1000);}else{LOG("window again failed %x",eglGetError());quitReq=true;}}
#endif
bool platVideo(){auto VT=[](const char*n){LOG("load %s %.0f ms",n,(platTime()-platBorn())*1000);};
    D=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(!D){LOG("egl: no display");return false;}LOG("egl: init");if(!eglInitialize(D,0,0)){LOG("egl: init failed %x",eglGetError());return false;}VT("egl");eglBindAPI(EGL_OPENGL_ES_API);EGLConfig&cf=winCf;EGLint n=0;
    for(int ms:{4,0}){EGLint at[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,24,EGL_SAMPLE_BUFFERS,ms?1:0,EGL_SAMPLES,ms,EGL_NONE};eglChooseConfig(D,at,&cf,1,&n);if(n)break;}
    if(!n){LOG("egl config failed");return false;}NWindow*w=nwindowGetDefault();nwindowSetDimensions(w,1280,720);S=eglCreateWindowSurface(D,cf,w,0);EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};C=eglCreateContext(D,cf,EGL_NO_CONTEXT,ca);if(!S||!C||!eglMakeCurrent(D,S,S,C)){LOG("egl failed %x",eglGetError());return false;}glOk=true;VT("context");eglSwapInterval(D,1);LOG("gl: %s",glGetString(GL_RENDERER));
    return true;}
static void upMain(void*){
    sixOk=R_SUCCEEDED(hidGetSixAxisSensorHandles(&six,1,HidNpadIdType_Handheld,HidNpadStyleTag_NpadHandheld));if(sixOk)hidStartSixAxisSensor(six);
    okNs=R_SUCCEEDED(nsInitialize());okPdm=R_SUCCEEDED(pdmqryInitialize());okLbl=R_SUCCEEDED(lblInitialize());okAud=R_SUCCEEDED(audctlInitialize());okPsm=R_SUCCEEDED(psmInitialize());okSet=R_SUCCEEDED(setsysInitialize());okNifm=R_SUCCEEDED(nifmInitialize(NifmServiceType_Admin));okCaps=R_SUCCEEDED(capsaInitialize());okBtm=R_SUCCEEDED(btmsysInitialize());okSpsm=R_SUCCEEDED(spsmInitialize());setInitialize();
    if(R_SUCCEEDED(accountInitialize(AccountServiceType_System))){if(!uidOk)uidOk=R_SUCCEEDED(accountGetPreselectedUser(&uid))&&accountUidIsValid(&uid);if(!uidOk)uidOk=R_SUCCEEDED(accountGetLastOpenedUser(&uid))&&accountUidIsValid(&uid);if(!uidOk){s32 k=0;uidOk=R_SUCCEEDED(accountListAllUsers(&uid,1,&k))&&k;}}
    LOG("ns %d pdm %d lbl %d aud %d psm %d set %d nifm %d caps %d btm %d spsm %d user %d six %d",okNs,okPdm,okLbl,okAud,okPsm,okSet,okNifm,okCaps,okBtm,okSpsm,uidOk,sixOk);
#ifdef KEION_SHELL
    if(shell_.on&&uidOk&&!uidSent)smi(1,&uid,sizeof uid);
#endif
    {struct stat q;shell_.canHome=!stat(QO,&q)||!stat(QL,&q);}upSet(1);appsList(upApps);upSet(2);brightRestore();sysRead(upSys);LOG("bright %.2f auto %d vol %.2f bat %d",upSys.bright,(int)upSys.autob,upSys.vol,upSys.battery);upSet(3);
    /* sound, log and sys-tune after the first frame: the card is busy with pictures, and sys-tune closes sm for a moment, which video start needs */
    for(int i=0;i<300&&!shown&&!upEnd;i++)svcSleepThread(10000000);logOpen();
    if(!upEnd){initSound();sndOk=true;audioInit();LOG("load sound %.0f ms",(platTime()-platBorn())*1000);}
    if(!upEnd&&R_SUCCEEDED(pmdmntInitialize())&&tuneAlive())platBgStart();LOG("sys-tune %d",(int)okTune);}
void platExit(){upEnd=true;bgLive=false;bgStop();if(upOn){threadWaitForExit(&upT);threadClose(&upT);upOn=false;}logOpen();LOG("exit: media");medClose();medFree();LOG("exit: audio");audioExit();pmdmntExit();if(okLbl)lblSwitchBacklightOn(0);if(sixOk)hidStopSixAxisSensor(six);if(okPls)plsrPlayerExit();
    /* the GPU must finish the frame before its buffers are taken away */
    if(D){if(glOk){LOG("exit: gpu");glFinish();}LOG("exit: egl");eglMakeCurrent(D,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(C)eglDestroyContext(D,C);if(S)eglDestroySurface(D,S);eglTerminate(D);}LOG("exit: services");
    accountExit();setExit();if(okSpsm)spsmExit();if(okBtm)btmsysExit();if(okCaps)capsaExit();if(okNifm)nifmExit();if(okSet)setsysExit();if(okPsm)psmExit();if(okAud)audctlExit();if(okLbl)lblExit();if(okPdm)pdmqryExit();if(okNs)nsExit();romfsExit();if(logFile){struct mallinfo m=mallinfo();LOG("exit: heap peak %zu MB",(size_t)m.arena>>20);fclose(logFile);logFile=nullptr;}
#ifdef KEION_SHELL
    traceClose();
#endif
}
static const std::pair<u64,uint32_t> KM[]={{HidNpadButton_AnyLeft,B_LEFT},{HidNpadButton_AnyRight,B_RIGHT},{HidNpadButton_AnyUp,B_UP},{HidNpadButton_AnyDown,B_DOWN},{HidNpadButton_A,B_A},{HidNpadButton_B,B_B},{HidNpadButton_X,B_X},{HidNpadButton_Y,B_Y},{HidNpadButton_L,B_L},{HidNpadButton_R,B_R},{HidNpadButton_ZL,B_ZL},{HidNpadButton_ZR,B_ZR},{HidNpadButton_Plus,B_PLUS},{HidNpadButton_Minus,B_MINUS}};
static bool was=false;void platTilt(float x,float y){gx=x;gy=y;}
/* While the snapshot is visible a separate thread collects presses: hid shared memory keeps only the last 17 samples. Only new presses count, not buttons still held from the game */
struct Early{uint32_t down;bool tap;float x,y;};static Early eQ[6];static int eN=0,eI=0;static std::atomic<bool> eRun{false};static Thread eT;static bool eOn=false;
static void eLoop(void*){PadState p;padInitializeDefault(&p);padUpdate(&p);HidTouchScreenState t{};bool w=hidGetTouchScreenStates(&t,1)&&t.count>0;while(eRun){svcSleepThread(8000000);padUpdate(&p);u64 k=padGetButtonsDown(&p)&~(u64)(HidNpadButton_StickRLeft|HidNpadButton_StickRRight|HidNpadButton_StickRUp|HidNpadButton_StickRDown);Early e{};for(auto&m:KM)if(k&m.first)e.down|=m.second;bool on=hidGetTouchScreenStates(&t,1)&&t.count>0;if(on&&!w){e.tap=true;e.x=t.touches[0].x;e.y=t.touches[0].y;}w=on;if((e.down||e.tap)&&eN<6)eQ[eN++]=e;}}
void platEarly(bool on){if(on&&!eOn){eRun=true;eOn=R_SUCCEEDED(threadCreate(&eT,eLoop,NULL,NULL,0x4000,0x2B,-2));if(eOn&&R_FAILED(threadStart(&eT))){threadClose(&eT);eOn=false;}}
    if(!on){if(eOn){eRun=false;threadWaitForExit(&eT);threadClose(&eT);eOn=false;}padUpdate(&pad);HidTouchScreenState t{};was=hidGetTouchScreenStates(&t,1)&&t.count>0;if(eN)LOG("early presses: %d",eN);}}
bool platFrame(Input&in){in=Input();
#ifdef KEION_SHELL
    beat++;STEP("frame");
#endif
#ifdef KEION_SHELL
    shellPoll();in.home=homeReq;homeReq=false;
#endif
    {static bool w=false;if(!w){w=true;upWait(1);}}
#ifdef KEION_DEV
    extern void devFrame();devFrame();
#endif
    if(!appletMainLoop()||quitReq)return false;padUpdate(&pad);u64 k=padGetButtonsDown(&pad),h=padGetButtons(&pad);if((h&HidNpadButton_L)&&(h&HidNpadButton_R))k&=HidNpadButton_L|HidNpadButton_R;   /* L+R+... opens Ultrahand: the room does not get the rest */
    
    u64 rs=HidNpadButton_StickRLeft|HidNpadButton_StickRRight|HidNpadButton_StickRUp|HidNpadButton_StickRDown;k&=~rs;h&=~rs;for(auto&m:KM){if(k&m.first)in.down|=m.second;if(h&m.first)in.held|=m.second;}u64 now=armTicksToNs(armGetSystemTick())/1000000;uint32_t d=in.held&15;if(d!=rep){rep=d;repT=now+380;}else if(d&&now>repT){in.down|=d;repT=now+110;}
    HidAnalogStickState r=padGetStickPos(&pad,1);auto z=[](s32 v){float f=v/32767.f;return f>-.12f&&f<.12f?0.f:f;};in.rx=z(r.x);in.ry=-z(r.y);
    if(sixOk){HidSixAxisSensorState s{};if(hidGetSixAxisSensorStates(six,&s,1)){auto c=[](float v){return v<-1?-1:v>1?1:v;};static u64 lt=0;u64 tn=armTicksToNs(armGetSystemTick());float q=lt?std::min(.05f,(tn-lt)/1e9f):0;lt=tn;float vx=s.angular_velocity.x,vz=s.angular_velocity.z+s.angular_velocity.y*.35f;if(vx*vx+vz*vz<.00001f)vx=vz=0;float k=1-q*.28f;gx=c((gx-vz*q*13)*k);gy=c((gy-vx*q*13)*k);}}in.gx=gx;in.gy=gy;
    HidTouchScreenState t{};bool on=hidGetTouchScreenStates(&t,1)&&t.count>0;in.tn=on?std::min(10,(int)t.count):0;for(int i=0;i<in.tn;i++)in.t[i]={(int)t.touches[i].finger_id,(float)t.touches[i].x,(float)t.touches[i].y};if(on&&!was){in.tap=true;in.tx=t.touches[0].x;in.ty=t.touches[0].y;}was=on;{static bool first=true;if(!first&&eI<eN&&!in.down&&!in.tap){Early&e=eQ[eI++];in.down=e.down;in.tap=e.tap;if(e.tap){in.tx=e.x;in.ty=e.y;}}first=false;}return true;}
void platWorker(int i){svcSetThreadCoreMask(CUR_THREAD_HANDLE,i,1u<<i);svcSetThreadPriority(CUR_THREAD_HANDLE,0x3B);}
void platBoost(bool on){Result r=appletSetCpuBoostMode(on?ApmCpuBoostMode_FastLoad:ApmCpuBoostMode_Normal);LOG("boost %d: %x",on,r);}
std::string platData(const char*f){return std::string(DIR_"/")+f;}double platUptime(){return platTime();}
void platSwap(){STEP("swap");static int bad=0;if(eglSwapBuffers(D,S))bad=0;else{if(!bad++)LOG("swap failed %x",eglGetError());svcSleepThread(16000000);if(bad>300)quitReq=true;}STEP("after swap");
    {static int k=0;if(k<2&&++k==(shell_.on&&!shell_.cold?2:1))shown=true;}
#ifdef KEION_SHELL
    if(dispHeld){dispHeld=false;appletSetHandlesRequestToDisplay(false);}
    winAgain();
    {static int n=0;if(shell_.on&&n<2&&++n==2)smi(23);}   /* the first frame is ready, the daemon's watchdog can relax */
#endif
}   /* frames are counted by prof.cpp */
void platInterval(int n){static int o=1;if(o!=n)eglSwapInterval(D,n);o=n;}
// ---- games ----
static void scanNro(std::vector<App>&v,const std::string&dir,int lvl){DIR*d=opendir(dir.c_str());if(!d)return;while(dirent*e=readdir(d)){std::string n=e->d_name,p=dir+"/"+n;if(n[0]=='.')continue;if(e->d_type==DT_DIR){if(lvl)scanNro(v,p,lvl-1);}else if(n.size()>4&&!strcasecmp(n.c_str()+n.size()-4,".nro")&&n!="keion-room.nro"){App a;a.hb=true;a.path=p;a.name=n.substr(0,n.size()-4);a.id=0xcbf29ce484222325ull;for(char c:p)a.id=(a.id^(unsigned char)c)*0x100000001b3ull;v.push_back(a);}}closedir(d);}
void platAppInfo(const App&a,AppInfo&o){o=AppInfo();if(a.hb){struct stat q;if(!stat(a.path.c_str(),&q))o.sd=o.base=q.st_size;return;}
    struct E{u8 st;u8 p[7];u64 app,patch,aoc;};NsApplicationOccupiedSize z{};Result r=nsCalculateApplicationOccupiedSize(a.id,&z);if(R_SUCCEEDED(r)){E e[4];static_assert(sizeof e==sizeof z,"size");memcpy(e,&z,sizeof e);for(auto&x:e){u64 t=x.app+x.patch+x.aoc;if(x.st==NcmStorageId_SdCard)o.sd+=t;else if(x.st==NcmStorageId_BuiltInUser)o.nand+=t;else continue;o.base+=x.app;o.patch+=x.patch;o.dlc+=x.aoc;}}else LOG("size: %x",r);
    static NsApplicationControlData c;u64 n=0;if(R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_Storage,a.id,&c,sizeof c,&n))){o.ver=std::string(c.nacp.display_version,strnlen(c.nacp.display_version,16));NacpLanguageEntry*l=nullptr;if(R_SUCCEEDED(nacpGetLanguageEntry(&c.nacp,&l))&&l)o.author=l->author;}PdmPlayStatistics s{};if(okPdm&&R_SUCCEEDED(pdmqryQueryPlayStatisticsByApplicationId(a.id,false,&s)))o.launches=s.total_launches;}
std::string platAppDelete(const App&a){if(a.hb)return tr("Homebrew is deleted with a file manager");u64 me=0;svcGetInfo(&me,InfoType_ProgramId,CUR_PROCESS_HANDLE,0);if(me==a.id)return tr("The room is running through it now");Busy bz("delete app");Result r=nsDeleteApplicationCompletely(a.id);LOG("delete %016lx: %x",a.id,r);if(R_SUCCEEDED(r))return"";char b[60];snprintf(b,60,tr("The system refused, code %04d-%04d"),2000+R_MODULE(r),R_DESCRIPTION(r));return b;}
void platApps(std::vector<App>&v){static bool used=false;if(!used&&upOn){used=true;upWait(2);v=std::move(upApps);return;}upWait(2);appsList(v);}
static void appsList(std::vector<App>&v){if(okNs){static NsApplicationRecord r[64];s32 off=0,n=0;while(R_SUCCEEDED(nsListApplicationRecord(r,64,off,&n))&&n>0){for(int i=0;i<n;i++){App a;a.id=r[i].application_id;a.name="…";PdmPlayStatistics s{};if(okPdm&&R_SUCCEEDED(uidOk?pdmqryQueryPlayStatisticsByApplicationIdAndUserAccountId(a.id,uid,false,&s):pdmqryQueryPlayStatisticsByApplicationId(a.id,false,&s))){a.minutes=(int)(s.playtime/60000000000ull);a.last=s.last_timestamp_user;}v.push_back(a);}off+=n;}}size_t g=v.size();scanNro(v,"sdmc:/switch",1);std::sort(v.begin()+g,v.end(),[](const App&a,const App&b){return strcasecmp(a.name.c_str(),b.name.c_str())<0;});LOG("apps %zu, homebrew %zu",g,v.size()-g);}
void platLoadApp(App&a){a.loaded=true;if(a.hb){FILE*f=fopen(a.path.c_str(),"rb");if(!f)return;NroHeader h;NroAssetHeader as;fseek(f,sizeof(NroStart),SEEK_SET);if(fread(&h,sizeof h,1,f)==1&&h.magic==NROHEADER_MAGIC){fseek(f,h.size,SEEK_SET);if(fread(&as,sizeof as,1,f)==1&&as.magic==NROASSETHEADER_MAGIC){if(as.nacp.size>=sizeof(NacpStruct)){NacpStruct*n=(NacpStruct*)malloc(sizeof(NacpStruct));fseek(f,h.size+as.nacp.offset,SEEK_SET);NacpLanguageEntry*l=nullptr;if(n&&fread(n,sizeof *n,1,f)==1&&R_SUCCEEDED(nacpGetLanguageEntry(n,&l))&&l&&l->name[0])a.name=l->name;free(n);}if(as.icon.size>0&&as.icon.size<0x100000){a.icon.resize(as.icon.size);fseek(f,h.size+as.icon.offset,SEEK_SET);if(fread(a.icon.data(),1,as.icon.size,f)!=as.icon.size)a.icon.clear();}}}fclose(f);return;}
    auto*c=(NsApplicationControlData*)malloc(sizeof(NsApplicationControlData));u64 sz=0;if(c&&R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_Storage,a.id,c,sizeof *c,&sz))&&sz>sizeof(c->nacp)){NacpLanguageEntry*l=nullptr;if(R_SUCCEEDED(nacpGetLanguageEntry(&c->nacp,&l))&&l&&l->name[0])a.name=l->name;a.icon.assign(c->icon,c->icon+std::min<u64>(sz-sizeof(c->nacp),sizeof c->icon));}else a.name=tr("Untitled");free(c);}
std::string platLaunch(const App&a){
#ifdef KEION_SHELL
    if(!shell_.on)return tr("This is a preview, launching works in the HOME menu");
    if(a.hb){static struct{char nro[FS_MAX_PATH];char argv[512];u64 donor;}h;memset(&h,0,sizeof h);snprintf(h.nro,sizeof h.nro,"%s",a.path.c_str());snprintf(h.argv,sizeof h.argv,"\"%s\"",a.path.c_str());if(!smi(5,&h,sizeof h))return tr("The system did not accept the request");}else{u64 id=a.id;if(!(a.id==shell_.running?smi(3):smi(2,&id,8)))return tr("The system did not accept the request");}quitReq=true;return"";
#endif
    if(a.hb){LOG("nro %s",a.path.c_str());if(!envHasNextLoad())return tr("Homebrew can't be started from here");envSetNextLoad(a.path.c_str(),("\""+a.path+"\"").c_str());quitReq=true;return"";}AppletType t=appletGetAppletType();if(t!=AppletType_Application&&t!=AppletType_SystemApplication)return tr("Games launch if you open hbmenu through a game with R held");Result r=appletRequestLaunchApplication(a.id,NULL);LOG("launch %016lX: %x",a.id,r);if(R_FAILED(r)){char b[80];snprintf(b,80,tr("Did not start, code %04d-%04d"),2000+R_MODULE(r),R_DESCRIPTION(r));return b;}return"";}
// ---- system ----
void platSys(Sys&s){static bool used=false;if(!used&&upOn){used=true;upWait(3);s=upSys;return;}upWait(1);sysRead(s);}   // the first time we take what the service thread has prepared
static void sysRead(Sys&s){std::lock_guard<std::recursive_mutex> svL(svM);if(okLbl){lblGetCurrentBrightnessSetting(&s.bright);lblIsAutoBrightnessControlEnabled(&s.autob);}if(okAud)audctlGetSystemOutputMasterVolume(&s.vol);if(okPsm){u32 b=0;PsmChargerType c=PsmChargerType_Unconnected;psmGetBatteryChargePercentage(&b);psmGetChargerType(&c);s.battery=b;s.charging=c!=PsmChargerType_Unconnected;}s.handheld=appletGetOperationMode()==AppletOperationMode_Handheld;
    if(okNifm){nifmIsWirelessCommunicationEnabled(&s.wifi);NifmInternetConnectionType t;u32 k=0;NifmInternetConnectionStatus q;s.online=R_SUCCEEDED(nifmGetInternetConnectionStatus(&t,&k,&q))&&q==NifmInternetConnectionStatus_Connected;s.signal=s.online?(int)k:0;s.ssid="";s.ip="-";if(s.online){static NifmNetworkProfileData p;if(R_SUCCEEDED(nifmGetCurrentNetworkProfile(&p)))s.ssid=std::string(p.network_name,strnlen(p.network_name,sizeof p.network_name));u32 ip=0;if(R_SUCCEEDED(nifmGetCurrentIpAddress(&ip))){in_addr a;a.s_addr=ip;s.ip=inet_ntoa(a);}}}
    if(okSet){setsysGetNfcEnableFlag(&s.nfc);ColorSetId c;if(R_SUCCEEDED(setsysGetColorSetId(&c)))s.dark=c==ColorSetId_Dark;SetSysSleepSettings z;if(R_SUCCEEDED(setsysGetSleepSettings(&z)))s.autosleep=z.handheld_sleep_plan!=SetSysHandheldSleepPlan_Never;if(s.fw.empty()){SetSysFirmwareVersion f;if(R_SUCCEEDED(setsysGetFirmwareVersion(&f)))s.fw=f.display_version;}}if(okBtm)btmsysGetRadioOnOff(&s.bt);
    if(s.ams.empty()){s.ams="-";if(R_SUCCEEDED(splInitialize())){u64 v=0;if(R_SUCCEEDED(splGetConfig((SplConfigItem)65000,&v))){char b[24];snprintf(b,24,"%lu.%lu.%lu",v>>56&255,v>>48&255,v>>40&255);s.ams=b;}splExit();}}
    if(s.nick.empty()&&uidOk){AccountProfile p;AccountProfileBase b{};if(R_SUCCEEDED(accountGetProfile(&p,uid))){if(R_SUCCEEDED(accountProfileGet(&p,NULL,&b)))s.nick=std::string(b.nickname,strnlen(b.nickname,sizeof b.nickname));accountProfileClose(&p);}}
    if(okNs&&s.sdTotal==0){s64 a=0,b=0;const float G=1073741824.f;if(R_SUCCEEDED(nsGetFreeSpaceSize(NcmStorageId_SdCard,&a))&&R_SUCCEEDED(nsGetTotalSpaceSize(NcmStorageId_SdCard,&b))){s.sdFree=a/G;s.sdTotal=b/G;}if(R_SUCCEEDED(nsGetFreeSpaceSize(NcmStorageId_BuiltInUser,&a))&&R_SUCCEEDED(nsGetTotalSpaceSize(NcmStorageId_BuiltInUser,&b))){s.nandFree=a/G;s.nandTotal=b/G;}}}
/* The system remembers only the brightness from its quick menu, one set through lbl is lost on restart. So the card keeps a pair: our brightness and the system one it was set over. After power-on ours is restored if the system one has not changed since. Console storage is not touched */
static void brightRestore(){std::string s;float v=-1,b=-1,c=-1;if(!shell_.cold||!okLbl||!platStoreGet("bright",s)||sscanf(s.c_str(),"%f %f",&v,&b)!=2||v<0||v>1||R_FAILED(lblGetCurrentBrightnessSetting(&c)))return;bool same=std::fabs(b-c)<.004f;LOG("bright: kept %.2f over %.2f, system has %.2f",v,b,c);if(same&&std::fabs(v-c)>.004f){lblSetCurrentBrightnessSetting(v);lblApplyCurrentBrightnessSettingToBacklight();}}
void platBright(float v){LOG("bright -> %.2f",v);if(okLbl){float c=-1,ov=-1,ob=-1;std::string s;lblGetCurrentBrightnessSetting(&c);if(!platStoreGet("bright",s)||sscanf(s.c_str(),"%f %f",&ov,&ob)!=2||std::fabs(ov-c)>.004f)ob=c;char t[40];snprintf(t,40,"%.4f %.4f",v,ob);platStoreSet("bright",t);lblSetCurrentBrightnessSetting(v);lblApplyCurrentBrightnessSettingToBacklight();}}void platVol(float v){if(okAud)audctlSetSystemOutputMasterVolume(v);}
bool platToggle(Tog t,bool v){Result r=1;switch(t){case T_AUTOB:if(okLbl)r=v?lblEnableAutoBrightnessControl():lblDisableAutoBrightnessControl();break;case T_WIFI:if(okNifm)r=nifmSetWirelessCommunicationEnabled(v);break;case T_BT:if(okBtm)r=v?btmsysEnableRadio():btmsysDisableRadio();break;case T_NFC:if(okSet)r=setsysSetNfcEnableFlag(v);break;case T_DARK:if(okSet)r=setsysSetColorSetId(v?ColorSetId_Dark:ColorSetId_Light);break;case T_AUTOSLEEP:if(okSet){SetSysSleepSettings z;r=setsysGetSleepSettings(&z);static s32 old=SetSysHandheldSleepPlan_10Min;if(R_SUCCEEDED(r)){if(!v)old=z.handheld_sleep_plan;z.handheld_sleep_plan=v?old:SetSysHandheldSleepPlan_Never;r=setsysSetSleepSettings(&z);}}break;}LOG("toggle %d=%d: %x",t,v,r);return R_SUCCEEDED(r);}
static std::vector<CapsAlbumEntry> al;static std::mutex alM;
/* Every listing or full count walks the whole album on the card (0.2 s for 470 files), and meanwhile a stream to the TV has a gap. So the list is kept while the system's own counters, which take no card work, stand still; they are ready only after a full count (sysWatch makes it) */
static std::vector<u64> alNow(){std::vector<u64> v;for(int st:{1,0})for(int t=0;t<2;t++){CapsAlbumCache c={};if(R_FAILED(capsaGetAlbumCacheEx((CapsAlbumStorage)st,(CapsAlbumFileContents)t,&c)))return{};v.push_back(c.count);v.push_back(c.unk_x8);}return v;}
static std::vector<u64> alWas;
static void alList(){std::vector<u64> now=alNow();if(!now.empty()&&now==alWas){LOG("album: %zu, nothing new",al.size());return;}al.clear();alWas.clear();bool good=true;double t=platTime();
    for(int st:{1,0}){CapsAlbumStorage S_=(CapsAlbumStorage)st;u64 n=0,g=0;Result r=0;if(!now.empty()){int k=st==1?0:4;n=now[k]+now[k+2]+16;}else r=capsaGetAlbumFileCount(S_,&n);if(R_FAILED(r)||!n){LOG("album %d: %x, %lu",st,r,n);good=good&&R_SUCCEEDED(r);continue;}
        std::vector<CapsAlbumEntry> v(n);r=capsaGetAlbumFileList(S_,&g,v.data(),n);if(R_SUCCEEDED(r)&&!now.empty()&&g>=n&&R_SUCCEEDED(capsaGetAlbumFileCount(S_,&n))&&n>g){v.assign(n,{});r=capsaGetAlbumFileList(S_,&g,v.data(),n);}LOG("album %d: %x, %lu",st,r,g);if(R_FAILED(r)){good=false;continue;}v.resize(std::min<u64>(g,n));al.insert(al.end(),v.begin(),v.end());}
    if(good)alWas=now;LOG("album: read in %.0f ms",(platTime()-t)*1000);
    auto key=[](const CapsAlbumEntry&e){auto&d=e.file_id.datetime;return((((((u64)d.year*13+d.month)*32+d.day)*24+d.hour)*60+d.minute)*60+d.second)*128+d.id;};std::stable_sort(al.begin(),al.end(),[&](const CapsAlbumEntry&a,const CapsAlbumEntry&b){return key(a)>key(b);});}
void platShotsWarm(){std::lock_guard<std::mutex> l(alM);if(okCaps)alList();}
void platShots(std::vector<Shot>&o){o.clear();std::lock_guard<std::mutex> alL(alM);if(!okCaps){al.clear();return;}alList();
    for(auto&e:al){Shot s;auto&d=e.file_id.datetime;s.movie=e.file_id.content==CapsAlbumFileContents_Movie||e.file_id.content==CapsAlbumFileContents_ExtraMovie;s.app=e.file_id.application_id;s.size=e.size;s.y=d.year;s.mo=d.month;s.d=d.day;s.h=d.hour;s.mi=d.minute;s.st=e.file_id.storage;o.push_back(s);}}
bool platShot(int i,bool full,std::vector<uint8_t>&o,int&w,int&h){CapsAlbumFileId fid;{std::lock_guard<std::mutex> l(alM);if(i<0||i>=(int)al.size())return false;fid=al[i].file_id;}u64 a=0,b=0;std::vector<uint8_t> k(full?1280*720*4:0x40000);o.resize(full?1280*720*4:320*180*4);Result r=full?capsaLoadAlbumScreenShotImage(&a,&b,&fid,o.data(),o.size(),k.data(),k.size()):capsaLoadAlbumScreenShotThumbnailImage(&a,&b,&fid,o.data(),o.size(),k.data(),k.size());if(R_FAILED(r)||!a||!b){LOG("shot %d %d: %x",i,full,r);return false;}w=(int)a;h=(int)b;return true;}
bool platShotDelete(int i){if(i<0||i>=(int)al.size())return false;Busy bz("delete shot");{std::lock_guard<std::mutex> l(alM);alWas.clear();}Result r=capsaDeleteAlbumFile(&al[i].file_id);LOG("shot delete: %x",r);return R_SUCCEEDED(r);}bool platShotCopy(int i){if(i<0||i>=(int)al.size())return false;Busy bz("copy shot");{std::lock_guard<std::mutex> l(alM);alWas.clear();}Result r=capsaStorageCopyAlbumFile(&al[i].file_id,al[i].file_id.storage==CapsAlbumStorage_Sd?CapsAlbumStorage_Nand:CapsAlbumStorage_Sd);LOG("shot copy: %x",r);return R_SUCCEEDED(r);}
struct Mov{u64 s;s64 size,blk;std::vector<u8> b;};static const s64 MB_=0x40000;
void*platMovieOpen(int i,int64_t&sz){if(i<0||i>=(int)al.size())return nullptr;u64 s=0,n=0;Result r=capsaOpenAlbumMovieStream(&s,&al[i].file_id);if(R_SUCCEEDED(r))r=capsaGetAlbumMovieStreamSize(s,&n);LOG("movie open: %x, %lu",r,n);if(R_FAILED(r)||!n){if(s)capsaCloseAlbumMovieStream(s);return nullptr;}auto*m=new Mov{s,(s64)n,-1,{}};m->b.resize(MB_);sz=n;return m;}
int platMovieRead(void*p,int64_t off,uint8_t*o,int n){Mov*m=(Mov*)p;if(off>=m->size)return 0;s64 b=off/MB_*MB_;if(b!=m->blk){u64 a=0;Result r=capsaReadMovieDataFromAlbumMovieReadStream(m->s,b,m->b.data(),MB_,&a);if(R_FAILED(r)){LOG("movie read %lx: %x",b,r);return -1;}m->blk=b;}int k=(int)std::min<s64>(std::min<s64>(n,b+MB_-off),m->size-off);memcpy(o,&m->b[off-b],k);return k;}
void platMovieClose(void*p){Mov*m=(Mov*)p;capsaCloseAlbumMovieStream(m->s);delete m;}
void platFiles(const char*dir,const char*ex,int lvl,std::vector<std::string>&o){DIR*d=opendir(dir);if(!d)return;std::vector<std::string> sub;while(dirent*e=readdir(d)){std::string n=e->d_name;if(n[0]=='.')continue;std::string p=std::string(dir)+"/"+n;if(e->d_type==DT_DIR){if(lvl)sub.push_back(p);continue;}auto q=n.rfind('.');if(q==std::string::npos)continue;std::string x=n.substr(q)+".";for(char&c:x)c=tolower(c);if(strstr(ex,x.c_str()))o.push_back(p);}closedir(d);for(auto&p:sub)platFiles(p.c_str(),ex,lvl-1,o);std::sort(o.begin(),o.end());}
void platLog(const char*f,...){char b[1024];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);logLine(b);if(strncmp(b,"fps",3))trace(false,"%s",b);}
// sound: one thread feeds audout, music and effects are mixed in mediaPull
static Thread aT;static bool aOn=false;static std::atomic<bool> aStop{false};static const int AN=480,AB=4;
static void aLoop(void*){static AudioOutBuffer b[AB];static u8*mem=nullptr;mem=(u8*)memalign(0x1000,0x1000*AB);if(!mem)return;for(int i=0;i<AB;i++){b[i]={};b[i].buffer=mem+0x1000*i;b[i].buffer_size=0x1000;b[i].data_size=AN*4;mediaPull((s16*)b[i].buffer,AN);armDCacheFlush(b[i].buffer,0x1000);audoutAppendAudioOutBuffer(&b[i]);}
    while(!aStop){AudioOutBuffer*r=nullptr;u32 n=0;if(R_FAILED(audoutWaitPlayFinish(&r,&n,100000000ull))){svcSleepThread(5000000);continue;}   /* the thread has a higher priority than main: an error without a pause would take the whole core */
        while(r){mediaPull((s16*)r->buffer,AN);armDCacheFlush(r->buffer,0x1000);audoutAppendAudioOutBuffer(r);r=nullptr;n=0;if(R_FAILED(audoutGetReleasedAudioOutBuffer(&r,&n))||!n)break;}}}
static void audioInit(){if(R_FAILED(audoutInitialize())){LOG("audout failed");return;}if(R_FAILED(audoutStartAudioOut())){LOG("audout start failed");audoutExit();return;}aOn=R_SUCCEEDED(threadCreate(&aT,aLoop,NULL,NULL,0x8000,0x2B,-2))&&R_SUCCEEDED(threadStart(&aT));LOG("audout %d",aOn);}
static void audioExit(){if(!aOn)return;aStop=true;threadWaitForExit(&aT);threadClose(&aT);audoutStopAudioOut();audoutExit();aOn=false;}
void platAudio(bool){}int platAudioDelay(){return AN*(AB-1);}
/* An application may have one session with a named port and sm holds it. So for a command we release sm and connect to sys-tune */
struct TuneLink{std::lock_guard<std::recursive_mutex> svL{svM};bool ok=false;TuneLink(){STEP("sys-tune");smExit();for(int i=0;i<20&&!ok;i++){ok=R_SUCCEEDED(tuneInitialize());if(!ok)svcSleepThread(500000);}}~TuneLink(){if(ok)tuneExit();for(int i=0;i<2000&&R_FAILED(smInitialize());i++)svcSleepThread(500000);}};
static bool tuneAlive(){u64 pid=0;return R_SUCCEEDED(pmdmntGetProcessId(&pid,0x4200000000000000ull))&&pid;}
void platBg(Bg&b){b=Bg();if(!okTune)return;TuneLink L;if(!L.ok)return;b.ok=true;bool p=false;u32 n=0;static char f[FS_MAX_PATH];f[0]=0;TuneCurrentStats c{};tuneGetStatus(&p);tuneGetPlaylistSize(&n);b.playing=p;b.count=n;if(n&&R_SUCCEEDED(tuneGetCurrentQueueItem(f,sizeof f,&c))){b.path=f;if(c.sample_rate){b.pos=c.current_frame/(float)c.sample_rate;b.dur=c.total_frames/(float)c.sample_rate;}}}
static void sysMem(const char*w){for(int k=1;k<3;k++){u64 t=0,u=0;if(R_SUCCEEDED(svcGetSystemInfo(&t,0,INVALID_HANDLE,k))&&R_SUCCEEDED(svcGetSystemInfo(&u,1,INVALID_HANDLE,k)))LOG("mem %s pool %d: %lu of %lu KB free",w,k,(t-u)/1024,t/1024);}}
// sys-tune is on the card without autostart, to keep the console's boot safe: we start it ourselves
bool platBgStart(){static std::mutex bm;std::lock_guard<std::mutex> bl(bm);if(okTune)return true;std::lock_guard<std::recursive_mutex> svL(svM);if(!tuneAlive()){struct stat q;if(stat("sdmc:/atmosphere/contents/4200000000000000/exefs.nsp",&q)){LOG("sys-tune: no file");return false;}
    sysMem("before tune");Result r=pmshellInitialize();if(R_FAILED(r)){LOG("pmshell: %x",r);return false;}NcmProgramLocation l{};l.program_id=0x4200000000000000ull;l.storageID=NcmStorageId_None;u64 pid=0;r=pmshellLaunchProgram(0,&l,&pid);pmshellExit();LOG("sys-tune start: %x pid %lu",r,pid);if(R_FAILED(r))return false;}
    for(int i=0;i<20&&!okTune;i++){if(i)svcSleepThread(50000000ull);TuneLink L;okTune=L.ok;if(L.ok)tuneSetVolume(.8f);}LOG("sys-tune %d",(int)okTune);return okTune;}
void platBgPlay(const std::vector<std::string>&v,int k){if(!okTune)return;TuneLink L;if(!L.ok)return;tuneClearQueue();int n=0,sel=0;for(size_t i=0;i<v.size();i++){Result r=tuneEnqueue(v[i].c_str()+(v[i].rfind("sdmc:",0)==0?5:0),TuneEnqueueType_Back);if(R_SUCCEEDED(r)){if((int)i<k)sel++;n++;}else LOG("tune %s: %x",v[i].c_str(),r);}tuneSetRepeatMode(TuneRepeatMode_All);if(n){tuneSelect(sel);tunePlay();}LOG("tune queue %d",n);}
void platBgCmd(int c){if(!okTune)return;TuneLink L;if(!L.ok)return;if(c==0){bool p=false;tuneGetStatus(&p);p?tunePause():tunePlay();}else if(c==1)tuneNext();else if(c==2)tunePrev();else{tunePause();tuneClearQueue();}}
#ifdef KEION_DEV
#include "dev.inc"
#endif
void platRumble(){}   // the Lite has no vibration motor
void platCmd(Cmd c){
#ifdef KEION_SHELL
    static const u32 M[]={3,4,19,8,10,9,7,13};if(!shell_.on||!smi(M[c]))return;if(c==C_CLOSE)shell_.running=0;else if(c!=C_SLEEP)quitReq=true;
#else
    LOG("cmd %d",(int)c);
#endif
}
void platControllers(){
#ifdef KEION_SHELL
    if(smi(12))quitReq=true;return;
#endif
    HidLaControllerSupportArg a;hidLaCreateControllerSupportArg(&a);a.hdr.player_count_min=0;a.hdr.player_count_max=4;a.hdr.enable_single_mode=0;Result r=hidLaShowControllerSupport(NULL,&a);LOG("controllers %x",r);}
void platPower(int k){LOG("power %d",k);bgDrain();if(k==5){struct stat q;bool on=!stat(QL,&q);int e=on?rename(QL,QO):rename(QO,QL);fsdevCommitDevice("sdmc");LOG("home menu %s: %d",on?"stock":"room",e);if(e)return;k=0;}
#ifdef KEION_SHELL
    if(shell_.on&&k<2){if(smi(k?21:20))quitReq=true;return;}
#endif
    if(k==2||!okSpsm){quitReq=true;return;}bgDrain();if(logFile){fclose(logFile);logFile=nullptr;}spsmShutdown(k==0);}
void platScreen(bool on){if(okLbl){if(on)lblSwitchBacklightOn(300000000);else lblSwitchBacklightOff(300000000);}}
static std::map<std::string,std::string> stP;static std::mutex stM;   /* settings not written yet: a knob changes them several times a second */
bool platStoreGet(const char*k,std::string&v){{std::lock_guard<std::mutex> l(stM);auto i=stP.find(k);if(i!=stP.end()){v=i->second;return true;}}FILE*f=fopen((std::string(DIR_"/")+k+".txt").c_str(),"r");if(!f)return false;char b[4096];size_t n=fread(b,1,sizeof b-1,f);b[n]=0;fclose(f);v=b;return true;}
static void stPut(const std::string&k,const std::string&v){FILE*f=fopen((std::string(DIR_"/")+k+".txt").c_str(),"w");if(f){fputs(v.c_str(),f);fclose(f);}}
void platStoreSet(const char*k,const std::string&v){if(!bgLive){stPut(k,v);return;}std::string K=k;{std::lock_guard<std::mutex> l(stM);bool q=stP.count(K);stP[K]=v;if(q)return;}bgRun([K]{std::string v;{std::lock_guard<std::mutex> l(stM);v=stP[K];}while(true){stPut(K,v);std::lock_guard<std::mutex> l(stM);if(stP[K]==v){stP.erase(K);return;}v=stP[K];}});}

/* who is selected and as whom to start */
void platUser(uint64_t*id,bool set){if(set){uid.uid[0]=id[0];uid.uid[1]=id[1];uidOk=true;
#ifdef KEION_SHELL
    smi(1,&uid,sizeof uid);
#endif
    }else{id[0]=uidOk?uid.uid[0]:0;id[1]=uidOk?uid.uid[1]:0;}}
#ifndef KEION_SHELL
double platWoke(){return 0;}
#endif
/* ---- play history ---- The system log (pdm) is circular and forgets old entries, so finished sessions are collected in history.bin: 24 bytes each with its own checksum. A broken write damages only the tail, which is dropped. Time in the file is UTC, idx: number of the closing event in the log */
struct HRec{u64 app;u32 start,secs,idx,crc;};static_assert(sizeof(HRec)==24,"hrec");static std::mutex hM;static std::vector<HRec> hV;static bool hGot=false;static s32 hNext=0;static const char*HF="/switch/keion-room/history.bin";
static u32 hCrc(const HRec&r){return crc32Calculate(&r,20);}
static bool hWrite(const HRec*r,size_t n,bool all){FsFileSystem f;if(!n&&!all)return true;if(R_FAILED(fsOpenSdCardFileSystem(&f)))return false;char p[FS_MAX_PATH]={},q[FS_MAX_PATH]={};snprintf(p,sizeof p,"%s%s",HF,all?".new":"");snprintf(q,sizeof q,"%s",HF);if(all)fsFsDeleteFile(&f,p);fsFsCreateFile(&f,p,0,0);FsFile h;Result rc=fsFsOpenFile(&f,p,FsOpenMode_Write|FsOpenMode_Append,&h);
    if(R_SUCCEEDED(rc)){s64 z=0;rc=fsFileGetSize(&h,&z);if(R_SUCCEEDED(rc)&&n)rc=fsFileWrite(&h,z,r,n*sizeof(HRec),FsWriteOption_Flush);fsFileClose(&h);if(all&&R_SUCCEEDED(rc)){fsFsDeleteFile(&f,q);rc=fsFsRenameFile(&f,p,q);}}fsFsClose(&f);if(R_FAILED(rc))LOG("history write: %x",rc);return R_SUCCEEDED(rc);}
static void hLoad(){hGot=true;hV.clear();std::vector<u8> b;for(const char*e:{"",".new"}){FILE*f=fopen((std::string("sdmc:")+HF+e).c_str(),"rb");if(!f)continue;u8 t[2400];size_t n;while((n=fread(t,1,sizeof t,f))>0)b.insert(b.end(),t,t+n);fclose(f);break;}   /* only .new exists: power was lost between deleting and renaming */
    size_t n=b.size()/sizeof(HRec);for(size_t i=0;i<n;i++){HRec r;memcpy(&r,&b[i*sizeof r],sizeof r);if(r.crc!=hCrc(r))break;hV.push_back(r);}if(hV.size()*sizeof(HRec)!=b.size()){LOG("history: damaged tail, kept %zu of %zu",hV.size(),n);hWrite(hV.data(),hV.size(),true);}hNext=hV.empty()?0:(s32)hV.back().idx+1;}
static void hScan(){s32 tot=0,a=0,z=0;Result rc;{std::lock_guard<std::recursive_mutex> l(svM);rc=pdmqryGetAvailablePlayEventRange(&tot,&a,&z);}if(R_FAILED(rc)||tot<=0){LOG("history: range %x, %d",rc,tot);return;}
    u32 last=0;for(auto&r:hV)last=std::max(last,r.start+r.secs);if(hNext>z+1){LOG("history: log was reset (%d > %d)",hNext,z);hNext=a;}else last=0;s32 at=std::max(hNext,a);size_t was=hV.size();int seen=0;
    u64 app=0;s32 sI=0;PdmPlayEvent s{},pr{};std::vector<PdmPlayEvent> e(128);auto close=[&](const PdmPlayEvent&q,s32 idx){if(!app)return;s64 d=(s64)(q.timestamp_steady-s.timestamp_steady);if(d<0)d=(s64)(q.timestamp_user-s.timestamp_user);if(d>=5&&d<172800&&s.timestamp_user>1400000000ull&&s.timestamp_user>=last){HRec r{app,(u32)s.timestamp_user,(u32)d,(u32)idx,0};r.crc=hCrc(r);hV.push_back(r);}app=0;};
    while(at<=z&&!upEnd){s32 n=0;{std::lock_guard<std::recursive_mutex> l(svM);rc=pdmqryQueryPlayEvent(at,e.data(),(s32)e.size(),&n);}if(R_FAILED(rc)||n<=0){if(R_FAILED(rc))LOG("history: read %x at %d",rc,at);break;}
        for(int i=0;i<n;i++){const PdmPlayEvent&q=e[i];s32 idx=at+i;if(q.play_event_type==PdmPlayEventType_Applet){auto&p=q.event_data.applet;if(p.applet_id!=AppletId_application)continue;u64 id=(u64)p.program_id[0]<<32|p.program_id[1];/* a start while a session is open: the game crashed or power was lost, the end is unknown, take the last thing the log managed to write */if(p.event_type==PdmAppletEventType_Launch)close(pr,idx);else if(p.event_type==PdmAppletEventType_InFocus){if(app!=id){close(q,idx);app=id;s=q;sI=idx;}}else if(app==id)close(q,idx);}
            pr=q;}
        at+=n;seen+=n;svcSleepThread(2000000);}
    hNext=app?sI:at;if(hV.size()>was)hWrite(&hV[was],hV.size()-was,false);LOG("history: events %d..%d, read %d, new %zu, all %zu",a,z,seen,hV.size()-was,hV.size());}
void platHistory(std::vector<PlaySpan>&o){o.clear();std::lock_guard<std::mutex> l(hM);if(upOn)upWait(1);if(!hGot)hLoad();if(okPdm&&!upEnd)hScan();s64 tz=0;
#ifdef KEION_SHELL
    if(!ownClock())tz=clkTz;   /* platNow is local time then */
#endif
    for(auto&r:hV){if(!o.empty()&&o.back().app==r.app){auto&b=o.back();s64 g=(s64)r.start+tz-(s64)(b.start+b.secs);if(g>=-5&&g<120){b.secs=(int)((s64)r.start+tz+r.secs-(s64)b.start);continue;}}PlaySpan s;s.app=r.app;s.start=(u64)((s64)r.start+tz);s.secs=(int)r.secs;o.push_back(s);}   /* looked into the menu for a minute: it is the same session */
    std::stable_sort(o.begin(),o.end(),[](const PlaySpan&a,const PlaySpan&b){return a.start<b.start;});}
// ---- browser and keyboard ----
/* On 22.5.0 the applet opens (also with a suspended game) but asks for a system update instead of the page: since 17.0 it asks Nintendo's servers for the minimum version. The Update button in that window is dangerous for the firmware, so we refuse at once. The file web.txt with a one brings the attempt back */
static int webKind=0;static u32 webFlags=1|2|4|8|16|32|64|128;static bool webTry=false;
std::string platWeb(const std::string&u0){std::string u=u0;while(!u.empty()&&(u.back()==' '||u.back()=='\n'))u.pop_back();while(!u.empty()&&u[0]==' ')u.erase(0,1);if(u.empty())return tr("The address is empty");if(u.find("://")==std::string::npos)u="https://"+u;if(u.rfind("http://",0)&&u.rfind("https://",0))return tr("Only http and https addresses open");if(u.size()>1000)return tr("The address is too long");
#ifdef KEION_SHELL
    if(!shell_.on)return tr("The browser works when the room is the HOME menu");if(!webTry){std::string v;if(!platStoreGet("web",v)||v[0]!='1')return tr("The system browser won't open pages until the console is updated");}if(!dmnVer)return tr("The browser appears after a console restart");
    {NifmInternetConnectionType t;u32 k=0;NifmInternetConnectionStatus q;if(okNifm&&(R_FAILED(nifmGetInternetConnectionStatus(&t,&k,&q))||q!=NifmInternetConnectionStatus_Connected))return tr("No internet. Connect to a network and try again");}
    static struct{u32 kind,flags;char url[0x400];}w;memset(&w,0,sizeof w);w.kind=webKind;w.flags=webFlags;snprintf(w.url,sizeof w.url,"%s",u.c_str());if(!smi(100,&w,sizeof w))return tr("The system did not accept the request");quitReq=true;return"";
#else
    return tr("The browser works when the room is the HOME menu");
#endif
}
/* the same as swkbdShow from libnx but with our own waiting: HOME and sleep reach the room while typing */
std::string platKeyboard(const std::string&title,const std::string&init,bool&ok,int maxLen){ok=false;Busy bz("keyboard");glFinish();SwkbdConfig c;Result rc=swkbdCreate(&c,0);if(R_FAILED(rc)){LOG("keyboard: create %x",rc);return init;}swkbdConfigMakePresetDefault(&c);swkbdConfigSetType(&c,SwkbdType_Normal);swkbdConfigSetReturnButtonFlag(&c,0);swkbdConfigSetStringLenMax(&c,std::clamp(maxLen,1,500));swkbdConfigSetTextDrawType(&c,maxLen<=32?SwkbdTextDrawType_Line:SwkbdTextDrawType_Box);swkbdConfigSetHeaderText(&c,title.c_str());swkbdConfigSetGuideText(&c,title.c_str());swkbdConfigSetInitialText(&c,init.c_str());
    std::string out=init;AppletHolder h;AppletStorage wb{};rc=appletCreateLibraryApplet(&h,AppletId_LibraryAppletSwkbd,LibAppletMode_AllForeground);if(R_FAILED(rc)){LOG("keyboard: applet %x",rc);swkbdClose(&c);return init;}
    LibAppletArgs la;libappletArgsCreate(&la,c.version);rc=libappletArgsPush(&la,&h);static SwkbdArgVB a;memset(&a,0,sizeof a);memcpy(&a.arg,&c.arg.arg.arg,sizeof a.arg);memcpy(a.textGrouping,c.arg.textGrouping,sizeof a.textGrouping);if(R_SUCCEEDED(rc))rc=c.version>=0x6000B?libappletPushInData(&h,&a,sizeof a):libappletPushInData(&h,&c.arg,sizeof c.arg);if(R_SUCCEEDED(rc))rc=appletCreateTransferMemoryStorage(&wb,c.workbuf,c.workbuf_size,true);if(R_SUCCEEDED(rc))rc=appletHolderPushInData(&h,&wb);if(R_SUCCEEDED(rc))rc=appletHolderStart(&h);
    bool began=R_SUCCEEDED(rc),asked=false;while(began&&!appletHolderCheckFinished(&h)){bool stop=false;
#ifdef KEION_SHELL
        beat++;shellPoll();stop=homeReq;
#endif
        if(!appletMainLoop())stop=quitReq=true;if(stop&&!asked){asked=true;appletHolderRequestExitOrTerminate(&h,2000000000ull);}svcSleepThread(8000000);}
    u32 res=99;LibAppletExitReason why=LibAppletExitReason_Unexpected;if(began){appletHolderJoin(&h);why=appletHolderGetExitReason(&h);AppletStorage o;if(why==LibAppletExitReason_Normal&&R_SUCCEEDED(appletHolderPopOutData(&h,&o))){static u16 t[0x3EB];static char u[0xBC0];memset(t,0,sizeof t);s64 z=0;appletStorageGetSize(&o,&z);if(R_SUCCEEDED(appletStorageRead(&o,0,&res,4))&&!res&&z>4&&R_SUCCEEDED(appletStorageRead(&o,4,t,std::min<s64>(z-4,0x7D4)))){ssize_t n=utf16_to_utf8((u8*)u,t,sizeof u-1);if(n>=0){out.assign(u,n);ok=true;}}appletStorageClose(&o);}}
    LOG("keyboard: %x, exit %d, result %u, %s",rc,(int)why,res,ok?"text":"no text");appletHolderClose(&h);appletStorageCloseTmem(&wb);swkbdClose(&c);padUpdate(&pad);was=true;rep=0;return out;}

#ifdef KEION_DEV
void devWeb(int k,u32 f,const char*u){webKind=k;webFlags=f;webTry=true;std::string r=platWeb(u);devLog("web %d %u: [%s]",k,f,r.c_str());}
#endif

std::string platSysLang(){std::string r="en";u64 c=0;if(R_SUCCEEDED(setInitialize())){if(R_SUCCEEDED(setGetSystemLanguage(&c))){char b[9]={};memcpy(b,&c,8);if(b[0])r=b;}setExit();}return r;}
