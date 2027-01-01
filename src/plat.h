// Thin layer between the room and the console: plat_switch.cpp on the Switch, plat_mac.cpp on a computer.
#pragma once
#include "lang.h"
#include <ctime>
#include <string>
#include <vector>
#include <cstdint>
#ifdef __SWITCH__
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#else
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#endif
enum Btn:uint32_t{B_LEFT=1,B_RIGHT=2,B_UP=4,B_DOWN=8,B_A=16,B_B=32,B_X=64,B_Y=128,B_L=256,B_R=512,B_ZL=1024,B_ZR=2048,B_PLUS=4096,B_MINUS=8192};
enum Snd{S_FOCUS,S_OK,S_BACK,S_ZONE,S_GAME,S_EDGE,S_OPEN,S_TOGGLE,S_KNOB,S_STEP,S_POP,S_GROW,S_CRASH,S_SHRINK,S_SHUTTER,S_TAPE,S_HOME,S_NUM};
struct App{uint64_t id=0;std::string name,path;bool hb=false;int minutes=0;uint64_t last=0;std::vector<uint8_t> icon;GLuint tex=0;bool loaded=false;};
struct Input{uint32_t down=0,held=0;float rx=0,ry=0;float gx=0,gy=0;bool tap=false,home=false;float tx=0,ty=0;int tn=0;struct{int id;float x,y;}t[10];};   // t: fingers on the screen; g*: tilt of the console
struct Sys{float bright=.6f,vol=.5f;bool autob=true,wifi=true,bt=true,nfc=true,dark=false,autosleep=true,online=false;int battery=78,signal=0;bool charging=false;
    std::string ssid,ip,fw,ams,nick,serialless;float sdFree=0,sdTotal=0,nandFree=0,nandTotal=0;bool handheld=true;};
enum Tog{T_AUTOB,T_WIFI,T_BT,T_NFC,T_DARK,T_AUTOSLEEP};
bool platInit();bool platVideo();void platExit();   // platInit: card and the daemon's message; platform services start in the background; platVideo: screen and GL
bool platFrame(Input&);void platSwap();double platTime();void platEarly(bool on);void platTilt(float,float);   // presses made while loading; reset the tilt
time_t platNow();
std::string platRes(const std::string&);                 // path to a file inside romfs
struct AppInfo{uint64_t sd=0,nand=0,base=0,patch=0,dlc=0;std::string ver,author;int launches=0;};void platAppInfo(const App&,AppInfo&);std::string platAppDelete(const App&);   // empty = deleted
void platApps(std::vector<App>&);void platLoadApp(App&);  // the list at once, icon and name one by one
void platSys(Sys&);void platBright(float);void platVol(float);bool platToggle(Tog,bool);
struct Shot{bool movie=false;uint64_t app=0,size=0;int y=0,mo=0,d=0,h=0,mi=0,st=0;std::string path;};   // st: 0 console, 1 card; path: own video
void platShots(std::vector<Shot>&);void platShotsWarm();bool platShot(int i,bool full,std::vector<uint8_t>&rgba,int&w,int&h);bool platShotDelete(int i);bool platShotCopy(int i);
void*platMovieOpen(int i,int64_t&size);int platMovieRead(void*,int64_t off,uint8_t*,int n);void platMovieClose(void*);
void platFiles(const char*dir,const char*exts,int depth,std::vector<std::string>&out);void platAudio(bool);int platAudioDelay();void platLog(const char*,...);
// background music (sys-tune): plays during games too
struct Bg{bool ok=false,playing=false;std::string path;float pos=0,dur=0;int count=0;};void platBg(Bg&);bool platBgStart();void platBgPlay(const std::vector<std::string>&,int first);void platBgCmd(int c);   // 0 pause/play, 1 next, 2 previous, 3 stop
void platSound(Snd);bool platSoundReady();void platRumble();
std::string platLaunch(const App&);                      // empty = left for the game, otherwise the reason
// HOME menu mode: the room is opened by the sSystem daemon, the room sends it commands and closes
struct Shell{bool on=false,cold=true,lock=false;uint64_t running=0;bool canHome=false;int back=0,backSecs=0;uint64_t backApp=0;uint32_t backRc=0;};Shell&platShell();
/* Shell.back: where we came back from (told by the daemon). BK_GAME: HOME from game backApp, it is suspended, played for backSecs; BK_EXIT: the game closed by itself; BK_NOLAUNCH, BK_NORESUME: did not start, code backRc */
enum Back{BK_BOOT,BK_GAME,BK_EXIT,BK_NOLAUNCH,BK_NORESUME,BK_WEB,BK_APPLET,BK_HB,BK_CRASH,BK_RESTART};
enum Cmd{C_RESUME,C_CLOSE,C_SLEEP,C_NET,C_MII,C_USER,C_ALBUM,C_HBMENU};void platCmd(Cmd);
void platControllers();void platPower(int);   // 0 restart, 1 power off, 2 exit, 5 change the HOME menu and restart
void platLock(bool);        // while held, the background thread does not touch sm and the services
void platInterval(int n);   // 1: 60 frames, 2: 30
void platScreen(bool on);void platWorker(int i);void platBoost(bool);std::string platData(const char*file);double platUptime();double platBorn();   // platBorn: process start on the platTime clock

bool platStoreGet(const char*,std::string&);void platStoreSet(const char*,const std::string&);
// what was played and when: the system log (pdm) plus our own, oldest first. Slow, call in the background
struct PlaySpan{uint64_t app=0,start=0;int secs=0;};void platHistory(std::vector<PlaySpan>&);   // start: seconds by platNow
std::string platWeb(const std::string&url);   // open a page in the system browser; empty = leaving (call leave() first, as for the network window), otherwise the reason in words
std::string platKeyboard(const std::string&title,const std::string&init,bool&ok,int maxLen=32);   // system keyboard: up to 32 characters one line with a title, more (addresses) a big field whose title shows while it is empty. Frames stop while it is open, music plays. ok=false: cancelled, HOME or did not open

void platUser(uint64_t*id,bool set);double platWoke();   // selected user (two words of the uid); platTime of the last wake-up, 0 = never slept
