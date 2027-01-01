#include "gfx.h"
#include <functional>
#include <array>
#include <thread>
#include <mutex>
#include <atomic>
#include <deque>
#include "life.h"
#include "media.h"
#include "ser.h"
#include "touch.h"
#include "ui.h"
#include "bus.h"
#include "things.h"
#include <deque>
#include <strings.h>
#include <ctime>
#include <cstdlib>
using std::string;static const float PI=3.14159265f;
struct Cam{V3 p,t;float f;};
enum{Z_STAGE,Z_TABLE,Z_CUP,Z_SOFA,Z_DOOR,Z_BOARD,Z_N};
struct Item{int oid;const char*name,*hint;V3 c;Cam cam;};
struct Zone{const char*name;Cam cam;std::vector<Item> it;};
static std::vector<Zone> Z={
{"Stage",{{-1.75f,-1.0f,1.5f},{-2.35f,2.4f,.88f},47},{{15,"Window","Time of day",{-4.3f,2.3f,2.1f},{{-2.55f,1.75f,1.72f},{-4.6f,2.35f,1.75f},50}},{6,"Yui's guitar","Play",{-3.55f,1.0f,1.25f},{{-2.9f,-.05f,.85f},{-3.42f,1.0f,.5f},38}},{4,"Drums","Play and concerts",{-3.05f,2.7f,1.35f},{{-3.02f,1.55f,.62f},{-3.05f,2.7f,.33f},40}},{2,"Synthesizer","All settings",{-1.95f,1.5f,1.16f},{{-1.96f,1.3f,1.21f},{-1.96f,1.585f,.93f},36}},{7,"Mio's bass","Play",{-1.12f,3.1f,1.25f},{{-.75f,1.95f,.85f},{-1.0f,3.15f,.5f},38}}}},
{"Tea table",{{.6f,-1.28f,1.44f},{.6f,.95f,1.11f},45},{}},
{"Cupboard",{{3.16f,1.52f,1.17f},{3.30f,3.5f,.83f},42.5f},{}},
{"Sofa corner",{{1.38f,.55f,1.57f},{4.2f,1.20f,1.13f},47},{{9,"Stereo","Music",{3.95f,2.82f,1.12f},{{2.95f,2.62f,1.05f},{4.03f,2.70f,.76f},36}},{10,"Aquarium","Feed Ton-chan",{3.9f,1.65f,1.6f},{{3.05f,1.65f,1.2f},{3.98f,1.65f,1.14f},40}},{11,"Photos","Album",{4.4f,.42f,2.2f},{{2.75f,.42f,1.7f},{4.45f,.42f,1.7f},40}}}},
{"Door",{{1.25f,-1.95f,1.5f},{4.4f,-1.80f,1.22f},45},{{14,"Whiteboard","Stats and notes",{3.9f,-.9f,1.80f},{{2.56f,-1.06f,1.32f},{3.90f,-.90f,1.31f},38}},{8,"Door","Power and exit",{4.4f,-2.87f,2.0f},{{3.35f,-2.87f,1.4f},{4.5f,-2.87f,1.36f},38}}}},
{"Blackboard",{{-.35f,.35f,1.8f},{-.35f,4,1.93f},40},{}}};
enum Scr{SC_ROOM,SC_VST,SC_DRUM,SC_RADIO,SC_ALBUM,SC_TANK,SC_DOOR,SC_MENU,SC_LAUNCH,SC_LIVE,SC_WHITE,SC_STR,SC_KIT,SC_WIN,SC_DARK,SC_SHOT};
static int lHard=0;static void liveStart(int,int);static int zone=Z_TABLE,sel[Z_N]={3,0,0,1,1,0};static Scr scr=SC_ROOM;static double scrT=0,now=0;static float dt=0;
static Cam cA,cB,cN;static double camT=-9;static float camD=1,camS=1;
static void fly(Cam c,float d=0){cA=cN;cB=c;camT=now;V3 v=c.p-cN.p;float l=std::sqrt(dot(v,v));camD=d>0?d:std::min(.60f,.34f+l*.07f);camS=(c.t.x-c.p.x)*(cN.t.y-cN.p.y)-(c.t.y-c.p.y)*(cN.t.x-cN.p.x)>0?1:-1;if(l<.6f)camS=0;}
static void setS(Scr s){scr=s;scrT=now;}static float st(){return(float)(now-scrT)*(scr==SC_LAUNCH?1.f:1.6f);}   // screens open together with a short camera move
static float gyroK=1;static const char*GY[]={"off","light","normal","strong"};static int gyroI(){return gyroK<.1f?0:gyroK<.7f?1:gyroK<1.3f?2:3;}
static std::vector<App> apps;static std::vector<int> games,hb,list;static int cur=0,hcur=0,tag=0;static float scroll=0,hscroll=0;static std::map<uint64_t,bool> favs;
static Sys sy;static double sysT=-99,boardT=0;static string bT1,bT2;static float tod=0,todSet=-1;static string toast;static double toastT=-9;
// a background thread asks for the console state: a dozen services in a row on the main thread costs frames. An answer started before a setting changed is thrown away
static std::mutex syM;static Sys syN;static int syGen=0,syG=0,frameIv=1;static bool syBusy=false,syGot=false;
static void sysAsk(){if(syBusy)return;syBusy=true;Sys s=sy;int g=syGen;bgRun([s,g]()mutable{platSys(s);std::lock_guard<std::mutex> l(syM);syN=s;syG=g;syGot=true;});}
static bool sysTake(){if(!syBusy)return false;std::lock_guard<std::mutex> l(syM);if(!syGot)return false;syGot=syBusy=false;if(syG!=syGen){sysT=-99;return false;}sy=syN;return true;}
#define platVol(v) (syGen++,platVol(v))
#define platBright(v) (syGen++,platBright(v))
#define platToggle(t,v) (syGen++,platToggle(t,v))
static Tex tVst,tKnob,tTur,tTurF,tFork,tSky[3],tPlate;struct Sw{const char*f;float w;bool own;float bx,by;Tex t;};
static Sw sw[]={{"straw",.262f,1,.36f,.4f,{}},{"choc",.158f,0,.2f,.5f,{}},{"mont",.122f,0,.2f,.34f,{}},{"purin",.146f,0,.14f,.26f,{}},{"roll",.168f,0,.18f,.34f,{}},{"tart",.166f,0,.12f,.34f,{}},{"cheese2",.25f,1,.44f,.46f,{}},{"mac",.258f,1,.4f,.4f,{}},{"cake1",.182f,0,.12f,.4f,{}},{"cake2",.174f,0,.12f,.3f,{}}};
static float hiA[16]={},hop[16]={};static int vf=2,page=0;static float knobV[2]={.6f,.5f};static float led[12]={};static int menuI=0;static float doorA=0,black=1,whiteF=0;static std::vector<string> menu;static std::vector<int> menuId;
struct P{V3 p,v;float l,m,s,g;Col c;int k;};static std::vector<P> ps;static float rnd(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}
static void add(V3 p,V3 v,float l,float s,Col c,float g=0,int k=0){if(ps.size()<460)ps.push_back({p,v,l,l,s,g,c,k});}
/* hold: the live room is ready but paused under the snapshot */static bool hold=false;static std::map<int,float> lfG,fzG;static std::map<uint64_t,int> cake;static int cakeOf(int i){return cake.emplace(apps[i].id,i%10).first->second;}
static void say(const string&a_,const string&b_=""){const string&a=trs(a_),&b=trs(b_);if(hold){if(a!="…"){bT1=a;bT2=b;}return;}if(a!=bT1||b!=bT2){bT1=a;bT2=b;boardT=now;for(int i=0;i<10;i++)add({rnd(-1.9f,.6f),3.9f,rnd(1.75f,2.2f)},{rnd(-.05f,.05f),-.05f,-.12f},1.4f,.05f,Col(1,1,1,.16f),-.1f);}}
static void note(const string&s){toast=s;toastT=now;}
static string hm(int m){if(m<=0)return tr("never played yet");if(m<60)return tr("played ")+std::to_string(m)+tr(" min");return tr("played ")+std::to_string(m/60)+tr(" h");}
static string clockS(){time_t t=platNow();char b[16];strftime(b,16,"%H:%M",localtime(&t));return b;}
static string dateS(){time_t t=platNow();tm*l=localtime(&t);static const char*M[]={"January##date","February##date","March##date","April##date","May##date","June##date","July##date","August##date","September##date","October##date","November##date","December##date"},*D[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};return string(tr(D[l->tm_wday]))+", "+std::to_string(l->tm_mday)+" "+tr(M[l->tm_mon]);}
static float autoTod(){time_t t=platNow();tm*l=localtime(&t);float h=l->tm_hour+l->tm_min/60.f;return h<6||h>=20.5f?2:h<8?1:h<15.5f?0:h<18?(h-15.5f)/2.5f:1+(h-18)/2.5f;}
static const char*TG[]={"All games","Recent","Favorites"};
static void leave();static void launch(int);static bool asked=false;static int sortM=0;static const char*SM[]={"last played","by name","by play time"};static string mTitle;
static void refill(){list.clear();for(int i:games)if(tag==0||(tag==1&&apps[i].last)||(tag==2&&favs[apps[i].id]))list.push_back(i);if(tag!=1&&sortM)std::stable_sort(list.begin(),list.end(),[](int a,int b){return sortM==1?strcasecmp(apps[a].name.c_str(),apps[b].name.c_str())<0:apps[a].minutes>apps[b].minutes;});if(tag==1)std::stable_sort(list.begin(),list.end(),[](int a,int b){return apps[a].last>apps[b].last;});if(cur>=(int)list.size())cur=std::max(0,(int)list.size()-1);}
static void describe(){if(zone==Z_TABLE){if(list.empty())say(tr("Nothing here"),tag==2?tr("Y adds a game to favorites"):"");else{App&a=apps[list[cur]];say(a.name,platShell().running==a.id&&a.id?tr("running, B returns to it"):hm(a.minutes)+(favs[a.id]?tr(", favorite"):""));}}else if(zone==Z_CUP){if(!hb.empty())say(apps[hb[hcur]].name,"homebrew");}else if(!Z[zone].it.empty()){auto&i=Z[zone].it[sel[zone]];say(i.name,i.hint);}}
static void goZone(int z){if(z==zone&&scr==SC_ROOM)return;zone=z;setS(SC_ROOM);fly(Z[z].cam);platSound(S_ZONE);describe();}
static string gb(float a){char b[24];snprintf(b,24,a<100?tr("%.1f GB"):tr("%.0f GB"),a);return b;}
static string mb(uint64_t b){char t[32];double m=b/1048576.;if(m>=1000)snprintf(t,32,tr("%.1f GB"),m/1024);else snprintf(t,32,tr("%.0f MB"),m<1&&b?1:m);return t;}
/* items of the game menu: 3 sort, 4 details, 5 delete, 6 first confirmation, 7 second */
static bool proj(const M4&vp,V3 p,float&x,float&y){const float*m=vp.m;float w=m[3]*p.x+m[7]*p.y+m[11]*p.z+m[15];if(w<.05f)return false;x=(m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12])/w*640+640;y=360-(m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13])/w*360;return true;}
static M4 gVP;static V3 gEye,gDir;
static int tone=0;static const char*TONE[]={"electric piano","organ","music box","strings"};
static void favSave();
#include "bgm.inc"
#include "draw.inc"
#include "synth.inc"
#include "menu.inc"
static void favSave(){string s;for(auto&f:favs)if(f.second)s+=std::to_string(f.first)+" ";platStoreSet("fav",s);}
void roomEvent(const char*n,int v);static void openItem();static void closeItem();
#include "instr.inc"
#include "booth.inc"
static void musScan();static void albOpen();static void whiteOpen();static void openItem(){Item&i=Z[zone].it[sel[zone]];fly(i.cam);hop[i.oid]=1;platSound(S_OPEN);switch(i.oid){case 2:setS(SC_VST);vsub=false;nav.clear();setLoad();for(SGroup g:{G_SCREEN,G_NET,G_SLEEP,G_TIME,G_ABOUT,G_STORE})sysNeed(g,30);knobV[0]=sy.bright;knobV[1]=bgmVol;break;case 6:case 7:setS(SC_STR);instOpen(i.oid);break;case 15:setS(SC_WIN);sunGrab=false;break;case 4:setS(SC_DRUM);{string v;if(platStoreGet("livehard",v))lHard=v=="1";}menu={tr("Free play"),"♪ Cagayake! GIRLS","♪ Fuwa Fuwa Time",string(tr("Difficulty: "))+(lHard?tr("hard"):tr("easy")),tr("Back")};menuId={0,20,21,22,2};menuI=0;break;case 9:setS(SC_RADIO);musScan();break;case 11:setS(SC_ALBUM);albOpen();break;case 10:setS(SC_TANK);tankOpen();break;case 14:setS(SC_WHITE);whiteOpen();break;case 8:setS(SC_DOOR);{bool h=platShell().on;menu.clear();menuId.clear();auto M=[](const char*n,int i){menu.push_back(n);menuId.push_back(i);};if(h)M(tr("Sleep"),4);M(tr("Turn the screen off"),6);M(tr("Restart"),0);M(tr("Power off"),1);if(h)M(tr("Open hbmenu"),10+C_HBMENU);else M(tr("Exit to hbmenu"),2);if(platShell().canHome)M(h?tr("Bring back the stock menu"):tr("Make this the HOME menu"),5);M(tr("Stay"),3);menuI=(int)menu.size()-1;}break;}}
static void closeItem(){platSound(S_BACK);setS(SC_ROOM);fly(Z[zone].cam);}
static int launchApp=-1;static bool gone=false;static void launch(int i){if(!apps[i].hb&&platShell().running==apps[i].id&&apps[i].id){platSound(S_GAME);leave();platCmd(C_RESUME);return;}if(platShell().running){string n=tr("game##object");for(auto&a:apps)if(a.id==platShell().running)n=a.name;mTitle=tr("Close ")+n+"?";menu={tr("No, keep it"),tr("Close it and start the new one")};menuId={2,8};menuI=0;mApp=i;mBack=0;platSound(S_OPEN);setS(SC_MENU);return;}if(whoAsk(i))return;asked=false;leave();launchApp=i;setS(SC_LAUNCH);platSound(S_GAME);if(zone==Z_TABLE){float x=.6f+(cur-scroll)*.3f;fly({{x+.02f,-.62f,1.06f},{x+.03f,.3f,.86f},34},.75f);}else fly({{cN.p.x,cN.p.y+.4f,cN.p.z},cN.t,34},.75f);}
#include "music.inc"
#include "album.inc"
#include "live.inc"
#include "white.inc"
static void roomEvent_(const char*n){roomEvent(n,0);}
void roomEvent(const char*n,int v){lifeEvent(n,v);thingsEvent(n,v);boardEvent(n,v);}
static bool tapRoom(Input&in,uint32_t&k);
static void liveInput(Input&);static void vstTouch(Input&);static void input(Input&in){if(scr==SC_LIVE)return liveInput(in);if(sysInput(in,in.down))return;vstTouch(in);uint32_t k=in.down;if(!k&&!in.tap&&!tc.on&&!tc.up)return;if(giant.cam>.05f)return;
    if(scr==SC_LAUNCH)return;if(scr==SC_MENU)return menuInput(k);if(scr==SC_WHITE){if(!whiteKey(in,k))closeItem();return;}if(scr==SC_DARK){if(st()>1.2f){platScreen(true);setS(SC_ROOM);platSound(S_ZONE);}return;}if(black>.6f)return;
    if(scr==SC_VST)return synthKey(in,k);
    if(instKey(k))return;if(scr==SC_SHOT){boothKey(in,k);return;}
    if(scr==SC_DRUM||scr==SC_DOOR){int n=(int)menu.size();if(in.tap&&!k){int h=-1;{float x,y,bd=26,dq=std::min(1.f,.285f/(.085f*std::max(1,n-1)));for(int j=0;j<n;j++){V3 p=scr==SC_DOOR?V3{4.5f,-2.87f,1.415f+.075f-j*.085f*dq}:V3{-3.05f,2.675f,.29f-j*.075f};if(proj(gVP,p,x,y)&&std::fabs(x-in.tx)<230&&std::fabs(y-in.ty)<bd){bd=std::fabs(y-in.ty);h=j;}}}
            if(h<0)k=B_B;else if(menuI!=h){menuI=h;platSound(S_FOCUS);return;}else k=B_A;}if(k&B_UP){menuI=(menuI+n-1)%n;platSound(S_FOCUS);}if(k&B_DOWN){menuI=(menuI+1)%n;platSound(S_FOCUS);}if(k&B_B){closeItem();return;}
        if(k&B_A){platSound(S_OK);if(scr==SC_DRUM){int id=menuId[menuI];if(id==0)kitOpen();else if(id>=20&&id<22)liveStart(id-20,0);else if(id==22){lHard=!lHard;menu[menuI]=string(tr("Difficulty: "))+(lHard?tr("hard"):tr("easy"));platStoreSet("livehard",lHard?"1":"0");}else closeItem();}else if(scr==SC_DOOR){int id=menuId[menuI];if(id==3)closeItem();else if(id==4){closeItem();platCmd(C_SLEEP);}else if(id==6){closeItem();setS(SC_DARK);roomEvent("lights_off");}else if(id>=10){leave();platCmd((Cmd)(id-10));}else{setS(SC_LAUNCH);launchApp=-2-id;fly({{5.2f,-2.87f,1.45f},{7,-2.87f,1.4f},50},1.5f);}}}return;}
    if(scr==SC_RADIO)return musKey(in,k);if(scr==SC_ALBUM)return albKey(in,k);
    if(zone==Z_BOARD&&boardKey(in,k))return;if(k&&thingsKey(k))return;if((k&B_Y)&&zone!=Z_TABLE&&zone!=Z_BOARD){thingsOpen();return;}if(in.tap&&!k&&!tapRoom(in,k))return;if(k&B_MINUS){if(!lifeGreet(gEye,gDir)){platSound(S_EDGE);note(lifeCount()?tr("Nobody nearby, try another corner"):tr("Everyone is still in class"));}return;}
    if((k&B_ZR)&&zone!=Z_BOARD){boothOpen();return;}
    if(k&(B_L|B_R)){static const int O[]={Z_STAGE,Z_TABLE,Z_CUP,Z_SOFA,Z_DOOR};int c=1;for(int i=0;i<5;i++)if(O[i]==zone)c=i;c=(c+(k&B_R?1:4))%5;return goZone(O[c]);}
    if(k&B_PLUS){if(zone==Z_TABLE&&!list.empty())menuOpen(list[cur]);else if(zone==Z_CUP&&!hb.empty())menuOpen(hb[hcur]);else{goZone(Z_STAGE);sel[0]=3;}return;}
    if((k&B_B)&&zone==Z_TABLE&&platShell().running){platSound(S_GAME);leave();platCmd(C_RESUME);return;}
    if(zone==Z_TABLE){if(k&B_UP)return goZone(Z_BOARD);if(k&(B_ZL|B_X)){tag=(tag+(k&B_ZL?2:1))%3;cur=0;scroll=-6;refill();platSound(S_ZONE);say("");describe();return;}if(list.empty()){return;}
        if(k&B_LEFT){if(cur>0){cur--;platSound(S_FOCUS);describe();}else platSound(S_EDGE);}if(k&B_RIGHT){if(cur+1<(int)list.size()){cur++;platSound(S_FOCUS);describe();}else platSound(S_EDGE);}if(k&B_Y){App&a=apps[list[cur]];favs[a.id]=!favs[a.id];favSave();platSound(S_TOGGLE);refill();describe();return;}if(k&B_A)launch(list[cur]);return;}
    if(zone==Z_BOARD){if(k&(B_DOWN|B_B))goZone(Z_TABLE);return;}
    if(k&B_B)return goZone(Z_TABLE);
    if(zone==Z_CUP){int n=(int)hb.size(),o=hcur;if(!n)return;if((k&B_LEFT)&&hcur>0)hcur--;if((k&B_RIGHT)&&hcur+1<n)hcur++;if((k&B_UP)&&hcur>=6)hcur-=6;if((k&B_DOWN)&&hcur+6<n)hcur+=6;if(o!=hcur){platSound(S_FOCUS);describe();}else if(k&15)platSound(S_EDGE);if(k&B_A)launch(hb[hcur]);return;}
    int n=(int)Z[zone].it.size(),&s=sel[zone],o=s;if((k&B_LEFT)&&s>0)s--;if((k&B_RIGHT)&&s+1<n)s++;if(o!=s){hop[Z[zone].it[s].oid]=1;platSound(S_FOCUS);describe();}else if(k&3)platSound(S_EDGE);if(k&B_A)openItem();}
// gestures in the room: a short tap, holding picks up a girl or a thing, stroking a girl = pat, swiping elsewhere = flip the table or go to the next corner
static int grab=0;static float edgeT=0;static void roomTouch(Input&in){in.tap=tc.tap;if(tc.tap){in.tx=tc.x;in.ty=tc.y;}
    if(tc.down)grab=0;if(tc.hold){if(!thingsBusy()&&lifeGrab(gVP,tc.x,tc.y)){grab=1;platRumble();}else if(thingsGrab(gVP,tc.x,tc.y)){grab=2;platRumble();}}
    if(tc.on&&(tc.dx||tc.dy||grab==1||grab==2)){if(grab==1)lifeDrag(gVP,tc.x,tc.y);else if(grab==2)thingsDrag(gVP,tc.x,tc.y);else if(tc.drag&&!thingsBusy()&&lifeStroke(gVP,tc.x,tc.y,tc.dx,tc.dy))grab=4;}
    if(grab==1||grab==2){int s=tc.x<46?-1:tc.x>1234?1:0;edgeT=s?edgeT+dt:0;if(edgeT>.55f){edgeT=-.35f;static const int O[]={Z_STAGE,Z_TABLE,Z_CUP,Z_SOFA,Z_DOOR};for(int i=0;i<5;i++)if(O[i]==zone){goZone(O[(i+s+5)%5]);break;}}}
    if(tc.up){if(grab==1)lifeDrop();else if(grab==2)thingsDrop();else if(!grab&&tc.drag&&!thingsBusy()){float X=tc.x-tc.x0,Y=tc.y-tc.y0;if(std::fabs(X)>90&&std::fabs(X)>std::fabs(Y)*1.4f){if(zone==Z_TABLE&&tc.y0>300&&list.size()>1){int k=std::max(1,(int)std::round((std::fabs(X)+std::fabs(tc.vx)*.12f)/170));int c=std::max(0,std::min((int)list.size()-1,cur+(X<0?k:-k)));if(c!=cur){cur=c;platSound(S_FOCUS);describe();}}else in.down|=X<0?B_R:B_L;}else if(std::fabs(Y)>90)in.down|=Y>0?B_UP:B_DOWN;}grab=0;edgeT=0;}}
// touch: a girl, an object, a dessert or the edge of the screen
static bool tapRoom(Input&in,uint32_t&k){if(thingsBusy()){if(thingsTap(gVP,in.tx,in.ty))return false;if(in.tx<80)k=B_L;else if(in.tx>1200)k=B_R;return k!=0;}if(lifeTap(gVP,in.tx,in.ty))return false;float x,y;auto&I=Z[zone].it;for(size_t i=0;i<I.size();i++)if(proj(gVP,I[i].c-V3{0,0,.15f},x,y)&&std::hypot(x-in.tx,y-in.ty)<120){if(sel[zone]==(int)i)k=B_A;else{sel[zone]=(int)i;hop[I[i].oid]=1;platSound(S_FOCUS);describe();}return k!=0;}
    if(zone==Z_TABLE)for(size_t i=0;i<list.size();i++)if(proj(gVP,{.6f+(i-scroll)*.3f,.22f,.86f},x,y)&&std::fabs(x-in.tx)<70&&std::fabs(y-in.ty)<80){if(cur==(int)i)k=B_A;else{cur=(int)i;platSound(S_FOCUS);describe();}return k!=0;}
    if(zone==Z_CUP)for(size_t i=0;i<hb.size();i++){float r=(int)i/6-hscroll;if(r<-.3f||r>2.3f)continue;if(proj(gVP,{3.35f+((int)i%6-2.5f)*.285f,3.3f,.98f-r*.31f},x,y)&&std::hypot(x-in.tx,y-in.ty)<62){if(hcur==(int)i)k=B_A;else{hcur=(int)i;platSound(S_FOCUS);describe();}return k!=0;}}
    if(thingsTap(gVP,in.tx,in.ty))return false;
    if(in.tx<110)k=B_L;else if(in.tx>1170)k=B_R;else if(zone==Z_TABLE&&in.ty<200)k=B_UP;return k!=0;}
#include "keep.inc"
#include "icons.inc"
#include "board.inc"
#include "scene.inc"
#include "launch.inc"
#ifndef __SWITCH__
#include "uitest.inc"
#endif
// HOME inside the room: close everything open and return to the table with the games
static void goHome(){if(scr==SC_LAUNCH||giant.cam>.05f)return;asked=false;if(scr==SC_ROOM&&zone==Z_TABLE)return;if(scr==SC_ALBUM){amenu=false;askI=-1;fv=0;zmT=1;if(medInfo().open&&medInfo().video)medClose();fvA=0;}if(scr==SC_DARK)platScreen(true);if(scr==SC_STR)strDamp();if(scr==SC_LIVE){medClose();lifeBand(false,lLife.c_str());}bool same=zone==Z_TABLE;zone=Z_TABLE;setS(SC_ROOM);if(!same)fly(Z[Z_TABLE].cam);platSound(S_ZONE);describe();}
int gW=1280,gH=720;
#ifndef __SWITCH__
extern int gArgc;extern char**gArgv;
int main(int c,char**v){gArgc=c;gArgv=v;
#else
int main(int,char**){
#endif
    if(!platInit()){platExit();return 1;}double L0=platBorn();auto lap=[&](const char*n){platLog("load %-8s %.0f ms",n,(platTime()-L0)*1000);};platBoost(true);string sv;if(platStoreGet("tod",sv))todSet=(float)atof(sv.c_str());
    sysAsk();St sta=stateLoad();pakOpen();langInit();bool scn=sta.ok&&sta.snap&&sceneRead(sta.stamp);
    {static const char*T[]={"day","eve","night"};float q=todSet<0?autoTod():todSet;std::vector<string> p;if(sta.ok&&sta.snap)p.push_back("@"+platData("last.565"));int a=q<1?0:1;for(const char*k:{"lm_","env_","sky_"})for(int i=a;i<a+2;i++)if((i==a&&q<a+1)||(i==a+1&&q>a))p.push_back(string(k)+T[i]+".jpg");preloadZone(sta.ok?sta.zone:Z_TABLE,p);}lap("queue");
    if(!platVideo()){preStop();platExit();return 1;}lap("video");glViewport(0,0,gW,gH);GLuint snap=sta.ok&&sta.snap?snapLoad():0;lap("read");if(snap&&platShell().lock){glDeleteTextures(1,&snap);snap=0;}if(snap){gfxShow(snap);platSwap();lap("snapshot");platEarly(true);}std::thread stT([]{platStoreSet("state","");});   // the mark of the last session is removed at once but does not delay the snapshot
    gfxInit();lap("glyphs");glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);begin2D();if(platShell().lock){clothDraw();flush();platSwap();lap("cloth");}else if(!snap&&!sta.ok){Tex c=loadTex("cup.png");rect(0,0,1280,720,Col(0xFDE8EA));for(int y=0;y<12;y++)for(int x=(y&1);x<22;x+=2)rect(x*60,y*60,60,60,Col(0xFBDEE2));img(tBlob.id,480,440,310,80,Col(.45f,.15f,.25f,.35f));img(c.id,486,180,308,308);flush();platSwap();lap("logo");}if(!roomLoad()){platEarly(false);fprintf(stderr,"no room\n");stT.join();preStop();platExit();return 1;}
    lap("room");girlsLoad();lap("girls");
    tTur=loadTex("turtle.png");tFork=loadTex("fork.png");tPlate=loadTex("sweets/plate.png");for(auto&s:sw)s.t=loadTex(string("sweets/")+s.f+".png");{float q=todSet<0?autoTod():todSet;if(q<1)tSky[0]=loadTex("sky_day.jpg");if(q>0&&q<2)tSky[1]=loadTex("sky_eve.jpg");if(q>1)tSky[2]=loadTex("sky_night.jpg");}vinit();lap("pictures");
    {string v;if(platStoreGet("tone",v))synTone(tone=std::max(0,std::min(3,atoi(v.c_str()))));}
    platApps(apps);if(scn){serList(scene);auto P=[](const App&a){auto i=std::find(ord.begin(),ord.end(),a.id);return i-ord.begin();};auto e=std::find_if(apps.begin(),apps.end(),[](const App&a){return a.hb;});std::stable_sort(apps.begin(),e,[&](const App&a,const App&b){return P(a)<P(b);});}   /* the system puts the running game first, but the table must stay as it was */
    for(size_t i=0;i<apps.size();i++)(apps[i].hb?hb:games).push_back((int)i);if(platStoreGet("fav",sv)){const char*p=sv.c_str();char*e;while(uint64_t x=strtoull(p,&e,10)){favs[x]=true;p=e;}}if(platStoreGet("sort",sv))sortM=std::max(0,std::min(2,atoi(sv.c_str())));if(platStoreGet("hints",sv))hintsOn=sv!="0";if(platStoreGet("gyro",sv))gyroK=(float)atof(sv.c_str());refill();
    if(sta.ok){zone=sta.zone;tag=sta.tag;refill();cur=std::max(0,std::min(sta.cur,(int)list.size()-1));for(size_t i=0;i<list.size();i++)if(apps[list[i]].id==sta.id)cur=(int)i;hcur=std::max(0,std::min(sta.hcur,(int)hb.size()-1));for(size_t i=0;i<hb.size();i++)if(apps[hb[i]].id==sta.id)hcur=(int)i;if(zone<(int)Z.size()&&sta.sel>=0&&sta.sel<(int)Z[zone].it.size())sel[zone]=sta.sel;page=std::max(0,std::min(11,sta.page));}
    icoStart();lap("games");
    // what the first frame does not need is loaded one picture at a time once it is unpacked
    std::vector<std::pair<string,std::function<void()>>> late;auto LT=[&](const char*f,Tex*t,bool mip=true){late.push_back({f,[=]{if(!t->id)*t=loadTex(f,mip);}});};if(!tVst.id)LT("vst.jpg",&tVst,false);if(!tKnob.id)LT("knob.png",&tKnob,false);LT("tape.jpg",&tTape,false);LT("hub.png",&tHub);LT("turtlef.png",&tTurF);{static const char*T[]={"day","eve","night"};for(int i=0;i<3;i++)if(!tSky[i].id){static string n[3];n[i]=string("sky_")+T[i]+".jpg";LT(n[i].c_str(),&tSky[i]);}}
    tod=todSet<0?autoTod():todSet;now=platTime();cN={{-.9f,2.6f,1.75f},{-.9f,4,1.98f},30};cA=cB=cN;double t0=now,last=now;bool intro=!sta.ok&&!platShell().lock;if(sta.ok){cN=cA=cB=Z[zone].cam;camT=-9;black=0;int n=(int)list.size();scroll=n<=5?(n-1)/2.f:std::max(2.f,std::min(n-3.f,(float)cur));hscroll=(float)std::max(0,hcur/6-1);describe();boardT=-99;if(((sta.kind==1||sta.kind==2)&&zone==Z_STAGE)||(sta.kind==3&&zone==Z_DOOR)){for(size_t i=0;i<Z[zone].it.size();i++)if(Z[zone].it[i].oid==(sta.kind==1?2:sta.kind==2?4:8))sel[zone]=(int)i;bool q=sfxOn;sfxOn=false;platSys(sy);openItem();sfxOn=q;cN=cA=cB=Z[zone].it[sel[zone]].cam;camT=scrT=-99;hop[Z[zone].it[sel[zone]].oid]=0;if(sta.kind==1){vf=vfPage(page);if(!tVst.id)tVst=loadTex("vst.jpg",false);if(!tKnob.id)tKnob=loadTex("knob.png",false);}}}float snapA=snap?1:0;bool lateOn=false,first=true;float gx=0,gy=0;double rt=platTime(),h0=rt;bool tiltIn=false;double fpsT=now;int fpsN=0;(void)fpsT;(void)fpsN;
    srand((unsigned)time(0));if(sta.ok&&sta.life[0])lifeRestore(sta.life);else lifeInit();float tG[4]={};
    if(scn){int z=zone,k=kindOf();float td=tod;hold=true;serScene(scene);t0=last=now;tod=td;if(!scene.ok||kindOf()!=k||(scr!=SC_ROOM&&!k)||menuI>=(int)std::max<size_t>(1,menu.size())){platLog("scene: bad");scn=false;zone=z;menuI=0;if(!k)setS(SC_ROOM);cN=cA=cB=k?Z[zone].it[sel[zone]].cam:Z[zone].cam;camT=scrT=-99;lifeRestore(sta.life);boardT=-99;}else memcpy(tG,tilt,sizeof tG);describe();platTilt(tG[2],tG[3]);}if(platShell().lock){if(scr==SC_LIVE)setS(SC_ROOM);wakeGame=true;wakeStart();}hold=snap!=0;platEarly(false);
    lap("done");platBoost(false);if(platStoreGet("life",sv))lifeDebug(sv.c_str());Input in;while(platFrame(in)){profMark(PS_TICK);{double q=platTime(),g=q-rt;rt=q;if(hold&&(in.down||in.tap||in.home||(q-h0>.05&&icoReady()&&uiReady())||q-h0>1.5)){hold=false;g=0;retW=snap!=0;lap("life");}if(!hold)now+=g>.25?.016:g;}if(!tiltIn){tiltIn=true;gx=tG[0];gy=tG[1];}dt=(float)std::min(.05,now-last);last=now;gtime((float)now);touchUpdate(in,now,dt);uiTick(in,now,dt);float T=(float)(now-t0);
        if(in.home){in.down=0;if(!intro)goHome();}
#ifndef __SWITCH__
        {static int fr=0;string q;if(++fr==90&&platStoreGet("vt",q)){srand(1);ps.clear();if(platStoreGet("life",q))lifeDebug(q.c_str());boardT=now;}}   /* identical frames for comparing screenshots */
#endif
        icoTick(snapA>0||intro);if(!first)roomPump();if(!first&&!lateOn){lateOn=true;bgLive=true;lap("frame 1");stT.join();std::vector<string> p;for(auto&l:late)p.push_back(l.first);for(const char*f:{"Yomogi-Regular","Neucha","BalsamiqSans-Bold","DelaGothicOne-Regular","PTM55FT"})p.push_back(string("fonts/")+f+".ttf");p.push_back("cup.png");preload(p);}else if(lateOn&&!late.empty()&&preDone(late.back().first)){late.back().second();late.pop_back();}else if(lateOn&&late.empty()&&roomFull()){static bool all=false;if(!all){all=true;lap("all");}static int w=0;if(w==0){if(roomWarm(tod))w=1;}else if(w==1){if(propWarm())w=2;}else fontWarm(.8);}first=false;
        if(now-sysT>4&&!syBusy){sysT=now;sysAsk();}{static bool f1=true;bool got=sysTake();while(f1&&!got&&syBusy){std::this_thread::sleep_for(std::chrono::milliseconds(1));got=sysTake();}f1=false;if(got&&scr!=SC_VST){knobV[0]=sy.bright;knobV[1]=bgmVol;}}
        profMark(PS_LOGIC);if(intro){black=std::max(0.f,1-T*2.2f);if(T>.3f||in.down){if(cB.f==30)fly(Z[Z_TABLE].cam,1.25f);if(camT+camD<now||in.down){intro=false;black=0;describe();in.down=0;}}}else if(!hold){uiTick(in,now,dt);if(scr==SC_ROOM&&giant.cam<.05f&&!sysModal())roomTouch(in);input(in);}
#ifndef __SWITCH__
        {extern bool gLeave;if(gLeave){gLeave=false;leave();}}
#endif
        bool sp=snapReq;Keep af=keep();if(sp){unkeep(kp);dt=0;}   /* this pass draws the snapshot and does not go to the screen */
        if(retW&&!hold&&(platSoundReady()||platTime()-h0>2)){retW=false;retT=now;platSound(S_HOME);}   /* back from a game: a warm wave runs over the cakes, the camera stands still */
        static int mq=0;if(late.empty()&&snapA<=0&&!musP.empty()&&!mq){mq=1;if(!medInfo().open)musScan();}else if(mq==1&&!musBusy){mq=2;string m=musP;musP="";if(!medInfo().open){auto i=std::find(trk.begin(),trk.end(),m);if(i!=trk.end()&&medOpen(m)){tCur=(int)(i-trk.begin());medVolume(0);musV=0;medSeek(musS);if(!musG)medPause(true);}}}if(musV<1){musV=std::min(1.f,musV+dt*1.5f);medVolume(.85f*musV);}
        liveTick();instTick(in);boothTick(in);musTick();albTick(in);if(late.empty()&&snapA<=0)sysTick(in);boardTick();if(late.empty()&&snapA<=0&&!wakeCover()){static bool b=false;if(!b){b=true;thingsInit();bgmStart();}bgmTick();}
        // nobody touches the console: 30 frames instead of 60. Turned off by the file idle.txt with a zero
        {static double gb=sta.ok&&sta.snap&&!platShell().lock?now+1.1:0;if(gb&&now>gb){gb=0;roomEvent("game_back",0);}}   // back from a game: the girls say hello
       {static double act=0;static float lx=0,ly=0;static string iv_;static const bool off=platStoreGet("idle",iv_)&&iv_=="0";bool low=sy.battery<=20&&!sy.charging;if(in.down||in.held||in.tn||in.tap||in.home||std::fabs(in.rx)+std::fabs(in.ry)>.05f||(!low&&std::fabs(in.gx-lx)+std::fabs(in.gy-ly)>.0015f))act=now;lx=in.gx;ly=in.gy;bool vid=medInfo().open&&medInfo().video&&medInfo().playing;
            frameIv=!off&&!vid&&!intro&&giant.cam<.05f&&scr!=SC_LAUNCH&&now-act>(low?8:30)?2:1;platInterval(frameIv);if(scr==SC_DARK&&st()>1.7f)std::this_thread::sleep_for(std::chrono::milliseconds(60));}   /* the screen is off: ten frames are enough */
        float tt=todSet<0?autoTod():todSet;if(tt!=tod&&!roomReady(tod,tt))tt=tod;tod+=(tt-tod)*std::min(1.f,dt*2.6f);if(std::fabs(tt-tod)<.0005f)tod=tt;{int n=(int)list.size();float w=n<=5?(n-1)/2.f:std::max(2.f,std::min(n-3.f,(float)cur));scroll+=(w-scroll)*std::min(1.f,dt*9);}hscroll+=((float)std::max(0,hcur/6-1)-hscroll)*std::min(1.f,dt*9);
        // camera
        float ct=clamp01((float)(now-camT)/camD),e=smooth(ct),b=std::sin(PI*ct);cN.p=mix(cA.p,cB.p,e);cN.t=mix(cA.t,cB.t,smooth(std::min(1.f,ct*1.12f)));cN.f=mixf(cA.f,cB.f,e)+b*3.5f*std::fabs(camS);if(camS!=0){V3 mid=V3{.2f,-.6f,0}-V3{cN.p.x,cN.p.y,0};cN.p=cN.p+mid*(b*.13f);cN.p.z+=b*.10f;}
        gx+=(in.gx*gyroK+in.rx*.9f-gx)*std::min(1.f,dt*14);gy+=(in.gy*gyroK+in.ry*.6f-gy)*std::min(1.f,dt*14);tilt[0]=gx;tilt[1]=gy;tilt[2]=in.gx;tilt[3]=in.gy;Cam c=cN;V3 f=c.t-c.p;float d=std::sqrt(dot(f,f));f=f*(1/d);V3 r=norm(cross(f,{0,0,1})),u=cross(r,f);float follow=zone==Z_TABLE&&scr!=SC_LAUNCH&&list.size()?.0f:0;float s1=std::sin(now*.55)*.012f+gx*.30f+follow,s2=std::sin(now*.41+1)*.008f-gy*.16f;c.p=c.p+r*s1*std::min(1.f,d*.6f)+u*s2*std::min(1.f,d*.6f);c.t=c.t+r*(gx*.05f)*d+u*(-gy*.03f)*d;
        boothCam(c,r,u,d);c.p=mix(c.p,giant.cp,smooth(giant.cam));c.t=mix(c.t,giant.ct,smooth(giant.cam));c.f=mixf(c.f,giant.cf,smooth(giant.cam));if(giant.shake>0){float n_=(float)std::fmod(now,100.);V3 sh{std::sin(n_*61)*.02f,std::sin(n_*53+1)*.02f,std::sin(n_*71+2)*.025f};c.p=c.p+sh*giant.shake;c.t=c.t+sh*(giant.shake*1.6f);}{static string q;static const bool cam_=platStoreGet("cam",q);if(cam_){sscanf(q.c_str(),"%f,%f,%f,%f,%f,%f,%f",&c.p.x,&c.p.y,&c.p.z,&c.t.x,&c.t.y,&c.t.z,&c.f);}}M4 V=lookAt(c.p,c.t,b*camS*-.035f),Pj=persp(c.f*PI/180,16/9.f,.06f,30),VP=mul(Pj,V);f=norm(c.t-c.p);r=norm(cross(f,{0,0,1}));V3 rH=norm(V3{r.x,r.y,0});
        // objects: jump and glow
        M4 an[16];for(int i=0;i<16;i++){an[i]=ident();bool on=false;if(!intro&&scr==SC_ROOM&&!Z[zone].it.empty())on=Z[zone].it[sel[zone]].oid==i;hiA[i]+=((on?.30f+.10f*std::sin(now*4):0)-hiA[i])*std::min(1.f,dt*8);hop[i]=std::max(0.f,hop[i]-dt*2.2f);if(i!=8)an[i].m[14]=std::fabs(std::sin(hop[i]*PI*1.5f))*hop[i]*.05f;}
        bool leaving=scr==SC_LAUNCH&&launchApp<=-2;profMark(PS_LIFE);thingsUpdate(now,dt,c.p,f,tod);lifeUpdate(now,dt,c.p,f,tod>1.6f,scr==SC_LAUNCH||scr==SC_LIVE||intro);profMark(PS_LOGIC);gVP=VP;gEye=c.p;gDir=f;lifeNoDoor=scr==SC_DOOR;doorA+=((leaving?1.f:lifeNoDoor?0.f:lifeDoor())-doorA)*std::min(1.f,dt*3.2f);if(musOn()&&medInfo().playing)an[9].m[14]+=.012f*medInfo().level[0];{static float ck=-1;float w=tod<1?1:1+1.5f*smooth(tod-1);if(ck<0)ck=w;ck+=(w-ck)*std::min(1.f,dt*5);an[15].m[5]=ck;an[15].m[13]=1.28f*(1-ck);}an[8]=rotZ(-doorA*1.75f,{4.55f,-3.2f,0});{auto stand=[](V3 o,float rx,float rz){float cx=std::cos(rx),sx=std::sin(rx),cz=std::cos(rz),sz=std::sin(rz);return basis({cz,sz,0},{-sz*cx,cz*cx,sx},{sz*sx,-cz*sx,cx},o);};static const M4 I0=inv(stand({-3.55f,1.0f,0},PI/2-.16f,.5f)),I1=inv(stand({-1.12f,3.18f,.02f},PI/2-.12f,-.05f));M4 h;an[12]=lifeHolds(0,h)?mul(h,I0):an[6];an[13]=lifeHolds(1,h)?mul(h,I1):an[7];hiA[12]=hiA[6];hiA[13]=hiA[7];}
        glViewport(0,0,gW,gH);glDepthMask(1);{Col a=tod<1?Col(mixf(.45f,.95f,tod),mixf(.70f,.62f,tod),mixf(.98f,.50f,tod)):Col(mixf(.95f,.06f,tod-1),mixf(.62f,.08f,tod-1),mixf(.50f,.20f,tod-1));glClearColor(a.r,a.g,a.b,1);}glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);float expo=tod<1?mixf(.80f,.80f,tod):mixf(.80f,.74f,tod-1);Col gl=tint();{float q=tod<1?1:mixf(1,.86f,tod-1);gl=Col(gl.r*q,gl.g*q,gl.b*q);}glEnable(GL_DEPTH_TEST);if(!lateOn)lap("f1 life");gfxMute((scr==SC_VST&&st()>=.86f&&tVst.id)||(scr==SC_RADIO&&st()>=.76f&&tTape.id)||(scr==SC_TANK&&st()>=.96f)||(scr==SC_DARK&&st()>=1.6f)||(scr==SC_ALBUM&&fvA>.985f)||(wakeCover()&&!sp));   /* a panel covers the whole screen: the room is not drawn */
        profMark(PS_LIFE);lifeDraw(VP,c.p,gl,tod<1.5f?V3{-.75f,-.35f,.55f}:V3{.15f,-.45f,.85f});thingsDraw(VP,c.p,gl);   /* girls before the room: the expensive shader skips what is hidden */
        if(!lateOn)lap("f1 girls");profMark(PS_ROOM);roomDraw(VP,c.p,tod,an,hiA,expo,giant.hole,giant.patched?0:giant.r);if(!lateOn)lap("f1 room");profMark(PS_3D);begin3D(VP);depth(true,false);lifeShadows();flush();
        begin3D(VP);depth(true,true);{M4 m=basis({0,-1,0},{0,0,1},{-1,0,0},{-7.2f,0,2.2f});int a=tod<1?0:1;float k=tod-a;quad3(m,-8,-3.2f,8,4,tSky[a].id);depth(true,false);glDepthFunc(GL_LEQUAL);if(k>.01f)quad3(m,-8,-3.2f,8,4,tSky[a+1].id,Col(1,1,1,k));flush();}
        depth(true,true);lifeStands(gl);flush();depth(true,false);
        lifeProps(VP,r,cross(r,f),gl);thingsProps(VP,r,cross(r,f),gl);flush();
        boardDraw(ct);whiteDraw();deskScreen(an);if(scr==SC_DRUM)drumPanel();doorSheet(an,leaving);cupCards();sunRays();sweets(rH,intro,T);tankDraw();if(scr==SC_ALBUM)alb3D();if(scr==SC_KIT)kitDraw3();dustDraw(r,f);
        // label above the selected object
        gfxMute(false);begin2D();profMark(PS_2D);if(scr==SC_ROOM&&!intro){things2D(VP);}glDepthFunc(GL_LESS);if(scr==SC_ROOM&&!intro&&giant.cam<.05f&&!thingsBusy()&&!Z[zone].it.empty()){Item&i=Z[zone].it[sel[zone]];float x,y;if(ct>.6f&&proj(VP,i.c+V3{0,0,.1f},x,y)){itemLabel(x,y,i.name,i.hint,smooth((ct-.6f)*3));}}
        if(scr==SC_ROOM&&!intro)lifeBubbles(VP);   /* speech above the label */
        if(scr==SC_VST){float g=smooth((st()-.42f)/.16f)*(1-smooth((st()-.6f)/.3f));drawVst();if(g>0)rect(0,0,1280,720,Col(.6f,.86f,1,g*.85f));}
        if(scr==SC_STR)strDraw();if(scr==SC_KIT)kitDraw2();if(scr==SC_WIN)winDraw();if(scr==SC_DARK){static bool off=false;float q=smooth(st()/1.4f);rect(0,0,1280,720,Col(0,.01f,.03f,q));if(st()<.3f)off=false;if(st()>1.6f&&!off){off=true;platScreen(false);}}if(scr==SC_LIVE)liveDraw();if(scr==SC_WHITE)white2D();
        if(scr==SC_RADIO)musDraw();if(scr==SC_ALBUM)alb2D();if(scr==SC_DRUM||scr==SC_DOOR)hint({{"A",tr("select")},{"B",tr("step away")}});
        if(scr==SC_TANK)tankScreen();
        boothDraw();
        if(scr==SC_MENU)drawMenuPaper();
        if(scr==SC_LAUNCH)launchDraw();
        else if(!intro&&black>0)black=std::max(0.f,black-dt*2.5f);
        if(scr==SC_ROOM&&!intro&&!sysModal()&&giant.cam<.05f){if(thingsBusy());else if(zone==Z_TABLE)hint({{"A",tr("eat")},{"+",tr("menu")},{"Y",tr("favorite")},{"X",tr("shelf")},{"L R",tr("room")},{"↑",tr("board")},{"-",tr("say hi")},{"ZR",tr("photo")}});else if(zone==Z_CUP)hint({{"A",tr("start")},{"+",tr("menu")},{"Y",tr("things")},{"L R",tr("room")},{"B",tr("to the table")}});else if(zone==Z_BOARD)boardHint();else hint({{"A",tr("approach")},{"Y",tr("things")},{"L R",tr("room")},{"ZR",tr("photo")},{"B",tr("to the table")}});
            if(zone!=Z_TABLE&&zone!=Z_BOARD)clockTag(clamp01((ct-.6f)*3));if(camS!=0)zoneTag(zone,Z[zone].name,clamp01(ct*4)*clamp01((camD+1.5f-(float)(now-camT))*2));}
        boardOver();sysDraw();uiToast(toast,(float)(now-toastT));
        static bool cupS=true;if(scr==SC_LAUNCH&&launchApp>=0)cupS=true;else if(black<=0)cupS=false;if(black>0&&!cupS)rect(0,0,1280,720,Col(0,0,.01f,black));else if(black>0&&launchApp>=0&&!intro)curtain(black,launchApp<(int)apps.size()?apps[launchApp].name:"",(float)(now-scrT)*3);else if(black>0){static Tex tCup;if(!tCup.id)tCup=loadTex("cup.png");rect(0,0,1280,720,Col(0xFDE8EA,black));for(int y=0;y<12;y++)for(int x=(y&1);x<22;x+=2)rect(x*60,y*60,60,60,Col(0xFBDEE2,black));img(tBlob.id,480,440,310,80,Col(.45f,.15f,.25f,.35f*black));float b=intro?0:.5f+.5f*std::sin((float)now*3);img(tCup.id,486,180-4*b,308,308,Col(1,1,1,black));text(F_LOGO,640,572,44,Col(0xC83452,intro?0:black),"放課後ティータイム",1);}
#ifndef __SWITCH__
        {static string q;static const int ut=platStoreGet("uitest",q)?atoi(q.c_str()):0;if(ut&&T>1)uiTest(ut);}
#endif
        if(snapA>0&&!sp){if(!hold)snapA-=dt*5;if(snapA>0)img(snap,0,0,1280,720,Col(1,1,1,std::min(1.f,snapA)),M_IMG,0,0,1,1,0);else{flush();glDeleteTextures(1,&snap);snap=0;}}flush();if(!lateOn)lap("f1 draw");if(sp){snapTake();unkeep(af);}else{profMark(PS_SWAP);platSwap();}profFrame(20*frameIv);}
    if(stT.joinable())stT.join();platLog("exit: icons");icStop=true;if(icT.joinable())icT.join();platLog("exit: preload");preStop();instrStop();platLog("exit: snapshot");if(snapT.joinable())snapT.join();bgStop();if(platShell().on)stateSave();platLog("exit: album");albStop();sysStop();platExit();return 0;}
