// Console services for the synthesizer, the mail and the cards. All of it is slow: call only from the background thread (sysui.inc).
#pragma once
#include "plat.h"
struct SNet{uint8_t id[16]={};std::string name,ssid;int level=-1;bool cur=false,known=false,lock=true;uint8_t auth=0,enc=0;};   // level 0..3, -1 not visible
struct SBt{std::string name;uint8_t addr[6]={};bool on=false,paired=false;};
struct SPad{int no=0;std::string kind;int bat=-1,bat2=-1;bool chg=false,own=false;};   // no 0..7 player, 32 the console itself; bat 0..4
struct SUser{uint64_t id[2]={};std::string name;bool cur=false;int minutes=0;};
struct STask{uint64_t app=0;int64_t got=0,all=0;int st=0;bool patch=false;uint32_t rc=0;};   // st: 0 running, 1 paused, 2 no space, 3 failed, 4 done
struct SSize{uint64_t app=0,sd=0,nand=0,saves=0;};
struct SSave{uint64_t user[2]={};std::string name;uint64_t size=0;int kind=0;};   // kind: 0 user, 1 shared, 2 other
enum SGroup{G_SCREEN,G_NET,G_SOUND,G_SLEEP,G_STORE,G_TIME,G_PADS,G_USERS,G_TASKS,G_ABOUT,G_NUM};
struct SInfo{bool ok=false;
    bool lite=true,stylus=false,pct=true;int tvRes=0,tvRgb=0,tvUnder=0;                                        // G_SCREEN
    bool wlan=true,scanning=false;std::vector<SNet> saved,near_;std::string mask,gate,dns;                     // G_NET
    std::vector<SBt> bt;bool seek=false,busy=false,mute=true,loud=false;int out=0;                             // G_SOUND  out: 0 speaker 1 headphones 2 TV 3 Bluetooth
    int hand=3,dock=0,pctBat=0,charger=0;bool media=false,ac=false;float temp=0,volt=0,health=0;               // G_SLEEP
    std::vector<SSize> big;uint64_t sdFree=0,sdAll=0,nandFree=0,nandAll=0;                                     // G_STORE
    bool autoTime=true;std::string zone;                                                                       // G_TIME
    std::vector<SPad> pads;float vib=1;bool pairing=false;int paired=0;                                        // G_PADS
    std::vector<SUser> users;                                                                                  // G_USERS
    std::vector<STask> tasks;bool autoGames=true;                                                              // G_TASKS
    std::string name,model,serial,fw,lang;int region=0;bool autoSys=true,report=false;std::vector<std::string> langs;};   // G_ABOUT
void sysGet(SGroup,SInfo&);
// empty = it worked, otherwise the reason in words
enum SOp{O_STYLUS,O_PCT,O_TVRES,O_TVRGB,O_FLIGHT,O_SCAN,O_NETGO,O_NETDROP,O_NETNEW,O_BTSEEK,O_BTON,O_BTOFF,O_BTDROP,O_MUTE,O_LOUD,O_HAND,O_DOCK,O_MEDIA,O_AC,O_AUTOTIME,O_ZONE,O_TIME,O_VIB,O_PAIR,O_FIND,O_NAME,O_AUTOSYS,O_AUTOGAMES,O_REPORT,O_LANG,O_REGION,O_USERNAME,O_TASKSTOP,O_TASKGO};
std::string sysDo(SOp,int64_t v=0,const std::string&s="",const std::string&s2="",const uint8_t*id=nullptr);
void sysZones(std::vector<std::string>&);bool sysAvatar(const uint64_t*user,std::vector<uint8_t>&jpg);void sysSaves(uint64_t app,std::vector<SSave>&);
struct SGame{std::string ver;uint64_t base=0,patch=0,dlc=0,sd=0,nand=0;int dlcN=0;bool movSd=false,movNand=false,here=true;uint32_t latest=0;};void sysGame(uint64_t app,SGame&);
// long jobs with a game, one at a time: 0 integrity check, 1 to the card, 2 to the console, 3 ask for an update, 4 download the update, 5 archive (saves stay)
struct SJob{int kind=-1;uint64_t app=0;bool on=false,done=false;float k=0;std::string err,text;};bool sysJobStart(int kind,uint64_t app);void sysJob(SJob&);void sysJobStop();
// watcher: everything the mail writes about. Cheap, once in a few seconds
struct SWatch{bool ok=false,online=false,wifi=true,charging=false;int battery=100,shots=-1,apps=0;uint64_t sdFree=~0ull,nandFree=~0ull;std::string ssid;std::vector<SPad> pads;std::vector<STask> tasks;std::vector<std::string> bt;};void sysWatch(SWatch&);
bool sysWantsUser(uint64_t app);   // the game asks for a profile when it starts
void sysPlatExit();
int sysSkin(bool want);   // recolored Nintendo windows: -1 none, 0 off, 1 on. Turns on only if the firmware is the one the files were made from
// answered by plat_switch.cpp / plat_mac.cpp
void platUser(uint64_t*id,bool set);   // who is selected now; set: change (the daemon learns too, the game starts as that user)
double platWoke();                     // when the console woke up with the room open, by platTime; 0 = never slept
