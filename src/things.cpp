#include "things.h"
#include "girls.h"
#include "media.h"
#include "life.h"
#include "ser.h"
#include "touch.h"
#include "ui.h"
#include "bus.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <cstdlib>
using std::string;static const float PI=3.14159265f;static float R(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}
// ==== Support planes. If furniture has moved, change only this part ====
enum{K_FL=1,K_TB=2,K_SO=4,K_WA=8};
struct Sf{int ax;float at,x0,y0,x1,y1;int kind;float sg;const char*name;};   // ax: 2 lies at height at (x,y), 1 wall y=at (x,z), 0 wall x=at (y,z); sg: where the wall faces
static const Sf SF[]={{2,.003f,-4.2f,-3.98f,4.27f,3.93f,K_FL,1,"floor"},{2,.752f,-.57f,-.06f,1.77f,1.17f,K_TB,1,"table"},{2,1.06f,2.80f,3.42f,3.90f,3.66f,K_TB,1,"cupboard"},
 {2,.818f,-4.50f,-2.75f,-4.30f,-1.85f,K_TB,1,"windowsill"},{2,.818f,-4.50f,.16f,-4.30f,.50f,K_TB,1,"windowsill"},{2,.818f,-4.50f,1.85f,-4.30f,2.75f,K_TB,1,"windowsill"},
 {2,1.468f,3.95f,1.40f,4.05f,1.90f,K_TB,1,"aquarium"},{2,.622f,-4.20f,1.60f,-3.90f,1.90f,K_TB,1,"amp"},{2,.502f,-1.27f,3.53f,-.83f,3.71f,K_TB,1,"amp"},{2,.421f,3.76f,-.10f,4.06f,.94f,K_SO,1,"bench"},
 {1,3.985f,-4.3f,1.13f,4.4f,3.3f,K_WA,-1,"wall"},{0,4.485f,-3.9f,1.13f,3.9f,3.3f,K_WA,-1,"wall"},{1,-3.985f,-4.4f,1.13f,4.4f,3.3f,K_WA,1,"wall"}};
static const int NSF=sizeof SF/sizeof*SF,HOST=100;enum{F_FLOOR,F_TABLE,F_CUP,F_SILL0,F_SILL1,F_SILL2,F_TANK,F_AMP1,F_AMP2,F_SOFA,F_BACK,F_RIGHT,F_FRONT};
struct Bl{int sf;float x0,y0,x1,y1,h;};   // occupied; h: only for things taller than this
static const Bl BL[]={{F_FLOOR,-.66f,-.15f,1.86f,1.25f,0},{F_FLOOR,-.45f,1.40f,1.75f,1.95f,0},{F_FLOOR,-1.30f,.27f,-.70f,.83f,0},{F_FLOOR,1.98f,.37f,2.54f,.93f,0},   // table and chairs
 {F_FLOOR,-3.86f,2.5f,-2.2f,4,0},{F_FLOOR,-2.6f,1.3f,-1.3f,1.95f,0},{F_FLOOR,-4.4f,1.4f,-3.7f,2.1f,0},{F_FLOOR,-3.85f,.75f,-3.25f,1.3f,0},{F_FLOOR,-1.45f,3.0f,-.70f,4,0},{F_FLOOR,-4.5f,-1.24f,-3.50f,.06f,0},   // stage, organ with a stool
 {F_FLOOR,2.52f,3.40f,4.2f,4,0},{F_FLOOR,3.84f,2.18f,4.5f,3.14f,0},{F_FLOOR,3.62f,-.28f,4.5f,1.12f,0},{F_FLOOR,3.68f,1.14f,4.5f,2.17f,0},{F_FLOOR,3.60f,-1.62f,4.5f,-.18f,0},{F_FLOOR,-4.5f,-3.85f,-3.65f,-3.05f,0},   // cupboard, cabinet, bench, aquarium, whiteboard, plant
 {F_FLOOR,2.95f,-3.36f,4.5f,-1.76f,0},   // door
 {F_FLOOR,-.75f,-1.75f,1.95f,-.2f,.30f},{F_FLOOR,2.5f,1.4f,3.60f,3.4f,.62f},{F_FLOOR,-2.35f,-1.5f,-1.2f,-.5f,.4f},{F_FLOOR,.75f,-2.5f,2.9f,-1.4f,.4f},{F_FLOOR,-3.3f,-.35f,-2.5f,.2f,.35f},{F_FLOOR,2.2f,-1.6f,3.6f,-.4f,.5f},{F_FLOOR,2.4f,.0f,3.6f,.9f,.5f},   // where the camera is and where it looks
 {F_TABLE,-.24f,-.20f,1.46f,.42f,0},{F_TABLE,.27f,.66f,.98f,1.16f,0},{F_TABLE,1.47f,.83f,1.80f,1.2f,0},   // desserts with games, tea set, the girls' treat (DISH)
 {F_BACK,-2.56f,1.2f,1.86f,3.02f,0},{F_BACK,1.86f,1.1f,2.46f,2.56f,0},{F_BACK,2.42f,1,4.28f,2.38f,0},{F_BACK,2.33f,2.52f,2.77f,2.98f,0},{F_RIGHT,-3.34f,1,-1.76f,2.58f,0},{F_RIGHT,-1.66f,1,-.28f,2.52f,0},{F_RIGHT,-.36f,1.15f,1.42f,2.28f,0},{F_RIGHT,1.15f,1,2.15f,1.52f,0},{F_RIGHT,1.60f,1.66f,2.12f,2.18f,0},{F_RIGHT,2.43f,1.62f,2.81f,2.10f,0}};
static const float PATH[][4]={{5.35f,-2.87f,3.75f,-2.87f},{3.75f,-2.87f,2.75f,-1.95f},{2.75f,-1.95f,-.9f,-2.05f},{-.9f,-2.05f,-1.75f,-.35f},{2.75f,-1.95f,2.95f,-.75f},{2.95f,-.75f,2.95f,1.5f},{2.95f,1.5f,2.15f,2.35f},{2.15f,2.35f,.7f,2.4f},{.7f,2.4f,-.55f,2.45f},{-.55f,2.45f,-1.35f,2.35f},{-1.35f,2.35f,-2.35f,2.05f},{-2.35f,2.05f,-2.3f,3.3f}};   // the girls' paths, big things are not put there
// ==== Things ====
enum Re{HOP,SQ,SHAKE,SPIN,HIDE,FLUT,RING};enum Pt{P_NO,P_NOTE,P_SNOW,P_STAR,P_STEAM,P_HEART,P_DROP,P_LEAF,P_DUST};
struct Def{const char*n,*ru;float k;int on;Re re;Pt pt;const char*snd;float pit;bool tog;const char*ev;int cnt;const char*how;int s0,s1;int hs;float hx,hy,hyaw;int day;float nx,ny,nz;};   // ev/cnt/how: what unlocks it; s0..s1: season MMDD; hs: its own place; day: trinket of the day; n: face of a flat thing, on a table it lies
#define FREE nullptr,0,nullptr
#define ALLY 0,0
#define NOH -1,0,0,0
#define STAND 0,0,0
static const int FT=K_FL|K_TB|K_SO,FS=K_FL|K_SO;
static const Def D[]={
{"case_yui","Yui's guitar case",1.05f,K_FL,SHAKE,P_NO,"strum",1,0,FREE,ALLY,F_FLOOR,-4.0f,-1.60f,PI/2+.15f,0,STAND},
{"case_azusa","Azusa's guitar case",1,K_FL,SHAKE,P_NO,"strum",1.15f,0,FREE,ALLY,F_FLOOR,-4.0f,-2.06f,PI/2-.1f,0,STAND},
{"case_mio","Mio's bass case",1,K_FL,SHAKE,P_NO,"bass",1,0,FREE,ALLY,F_FLOOR,-4.0f,-2.52f,PI/2+.05f,0,STAND},
{"case_tsumugi","Mugi's keyboard case",1,K_FL,SHAKE,P_NO,"soft",1,0,FREE,ALLY,NOH,0,STAND},
{"plush_monster","Plush monster",.6f,FT,SQ,P_HEART,"boing",1.25f,0,FREE,ALLY,F_AMP1,-4.05f,1.75f,.9f,0,STAND},
{"tortoise","Turtle",.6f,FT,HIDE,P_NO,"plop",.8f,0,FREE,ALLY,F_FLOOR,1.75f,3.25f,.5f,0,STAND},
{"suit_chicken","Chicken suit",1.1f,K_FL,HOP,P_LEAF,"chirp",1,0,FREE,ALLY,F_FLOOR,3.15f,-3.72f,PI-.2f,0,STAND},
{"suit_dog","Dog suit",1.1f,K_FL,HOP,P_NO,"low",1.3f,0,FREE,ALLY,F_FLOOR,2.4f,-3.72f,PI,0,STAND},
{"suit_cat","Cat suit",1.1f,K_FL,HOP,P_HEART,"low",1.6f,0,FREE,ALLY,F_FLOOR,1.65f,-3.72f,PI+.2f,0,STAND},
{"suit_horse","Horse suit",1.1f,K_FL,HOP,P_DUST,"run",.8f,0,"concert_ok",2,"Play two concerts",ALLY,NOH,0,STAND},
{"suit_pig","Pig suit",1.1f,K_FL,HOP,P_HEART,"low",.9f,0,"giant",2,"Make Mugi laugh to the ceiling twice",ALLY,NOH,0,STAND},
{"bronze_rabbit","Rabbit from the railing",.62f,K_FL|K_TB,RING,P_STAR,"ring",1,0,FREE,ALLY,F_FLOOR,-.42f,3.68f,.2f,0,STAND},
{"bookshelf","Bookcase",1.05f,K_FL,SHAKE,P_DUST,"rustle",.8f,0,FREE,ALLY,F_FLOOR,1.38f,3.76f,0,0,STAND},
{"amp","Amp",1.1f,FT,SHAKE,P_NOTE,"chord",.8f,0,FREE,ALLY,NOH,0,STAND},
{"radio","Radio",.62f,FT,SHAKE,P_NOTE,"beep",1,1,FREE,ALLY,NOH,1,STAND},
{"kotatsu","Kotatsu",.72f,K_FL,SQ,P_NO,"tick",.8f,1,"@",0,"Appears in winter",1201,228,F_FLOOR,-2.75f,.40f,0,0,STAND},
{"xmas_tree","Christmas tree",.95f,K_FL,SHAKE,P_STAR,"spark",1,1,"@",0,"Appears in December",1210,114,F_FLOOR,2.0f,3.50f,0,0,STAND},
{"snowman","Snowman",.85f,K_FL,SHAKE,P_SNOW,"soft",1.3f,0,"@",0,"Appears in winter",1201,228,F_FLOOR,.07f,3.62f,0,0,STAND},
{"festival_sign","Festival sign",.95f,K_FL,SHAKE,P_STAR,"good",1,0,"@",0,"Appears in November",1101,1123,F_FLOOR,.07f,3.68f,0,0,STAND},
{"costume_trunk","Costume trunk",1.7f,K_FL|K_TB,SQ,P_STAR,"door",1.1f,0,FREE,ALLY,F_FLOOR,1.0f,-3.65f,PI,0,STAND},
{"guitar_sawako","Sawako's guitar",1.5f,K_FL,SHAKE,P_NOTE,"chord",.8f,0,"concert_ok",3,"Play three concerts",ALLY,NOH,0,STAND},
{"plant","Green friend",.7f,K_FL,SHAKE,P_LEAF,"rustle",1,0,FREE,ALLY,NOH,0,STAND},
{"chair_blue","Blue chair",1.05f,K_FL,SPIN,P_NO,"wood",.8f,0,FREE,ALLY,NOH,0,STAND},
{"bronze_statue","Bronze bust",.72f,K_FL,RING,P_DUST,"ring",.6f,0,"giant",1,"Make Mugi laugh five times in a row",ALLY,NOH,0,STAND},
{"paper_umbrella","Umbrella ghost",.75f,K_FL,HOP,P_NO,"twang",1,0,"night",2,"Visit the club at night",801,820,F_FLOOR,.07f,3.65f,0,0,STAND},
{"parasol","Beach umbrella",.95f,K_FL,SPIN,P_NO,"rise",1,0,"@",0,"Appears in summer",701,831,F_FLOOR,-2.7f,-3.2f,.3f,0,STAND},
{"rubber_boat","Boat with a ball",.8f,K_FL,SQ,P_DROP,"waves",1,0,"@",0,"Appears in summer",701,831,F_FLOOR,-2.75f,.40f,.3f,0,STAND},
{"sand_castle","Sand castle",.55f,K_FL|K_TB,SHAKE,P_DUST,"waves",1.2f,0,"@",0,"Appears in summer",701,831,F_FLOOR,.07f,3.68f,0,0,STAND},
{"bbq_set","Barbecue",.75f,K_FL,SHAKE,P_STEAM,"rustle",1.3f,1,"@",0,"Appears in summer",720,831,F_FLOOR,-1.6f,-3.2f,0,0,STAND},
{"board_game","Board game",1.05f,K_FL|K_TB,HOP,P_NO,"wood",1.3f,0,FREE,ALLY,NOH,1,0,-.83f,.56f},
{"candle","Candle",.75f,FT,SQ,P_STEAM,"tick",1.2f,1,FREE,ALLY,NOH,1,STAND},
{"cat_mug","Cat mug",.68f,FT,SHAKE,P_STEAM,"tick",1,0,FREE,ALLY,NOH,1,STAND},
{"strawberry_milk","Strawberry milk",.75f,FT,SQ,P_HEART,"plop",1.2f,0,FREE,ALLY,NOH,1,STAND},
{"ice_pop","Ice cream",.75f,FT,SHAKE,P_DROP,"plop",1.4f,0,"@",0,"Appears in summer",615,915,F_TABLE,-.40f,.96f,.2f,0,STAND},
{"shell","Seashell",.72f,FT,SHAKE,P_DROP,"waves",1,0,"@",0,"Appears in summer",701,831,F_SILL1,-4.41f,.33f,PI/2,0,STAND},
{"castanets","Castanets",.72f,FT,SHAKE,P_NOTE,"wood",1.5f,0,FREE,ALLY,NOH,1,STAND},
{"microphone","Microphone",.8f,FT,SHAKE,P_NOTE,"twang",1.2f,0,"concert_ok",1,"Play a concert",ALLY,NOH,1,STAND},
{"tuner","Tuner",.7f,FT,SHAKE,P_NOTE,"beep",1.1f,0,"strum",3,"Go to the guitar three times",ALLY,NOH,1,STAND},
{"cat_ears","Cat ears",.85f,FT,HOP,P_HEART,"plop",1.5f,0,"feed",3,"Feed the turtle three times",ALLY,NOH,1,STAND},
{"novel","Novel",.95f,FT,FLUT,P_NO,"rustle",1.2f,0,FREE,ALLY,NOH,1,.18f,-.76f,.63f},
{"textbook","Textbooks",.85f,FT,SHAKE,P_DUST,"rustle",1,0,FREE,ALLY,NOH,1,STAND},
{"memo_pad","Notepad",.9f,FT,FLUT,P_NO,"rustle",1.4f,0,FREE,ALLY,NOH,1,.18f,-.77f,.61f},
{"album","Club album",1,FT,FLUT,P_HEART,"rustle",1,0,"photo",1,"Look through the photos",ALLY,NOH,1,.18f,-.76f,.63f},
{"secret_scores","Secret scores",.95f,FT,FLUT,P_NOTE,"rise",1,0,"concert_ok",4,"Play four concerts",ALLY,NOH,1,.18f,-.76f,.63f},
{"lyrics_card","Lyrics sheet",.9f,FT|K_WA,FLUT,P_NOTE,"rustle",1.5f,0,"bass",2,"Go to the bass twice",ALLY,NOH,1,.18f,-.77f,.61f},
{"papers","Club application",1.5f,FT,FLUT,P_NO,"rustle",1.5f,0,FREE,ALLY,NOH,1,STAND},
{"open_book","Open book",1.6f,FT,FLUT,P_NO,"rustle",1,0,FREE,ALLY,NOH,1,STAND},
{"scary_book","Scary book",.95f,FT,SHAKE,P_NO,"twang",.7f,0,"night",1,"Visit the club at night",ALLY,NOH,1,.18f,-.76f,.63f},
{"phone","Phone",.62f,FT,SHAKE,P_NOTE,"alarm",1,0,FREE,ALLY,NOH,1,STAND},
{"purse","Purse",.75f,FT,SQ,P_STAR,"coin",1,0,FREE,ALLY,NOH,1,STAND},
{"key","Club key",.7f,FT,SHAKE,P_STAR,"coin",1.3f,0,"game_back",3,"Come back from a game three times",ALLY,NOH,1,.03f,-.75f,.67f},
{"club_room_sign","Club sign",1.9f,K_WA|K_TB,FLUT,P_NO,"wood",1,0,FREE,ALLY,F_RIGHT,4.485f,-3.67f,0,0,STAND},
{"uniform","School uniform",1.6f,K_WA,FLUT,P_NO,"rustle",1,0,FREE,ALLY,NOH,0,STAND},
{"casual_clothes","Home T-shirt",1.6f,K_WA,FLUT,P_NO,"rustle",1.1f,0,"morning",2,"Visit twice in the morning",ALLY,NOH,0,STAND},
{"cookies","Cookies",.75f,FT,HOP,P_DUST,"tick",1.3f,0,FREE,ALLY,NOH,1,STAND},
{"taiyaki","Taiyaki",.8f,FT,HOP,P_DUST,"plop",1.1f,0,FREE,ALLY,NOH,1,STAND},
{"rice_cracker","Rice cracker",.7f,FT,SHAKE,P_DUST,"tick",1.6f,0,FREE,101,107,F_TABLE,-.40f,.96f,0,1,.02f,-.96f,.27f},
{"cake_chocolate","Valentine's chocolate",1,FT,SQ,P_HEART,"good",1.2f,0,"@",0,"Appears in February",201,214,F_TABLE,1.21f,.93f,.4f,0,STAND},
{"cake_tart","Fruit tart",1,FT,SQ,P_STAR,"plop",1,0,"drum_free",2,"Tap the drums",ALLY,NOH,1,STAND},
{"cake_strawberry","Birthday cake",1.15f,FT,SQ,P_STAR,"good",1,1,"@",0,"Comes on a member's birthday",9999,9999,F_TABLE,1.60f,.60f,.3f,0,STAND},
{"rule_scroll","Scroll of rules",.75f,FT,SPIN,P_STAR,"rise",1.2f,0,"unlock",10,"Collect ten new things",ALLY,NOH,1,STAND},
{"rule_scroll_play","Rehearsal scroll",1,FT,SPIN,P_NOTE,"rise",1.5f,0,"music_on",2,"Turn on music twice",ALLY,NOH,1,STAND},
{"duster","Duster",.85f,FT,SHAKE,P_DUST,"rustle",1.6f,0,"glass",1,"Tap the aquarium",ALLY,NOH,1,STAND},
{"chalk","Chalk##2",.5f,FT,HOP,P_DUST,"tick",1.8f,0,"board",1,"Draw on the board##2",ALLY,NOH,1,.14f,-.90f,.41f},
{"invitation","Invitation",.8f,FT|K_WA,FLUT,P_HEART,"soft",1.2f,0,"game_back",1,"Come back to the club from a game",ALLY,NOH,1,.18f,-.77f,.61f},
{"train_ticket","Train ticket",.6f,FT|K_WA,FLUT,P_NO,"tick",1.4f,0,"video",1,"Watch a video",ALLY,NOH,1,0,-.91f,.42f},
{"raffle_ticket","Raffle ticket",.6f,FT|K_WA,FLUT,P_STAR,"coin",.9f,0,"feed",1,"Feed the turtle",ALLY,NOH,1,0,-.91f,.42f},
{"id_card","Fan club card",.6f,FT|K_WA,FLUT,P_HEART,"plop",1.6f,0,"photo",3,"Look through the photos three times",ALLY,NOH,1,0,-.97f,.24f},
{"picnic_mat","Picnic mat",1.3f,FT,SQ,P_LEAF,"rustle",.9f,0,"@",0,"Appears in spring",320,430,F_FLOOR,-2.75f,.45f,0,0,0,-.97f,.25f},
{"poster_band","Band poster",1.15f,K_WA,FLUT,P_NOTE,"rustle",1,0,FREE,ALLY,F_BACK,-3.35f,2.35f,0,0,STAND},
{"poster_yui","Poster: Yui",.95f,K_WA,FLUT,P_HEART,"rustle",1.1f,0,FREE,ALLY,NOH,2,STAND},
{"poster_mio","Poster: Mio",.95f,K_WA,FLUT,P_HEART,"rustle",1.1f,0,FREE,ALLY,NOH,2,STAND},
{"poster_ritsu","Poster: Ritsu",.95f,K_WA,FLUT,P_HEART,"rustle",1.1f,0,"drum_free",1,"Tap the drums",ALLY,NOH,2,STAND},
{"poster_tsumugi","Poster: Mugi",.95f,K_WA,FLUT,P_HEART,"rustle",1.1f,0,"giant",1,"Make Mugi laugh five times in a row",ALLY,NOH,2,STAND},
{"poster_azusa","Poster: Azusa",.95f,K_WA,FLUT,P_HEART,"rustle",1.1f,0,"strum",1,"Go to the guitar",ALLY,NOH,2,STAND},
{"poster_scary","Horror poster",1.1f,K_WA,FLUT,P_NO,"twang",.6f,0,"night",3,"Visit the club on three nights",ALLY,NOH,0,STAND},
{"poster_new_members","Newcomers poster",1,K_WA,FLUT,P_NOTE,"good",1,0,"@",0,"Appears in April",401,430,F_RIGHT,4.485f,3.35f,0,0,STAND},
{"doodle_yui","Yui's drawing",.21f,K_WA,FLUT,P_HEART,"rustle",1.4f,0,"@",0,"Comes on 27 November",1127,1127,F_BACK,-3.25f,1.60f,0,0,STAND},
{"doodle_mio","Mio's drawing",.21f,K_WA,FLUT,P_HEART,"rustle",1.4f,0,"@",0,"Comes on 15 January",115,115,F_BACK,-3.25f,1.60f,0,0,STAND},
{"doodle_ritsu","Ritsu's drawing",.21f,K_WA,FLUT,P_HEART,"rustle",1.4f,0,"@",0,"Comes on 21 August",821,821,F_BACK,-3.25f,1.60f,0,0,STAND},
{"doodle_tsumugi","Mugi's drawing",.21f,K_WA,FLUT,P_HEART,"rustle",1.4f,0,"@",0,"Comes on 2 July",702,702,F_BACK,-3.25f,1.60f,0,0,STAND},
{"doodle_azusa","Azusa's drawing",.21f,K_WA,FLUT,P_HEART,"rustle",1.4f,0,"@",0,"Comes on 11 November",1111,1111,F_BACK,-3.25f,1.60f,0,0,STAND},
{"doodle_ui","Ui's drawing",.21f,K_WA,FLUT,P_HEART,"rustle",1.4f,0,"curtain",1,"Move the curtain",ALLY,NOH,0,STAND},
{"doodle_nodoka","Nodoka's note",.21f,K_WA,FLUT,P_NO,"rustle",1.4f,0,"lights_off",1,"Switch off the light in the club",ALLY,NOH,0,STAND},
{"doodle_sawako","Sawako's note",.21f,K_WA,FLUT,P_NO,"rustle",1.4f,0,"girl_drop",1,"Carry someone in your arms",ALLY,NOH,0,STAND}};
static const int ND=sizeof D/sizeof*D;static const char*BN[]={"Yui","Mio","Ritsu","Mugi","Azusa"};static const int BD[]={1127,115,821,702,1111};
// trinket of the day: something with day=1 lands here depending on the date, posters with day=2 go to the walls
static const struct{int sf;float x,y;}SL[]={{F_TABLE,-.40f,.58f},{F_TABLE,1.60f,.58f},{F_TABLE,-.40f,.96f},{F_TABLE,1.21f,.93f},{F_CUP,3.05f,3.54f},{F_CUP,3.66f,3.54f},{F_SILL2,-4.41f,2.3f},{F_AMP2,-1.05f,3.62f},{F_TANK,4.0f,1.65f}},WL[]={{F_BACK,-4.05f,2.2f},{F_RIGHT,3.35f,1.95f}};
struct Th{V3 p,v;float yaw=0,vy=0,lift=0,vz=0,re=-1,op=0,tx=0,gl=-1,hop=0;V3 g0;int sf=0,cnt=0;uint8_t st=0,user=0,open=0,on=0,held=0,isnew=0;};   // st 0 in the box, 1 in the room; p/yaw where it stands, v/vy where it is drawn
static Th a[ND];static bool ready=false,ser=false,dirty=false;static double T=0,dirtyT=0;static int today=-1;static std::map<string,int> evN;static V3 eyeP,dirP,rgt;static float tod_=0;static M4 VP;
struct Pc{V3 p,v;float l,m,s;Col c;int k;};static std::vector<Pc> pc;static float dice=-1;static int diceN=1;
struct Dg{int id=-1;V3 p,v;float yaw=0,vy=0,t=0;int sf=0;uint8_t ok=0,box=0,self=0,key=0;float ox=0,oy=0,x=0,y=0;};static Dg g;   // what is in the hand now
static bool busy=false,carry=false;static float sh=0,scr=0,scrV=0,peek=0;static int sel=0;static string msg;static double msgT=-9;static int pop=-1;static double popT=-9;static std::vector<int> popQ;static int lastTap=-1;static bool shelfDrag=false;static int shelfCand=-1;
struct Ca{int id=-1;V3 to;float yaw=0;int sf=0;double t=0;uint8_t up=0;M4 m;double mt=0;};static Ca ca;
static void say(const string&s){msg=trs(s);msgT=T;}static void touchd(){dirty=true;dirtyT=T;}
static void snd(const char*n,float p=1){voicePlay(platRes(string("snd/p/")+n+".wav"),p);}
// ---- sizes ----
struct Bx{V3 lo,hi;float r=.1f,h=.1f;M4 o;bool in=false;};static Bx bx[ND];
static const Bx&box(int i){Bx&b=bx[i];if(b.in)return b;const Def&d=D[i];b.o=ident();b.lo={-.1f,-.1f,0};b.hi={.1f,.1f,.2f};const chibi::Model*m=propModel(d.n);if(!m)return b;b.in=true;b.lo={m->lo[0],m->lo[1],m->lo[2]};b.hi={m->hi[0],m->hi[1],m->hi[2]};
    if(d.nx||d.ny||d.nz){V3 n=norm({d.nx,d.ny,d.nz}),y=norm(V3{0,0,1}-n*n.z),x=cross(y,n);b.o=M4{{x.x,y.x,n.x,0,x.y,y.y,n.y,0,x.z,y.z,n.z,0,0,0,0,1}};V3 l{9,9,9},h{-9,-9,-9};V3 c=(b.lo+b.hi)*.5f;c=xf(b.o,c);
        float w=(m->hi[0]-m->lo[0])*.5f,q=(m->hi[2]-m->lo[2])*.5f/std::max(.3f,std::sqrt(1-n.z*n.z)),e=strstr(d.n,"board_game")?.02f:strstr(d.n,"novel")||strstr(d.n,"album")||strstr(d.n,"scores")||strstr(d.n,"scary")?.015f:strstr(d.n,"key")?.016f:strstr(d.n,"chalk")?.024f:.006f;l={c.x-w,c.y-q,c.z-e};h={c.x+w,c.y+q,c.z+e};b.o.m[12]=-c.x;b.o.m[13]=-c.y;b.o.m[14]=-l.z;b.lo={-w,-q,0};b.hi={w,q,2*e};}
    else if(D[i].on!=K_WA&&b.lo.z){b.o.m[14]=-b.lo.z;b.hi.z-=b.lo.z;b.lo.z=0;}
    b.r=((b.hi.x-b.lo.x)+(b.hi.y-b.lo.y))*.25f*d.k;b.h=b.hi.z*d.k;return b;}
static bool flat(int i){return D[i].nx||D[i].ny||D[i].nz;}
static bool surf(int s,Sf&o){if(s>=0&&s<NSF){o=SF[s];return true;}int h=s-HOST;if(h<0||h>=ND||a[h].st!=1)return false;const Bx&b=box(h);V3 p=g.id==h?g.p:a[h].p;float yw=g.id==h?g.yaw:a[h].yaw,x=(b.hi.x-b.lo.x)*.5f*D[h].k-.02f,y=(b.hi.y-b.lo.y)*.5f*D[h].k-.02f,q=std::fabs(std::sin(yw));if(q>.2f&&q<.98f)x=y=std::min(x,y);else if(q>=.98f)std::swap(x,y);o={2,p.z+b.h,p.x-x,p.y-y,p.x+x,p.y+y,K_TB,1,D[h].ru};return true;}
static bool hostOf(int i){return!strcmp(D[i].n,"kotatsu")||!strcmp(D[i].n,"bookshelf");}
static int uAx(int ax){return ax==0?1:0;}static float pu(const Sf&s,V3 p){return s.ax==0?p.y:p.x;}static float pv(const Sf&s,V3 p){return s.ax==2?p.y:p.z;}static V3 mk(const Sf&s,float u,float v){return s.ax==2?V3{u,v,s.at}:s.ax==1?V3{u,s.at,v}:V3{s.at,u,v};}
// half width and half height on a wall
static void half(int i,const Sf&s,float&u,float&v){const Bx&b=box(i);if(s.ax==2){u=v=b.r;return;}u=(b.hi.x-b.lo.x)*.5f*D[i].k;v=(flat(i)?b.hi.y-b.lo.y:b.hi.z-b.lo.z)*.5f*D[i].k;if(!strncmp(D[i].n,"doodle",6))u*=.86f;}
static float seg(float x,float y,const float*q){float dx=q[2]-q[0],dy=q[3]-q[1],t=clamp01(((x-q[0])*dx+(y-q[1])*dy)/(dx*dx+dy*dy));return std::hypot(x-q[0]-dx*t,y-q[1]-dy*t);}
static bool fits(int i,int si,float u,float v){Sf s;if(!surf(si,s)||si==HOST+i)return false;float hu,hv;half(i,s,hu,hv);bool host=si>=HOST||si==F_SILL0||si==F_SILL1||si==F_SILL2||si==F_CUP||si==F_AMP1||si==F_AMP2;float mu=s.ax!=2?hu:si==0?hu*.8f:host?0:hu*.6f,mv=s.ax!=2?hv:mu;if(s.kind==K_TB&&hu>.30f)return false;if(si>=HOST&&hostOf(i))return false;if((si==F_SILL0||si==F_SILL1||si==F_SILL2)&&hu>.13f)return false;if(si==F_CUP&&box(i).h>.30f)return false;
    if(u<s.x0+mu||u>s.x1-mu||v<s.y0+mv||v>s.y1-mv)return false;float hh=box(i).h;for(auto&b:BL)if(b.sf==si&&hh>=b.h){float dx=std::max(std::max(b.x0-u,u-b.x1),0.f),dy=std::max(std::max(b.y0-v,v-b.y1),0.f);if(s.ax==2?dx*dx+dy*dy<hu*hu*.55f:dx<hu&&dy<hv)return false;}
    if(si==0&&hh>.05f)for(auto&q:PATH)if(seg(u,v,q)<hu*.8f+.17f)return false;
    for(int j=0;j<ND;j++)if(j!=i&&a[j].st==1&&a[j].sf==si){float x,y;half(j,s,x,y);float U=pu(s,a[j].p)-u,V=pv(s,a[j].p)-v;if(s.ax==2){float q=(x+hu)*.86f;if(U*U+V*V<q*q)return false;}else if(std::fabs(U)<(x+hu)*.94f&&std::fabs(V)<(y+hv)*.94f)return false;}return true;}
static bool nearFit(int i,int si,float&u,float&v,float mx){if(fits(i,si,u,v))return true;for(float r=.04f;r<=mx;r+=r<.3f?.04f:.08f)for(int k=0;k<20;k++){float t=k*PI/10,x=u+std::cos(t)*r,y=v+std::sin(t)*r;if(fits(i,si,x,y)){u=x;v=y;return true;}}return false;}
static void put(int i,int si,float u,float v,float yaw){Sf s;if(!surf(si,s))return;Th&t=a[i];t.st=1;t.sf=si;t.p=mk(s,u,v);t.yaw=yaw;}
static void fallKids(int h){for(int j=0;j<ND;j++)if(a[j].st==1&&a[j].sf==HOST+h){float u=a[h].p.x,v=a[h].p.y;if(nearFit(j,0,u,v,1.2f))put(j,0,u,v,a[j].yaw);else a[j].st=0;}}
static void moveKids(int h,V3 p0,float y0){V3 d=a[h].p-p0;float q=a[h].yaw-y0,c=std::cos(q),s=std::sin(q);for(int j=0;j<ND;j++)if(a[j].st==1&&a[j].sf==HOST+h){V3 r=a[j].p-p0;a[j].p={p0.x+d.x+r.x*c-r.y*s,p0.y+d.y+r.x*s+r.y*c,a[h].p.z+box(h).h};a[j].yaw+=q;Sf f;if(surf(HOST+h,f)){a[j].p.x=std::max(f.x0,std::min(f.x1,a[j].p.x));a[j].p.y=std::max(f.y0,std::min(f.y1,a[j].p.y));}}}
static void toBox(int i,bool user){if(a[i].st!=1)return;a[i].st=0;a[i].user=user;a[i].gl=-1;if(ca.id==i)ca=Ca();if(hostOf(i))fallKids(i);touchd();}
// ---- dates ----
static int md(tm*l){return(l->tm_mon+1)*100+l->tm_mday;}static bool within(int d,int s0,int s1){return s0<=s1?d>=s0&&d<=s1:d>=s0||d<=s1;}
static int bday(int d){for(int i=0;i<5;i++)if(BD[i]==d)return i;return -1;}
static bool season(int i,int d){if(D[i].s0==9999)return bday(d)>=0;return!D[i].s0||within(d,D[i].s0,D[i].s1);}
static uint32_t rnd32(uint32_t&s){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
static void daily(){time_t n=platNow();tm l=*localtime(&n);int d=md(&l);today=l.tm_year*400+l.tm_yday;for(int i=0;i<ND;i++){if(D[i].ev&&D[i].ev[0]=='@'&&season(i,d)&&!a[i].open){a[i].open=1;a[i].isnew=1;}if(!a[i].user&&a[i].st==1&&g.id!=i&&ca.id!=i)a[i].st=0;}
    for(int pass=0;pass<2;pass++)for(int i=0;i<ND;i++)if(a[i].open&&!a[i].user&&!a[i].st&&D[i].hs>=0&&season(i,d)&&(pass==1)==!D[i].s0){Sf s;surf(D[i].hs,s);float u=s.ax==0?D[i].hy:D[i].hx,v=D[i].hy;if(s.ax==0){u=D[i].hy;v=1.85f;}if(nearFit(i,D[i].hs,u,v,.5f))put(i,D[i].hs,u,v,D[i].hyaw);
#ifndef __SWITCH__
        else printf("THINGS: no place %s\n",D[i].n);
#endif
    }
    uint32_t s=(uint32_t)today*2654435761u|1;for(int k=0;k<6;k++)rnd32(s);auto pick=[&](int day,int sf,float x,float y,float yw){int c[ND],m=0;for(int i=0;i<ND;i++)if(D[i].day==day&&a[i].open&&!a[i].user&&!a[i].st&&season(i,d))c[m++]=i;for(int q=0;q<8&&m;q++){int k=rnd32(s)%m,i=c[k];float u=x,v=y;if(nearFit(i,sf,u,v,.08f)){put(i,sf,u,v,yw);return;}c[k]=c[--m];}};
    for(auto&q:SL)if(q.sf==F_TABLE||q.sf==F_CUP||rnd32(s)%3)pick(1,q.sf,q.x,q.y,(q.sf==F_SILL2||q.sf==F_AMP1?PI/2:q.sf==F_TANK?-PI/2:0)+((int)(rnd32(s)%9)-4)*.1f);for(auto&q:WL)pick(2,q.sf,q.x,q.y,((int)(rnd32(s)%5)-2)*.02f);touchd();}
// ---- memory ----
static string pack(){string o="v1 "+std::to_string(today)+"\n";char b[200];for(auto&e:evN){snprintf(b,200,"E %s %d\n",e.first.c_str(),e.second);o+=b;}for(int i=0;i<ND;i++){Th&t=a[i];Sf s{};float u=0,v=0;if(t.st==1&&surf(t.sf,s)){u=pu(s,t.p);v=pv(s,t.p);}snprintf(b,200,"T %s %d %d %d %d %d %d %s %.3f %.3f %.3f\n",D[i].n,t.open,t.st,t.user,t.on,t.isnew,t.sf>=HOST?-1:t.sf,t.sf>=HOST?D[t.sf-HOST].n:"-",u,v,t.yaw);o+=b;}return o;}
static int byName(const char*n){for(int i=0;i<ND;i++)if(!strcmp(D[i].n,n))return i;return -1;}
static void unpack(const string&s){for(int i=0;i<ND;i++){a[i]=Th();a[i].open=!D[i].ev;}evN.clear();today=-1;const char*p=s.c_str();sscanf(p,"v1 %d",&today);struct L{int i,h;float u,v;};std::vector<L> late;while((p=strchr(p,'\n'))&&*++p){char n[40],h[40];int o,st,us,on,nw,sf,c;float u,v,y;if(sscanf(p,"E %39s %d",n,&c)==2)evN[n]=c;else if(sscanf(p,"T %39s %d %d %d %d %d %d %39s %f %f %f",n,&o,&st,&us,&on,&nw,&sf,h,&u,&v,&y)==11){int i=byName(n);if(i<0)continue;Th&t=a[i];t.open=o||!D[i].ev;t.user=us!=0;t.on=on!=0;t.isnew=nw!=0;t.yaw=y;if(st!=1||!t.open)continue;if(sf<0){int q=byName(h);if(q>=0){t.yaw=y;late.push_back({i,q,u,v});}}else if(sf<NSF)put(i,sf,u,v,y);}}
    for(auto&q:late)if(a[q.h].st==1)put(q.i,HOST+q.h,q.u,q.v,a[q.i].yaw);for(int i=0;i<ND;i++)a[i].v=a[i].p,a[i].vy=a[i].yaw;}
static void save(){dirty=false;platStoreSet("things",pack());}
struct Ld{std::atomic<int> st{0};string s;};static std::shared_ptr<Ld> ld;
void thingsInit(){}   // the first thingsUpdate reads the state: things are needed before the rest has loaded
static void start(){if(ld)return;ld=std::make_shared<Ld>();auto l=ld;auto f=[l]{platStoreGet("things",l->s);l->st=1;};if(ser)l->st=2;else if(bgLive)bgRun(f);else f();}
// ---- new ----
static void unlock(int i){if(a[i].open)return;a[i].open=1;a[i].isnew=1;popQ.push_back(i);touchd();}
static void fire(const char*n){int c=++evN[n];for(int i=0;i<ND;i++)if(D[i].ev&&!strcmp(D[i].ev,n)&&c>=D[i].cnt)unlock(i);touchd();}
void thingsEvent(const char*n,int){if(!ready||!strcmp(n,"thing_new")||!strcmp(n,"unlock"))return;static std::map<string,double> lt;string k=n;auto it=lt.find(k);if(it!=lt.end()&&T-it->second<4)return;lt[k]=T;if(!strcmp(n,"morning")||!strcmp(n,"night")){string q=k+"_day";if(evN[q]==today)return;evN[q]=today;}for(auto&d:D)if(d.ev&&!strcmp(d.ev,n)){fire(n);break;}}
// ---- particles ----
static void puff(V3 p,Pt k,int n,float r){static const Col H[]={Col(1,.55f,.65f),Col(1,.72f,.78f)};for(;n--&&pc.size()<110;){Pc q{};q.k=k;q.p=p+V3{R(-r,r),R(-r,r),R(0,r)};q.l=R(.7f,1.3f);q.s=.03f;switch(k){case P_NOTE:q.v={R(-.12f,.12f),R(-.05f,.05f),R(.18f,.32f)};q.c=rand()%2?Col(1,.62f,.70f):Col(.55f,.75f,1);q.s=.11f;break;case P_SNOW:q.v={R(-.35f,.35f),R(-.35f,.2f),R(.3f,.9f)};q.c=Col(1,1,1);q.s=R(.012f,.03f);q.l+=.5f;break;case P_STAR:q.v={R(-.4f,.4f),R(-.3f,.2f),R(.1f,.6f)};q.c=rand()%2?Col(1,.9f,.45f):Col(1,.75f,.85f);q.s=R(.02f,.04f);break;case P_STEAM:q.v={R(-.03f,.03f),0,R(.12f,.22f)};q.c=Col(1,1,1,.35f);q.s=R(.04f,.07f);q.l+=.6f;break;case P_HEART:q.v={R(-.15f,.15f),R(-.08f,.02f),R(.2f,.4f)};q.c=H[rand()%2];q.s=R(.025f,.04f);break;case P_DROP:q.v={R(-.3f,.3f),R(-.3f,.1f),R(.3f,.8f)};q.c=Col(.6f,.85f,1,.8f);q.s=R(.008f,.018f);break;case P_LEAF:q.v={R(-.3f,.3f),R(-.3f,.1f),R(.1f,.4f)};q.c=Col(.55f,.75f,.35f);q.s=.022f;q.l+=.5f;break;default:q.v={R(-.18f,.18f),R(-.15f,.05f),R(.05f,.2f)};q.c=Col(.95f,.88f,.75f,.35f);q.s=R(.02f,.05f);}q.m=q.l;pc.push_back(q);}}
static V3 top(int i){Sf s;return a[i].v+V3{0,0,surf(a[i].sf,s)&&s.ax!=2?0:box(i).h*.8f};}
static void react(int i){Th&t=a[i];t.re=0;t.cnt++;const Def&d=D[i];if(d.tog)t.on=!t.on;bool can=!strcmp(d.n,"candle")||t.sf<0;(void)can;int n=d.pt==P_SNOW?26:d.pt==P_STAR?12:d.pt==P_NOTE?3:d.pt==P_DROP?9:d.pt==P_STEAM?4:6;if(!(d.pt==P_STEAM&&d.tog&&t.on))puff(top(i),d.pt,n,box(i).r*.6f);if(!strcmp(d.n,"board_game")){dice=0;diceN=1+rand()%6;}platSound(d.tog?S_TOGGLE:S_POP);snd(d.snd,d.pit*R(.96f,1.05f));if(a[i].isnew){a[i].isnew=0;touchd();}if(d.tog)touchd();}
// ---- where it is drawn ----
static M4 yawM(float y){float c=std::cos(y),s=std::sin(y);return M4{{c,s,0,0,-s,c,0,0,0,0,1,0,0,0,0,1}};}static M4 rotX(float q){float c=std::cos(q),s=std::sin(q);return M4{{1,0,0,0,0,c,s,0,0,-s,c,0,0,0,0,1}};}static M4 rotY(float q){float c=std::cos(q),s=std::sin(q);return M4{{c,0,-s,0,0,1,0,0,s,0,c,0,0,0,0,1}};}static M4 sc(float x,float y,float z){return M4{{x,0,0,0,0,y,0,0,0,0,z,0,0,0,0,1}};}static M4 tr(V3 p){M4 m=ident();m.m[12]=p.x;m.m[13]=p.y;m.m[14]=p.z;return m;}
static M4 wallB(const Sf&s,V3 p){V3 n=s.ax==0?V3{s.sg,0,0}:V3{0,s.sg,0},Y=n*-1,Z{0,0,1};return basis(cross(Y,Z),Y,Z,p);}
static M4 matOf(int i,V3 p,float yaw,int sf,float lift,float sway,float op){Sf s;const Bx&b=box(i);float k=D[i].k*(.55f+.45f*op),sx=1,sz=1,rx=0,ry=sway,z=lift,yw=yaw,t=a[i].re;bool wall=surf(sf,s)&&s.ax!=2;
    if(t>=0){float e=std::exp(-t*3.6f);switch(D[i].re){case HOP:z+=.13f*std::fabs(std::sin(t*7.5f))*std::exp(-t*2.4f);sz=1+.12f*std::sin(t*15)*e;break;case SQ:sz=1-.30f*std::sin(t*17)*e;sx=1/std::sqrt(sz);break;case SHAKE:ry+=.13f*std::sin(t*24)*e;break;case SPIN:yw+=2*PI*smooth(t/.95f);z+=.05f*std::sin(PI*clamp01(t/.95f));break;case HIDE:{float q=smooth(t*7)*(1-smooth((t-2.1f)/.7f));sz=1-.36f*q;sx=1-.10f*q;if(t<2.1f&&t>.3f)ry+=.02f*std::sin(t*30)*q;}break;case FLUT:if(wall)ry+=.10f*std::sin(t*13)*e;else{z+=.06f*std::sin(PI*clamp01(t*2.2f));rx=.22f*std::sin(t*15)*e;}break;case RING:ry+=.035f*std::sin(t*62)*std::exp(-t*2.2f);break;}}
    M4 S=sc(k*sx,k*sx,k*sz);if(wall){V3 n=s.ax==0?V3{s.sg,0,0}:V3{0,s.sg,0};M4 W=mul(wallB(s,p+n*(.004f+lift)),rotY(yw*-1+ry));if(flat(i))return mul(mul(W,mul(S,rotX(PI/2))),b.o);V3 c=(b.lo+b.hi)*-.5f;c.y=-b.hi.y;return mul(mul(W,S),tr(c));}
    return mul(mul(mul(tr(p+V3{0,0,z}),yawM(yw)),mul(rotX(rx),rotY(ry))),mul(S,b.o));}
static bool shown(int i){return a[i].st==1||a[i].op>.01f||g.id==i;}
// ---- choosing the plane under the finger ----
static bool allow(int i,int si){Sf s;return surf(si,s)&&(D[i].on&s.kind);}
static bool aim(int i,float X,float Y,int&si,V3&o,bool loose){float bd=1e9;bool ok=false;auto tryS=[&](int q){Sf s;if(!allow(i,q)||q==HOST+i||!surf(q,s))return;V3 p;if(!rayPlane(VP,X,Y,s.ax,s.at,p))return;if(s.ax!=2){float e=s.ax==0?eyeP.x-s.at:eyeP.y-s.at;if(e*s.sg<=0)return;}float u=pu(s,p),v=pv(s,p),m=loose?.5f:q==0?0:.06f;if(u<s.x0-m||u>s.x1+m||v<s.y0-m||v>s.y1+m)return;u=std::max(s.x0,std::min(s.x1,u));v=std::max(s.y0,std::min(s.y1,v));p=mk(s,u,v);V3 e=p-eyeP;float d=dot(e,e);if(d<bd){bd=d;si=q;o=p;ok=true;}};for(int q=0;q<NSF;q++)tryS(q);for(int j=0;j<ND;j++)if(hostOf(j)&&a[j].st==1&&!hostOf(i))tryS(HOST+j);if(!ok&&!loose)return aim(i,X,Y,si,o,true);return ok;}
static void check(){Sf s;g.ok=surf(g.sf,s)&&fits(g.id,g.sf,pu(s,g.p),pv(s,g.p));}
static float faceYaw(){return std::atan2(eyeP.x-g.p.x,-(eyeP.y-g.p.y));}
static void take(int i,bool box_,float X,float Y){Th&t=a[i];g=Dg();g.id=i;g.box=box_;g.x=X;g.y=Y;t.isnew=0;if(!box_){g.p=t.p;g.v=t.v;g.yaw=t.yaw;g.vy=t.vy;g.sf=t.sf;t.gl=-1;}else{int q=-1;V3 o;if(!aim(i,X,Y,q,o,false)){q=D[i].on&K_FL?0:D[i].on&K_WA?F_BACK:F_TABLE;Sf s;surf(q,s);o=mk(s,(s.x0+s.x1)/2,(s.y0+s.y1)/2);}g.p=g.v=o;g.sf=q;Sf s;surf(q,s);g.yaw=g.vy=s.ax==2?std::round(faceYaw()/(PI/4))*(PI/4):0;}check();platSound(S_FOCUS);platRumble();roomEvent("thing_grab",i);}
static void land(int i,int sf,V3 p,float yaw,bool from){Th&t=a[i];V3 p0=t.p;float y0=t.yaw;bool was=t.st==1;t.st=1;t.user=1;t.sf=sf;t.p=p;t.yaw=yaw;if(from){t.v=g.v;t.vy=g.vy;t.op=std::max(t.op,.9f);t.lift=std::max(.02f,g.t<.05f?.02f:.12f);t.vz=0;t.hop=1;}if(was&&hostOf(i))moveKids(i,p0,y0);touchd();}
static bool drop(){int i=g.id;if(i<0)return true;Sf s;surf(g.sf,s);float u=pu(s,g.p),v=pv(s,g.p);bool toB=!g.key&&g.y>(busy||g.t>.25f?618:9999);
    if(toB){bool w=a[i].st==1;V3 at=g.v;g.id=-1;if(w){toBox(i,true);say(string(tr(D[i].ru))+tr(": in the box"));}else a[i].op=0;puff(at,P_STAR,5,.1f);platSound(S_POP);snd("wood",.8f);sel=i;return true;}
    if(!nearFit(i,g.sf,u,v,g.key?.5f:.9f)){platSound(S_EDGE);say(tr("It won't fit here"));if(g.key)return false;if(a[i].st==1){a[i].v=g.v;a[i].hop=0;}g.id=-1;return true;}
    V3 to=mk(s,u,v);if(carry&&a[i].st==1){Dg q=g;g.id=-1;if(lifeCarry(i,a[i].p,to,q.yaw)){ca=Ca();ca.id=i;ca.to=to;ca.yaw=q.yaw;ca.sf=q.sf;ca.t=T;say(tr("They'll carry it now"));}else{V3 v0=a[i].v;float y0=a[i].vy;g=q;land(i,q.sf,to,q.yaw,false);g.id=-1;a[i].v=v0;a[i].vy=y0;a[i].g0=v0;a[i].gl=0;say(tr("Everyone is busy, it goes by itself"));}platSound(S_OK);return true;}
    land(i,g.sf,to,g.yaw,true);g.id=-1;roomEvent("thing_drop",i);return true;}
static void turn(int i,float d){Sf s;bool w=surf(g.id==i?g.sf:a[i].sf,s)&&s.ax!=2;float&y=g.id==i?g.yaw:a[i].yaw;float y0=y;if(w){float q=std::round(y/.1f)*.1f+(d>0?.1f:-.1f);if(q>.25f)q=-.2f;if(q<-.25f)q=.2f;y=q;}else y+=d;if(g.id!=i){a[i].user=1;if(hostOf(i))moveKids(i,a[i].p,y0);touchd();}else check();platSound(S_KNOB);}
// ---- hit test ----
static bool rectOf(int i,float&x0,float&y0,float&x1,float&y1,float&w){const Bx&b=box(i);Sf s;M4 m=matOf(i,a[i].v,a[i].vy,a[i].sf,a[i].lift,0,1);V3 lo=b.lo,hi=b.hi;if(flat(i)){m=mul(m,inv(b.o));}x0=y0=1e9;x1=y1=-1e9;for(int k=0;k<8;k++){float x,y;if(!toScreen(VP,xf(m,{k&1?hi.x:lo.x,k&2?hi.y:lo.y,k&4?hi.z:lo.z}),x,y))return false;x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);}V3 e=a[i].v-eyeP;w=dot(e,e);(void)s;return x1>0&&x0<1280&&y1>0&&y0<720;}
static int hit(float X,float Y,float pad){int r=-1;float bw=1e9;for(int i=0;i<ND;i++)if(a[i].st==1&&a[i].op>.5f&&!a[i].held){float x0,y0,x1,y1,w;if(!rectOf(i,x0,y0,x1,y1,w))continue;float px=std::max(pad,(44-(x1-x0))/2),py=std::max(pad,(44-(y1-y0))/2);if(X<x0-px||X>x1+px||Y<y0-py||Y>y1+py)continue;w+=.3f*std::hypot((X-(x0+x1)/2)/(x1-x0+20),(Y-(y0+y1)/2)/(y1-y0+20));if(w<bw){bw=w;r=i;}}return r;}
// ---- box ----
static const float CW=116,SY=556;static std::vector<int> lst;static void listUp(){static uint32_t was=0;uint32_t h=1;for(auto&t:a)h=h*31+t.open;if(h==was&&!lst.empty())return;was=h;lst.clear();for(int q=0;q<2;q++)for(int i=0;i<ND;i++)if((a[i].open==0)==(q==1))lst.push_back(i);}
static int posOf(int i){for(size_t k=0;k<lst.size();k++)if(lst[k]==i)return(int)k;return 0;}
static float maxScr(){return std::max(0.f,lst.size()*CW-1280+40);}
static void center(int i){float w=posOf(i)*CW-640+CW/2+20;scrV=0;peek=std::max(0.f,std::min(maxScr(),w));}
static int cellAt(float X,float Y){if(!busy||g.id>=0||Y<SY+4)return -1;int k=(int)std::floor((X-20+scr)/CW);return k>=0&&k<(int)lst.size()?lst[k]:-1;}
static const float BX[3]={24,60,0};
void thingsOpen(){busy=true;listUp();carry=false;int n=-1;for(int i:lst)if(a[i].isnew){n=i;break;}if(n>=0)sel=n;else if(!a[sel].open)sel=lst[0];center(sel);scr=peek;platSound(S_OPEN);snd("door",1.2f);}
static void shut(){if(g.id>=0){if(a[g.id].st!=1)a[g.id].op=0;g.id=-1;}busy=false;carry=false;platSound(S_BACK);}
bool thingsBusy(){return busy||g.id>=0;}
static bool iconHit(float X,float Y){return X<92&&Y>650;}
bool thingsTap(const M4&vp,float X,float Y){VP=vp;if(!ready)return false;if(busy){if(g.id>=0&&g.key){int q;V3 o;if(aim(g.id,X,Y,q,o,false)){g.p=o;g.sf=q;check();}return true;}
        if(Y>SY-58&&Y<SY){if(X>1092){shut();return true;}if(X>846){carry=!carry;platSound(S_TOGGLE);say(carry?tr("Drag a thing: a girl will carry it"):tr("You place it yourself"));return true;}if(a[sel].st==1&&X>712&&X<=838){toBox(sel,true);platSound(S_POP);snd("wood",.8f);return true;}}
        int c=cellAt(X,Y);if(c>=0){sel=c;if(!a[c].open){platSound(S_EDGE);say(D[c].how);}else{platSound(S_FOCUS);a[c].isnew=0;if(a[c].st==1&&hit(X,Y,0)!=c)a[c].re=0;}return true;}if(Y>SY)return true;}
    else if(iconHit(X,Y)){thingsOpen();return true;}
    int i=hit(X,Y,6);if(i<0){lastTap=-1;return false;}if(tc.dbl&&lastTap==i){turn(i,PI/4);a[i].hop=.6f;lastTap=-1;return true;}lastTap=i;sel=i;if(busy)center(i);react(i);return true;}
bool thingsGrab(const M4&vp,float X,float Y){VP=vp;if(!ready||g.id>=0)return false;int c=cellAt(X,Y);if(c>=0){if(!a[c].open)return false;shelfCand=-1;take(c,a[c].st!=1,X,Y-90);g.y=Y;if(a[c].st==1){int q;V3 o;if(aim(c,X,Y-90,q,o,false)){g.p=g.v=o;g.sf=q;}}g.ox=0;g.oy=-70;sel=c;return true;}
    if(busy&&Y>SY-58)return false;int i=hit(X,Y,4);if(i<0||ca.id==i)return false;take(i,false,X,Y);float x,y;if(toScreen(VP,g.p,x,y)){g.ox=x-X;g.oy=y-Y;}sel=i;return true;}
void thingsDrag(const M4&vp,float X,float Y){VP=vp;if(g.id<0)return;g.x=X;g.y=Y;int q;V3 o;if(aim(g.id,X+g.ox,Y+g.oy,q,o,false)){if(q!=g.sf){Sf s,z;surf(q,s);surf(g.sf,z);if(s.ax!=z.ax)g.yaw=s.ax==2?std::round(faceYaw()/(PI/4))*(PI/4):0;}g.p=o;g.sf=q;}check();}
void thingsDrop(){if(g.id>=0)drop();}
static bool inView(V3 p){float x,y;return toScreen(VP,p,x,y)&&x>60&&x<1220&&y>50&&y<650;}
static void place0(){int q;V3 o;for(float Y:{430.f,330.f,540.f,230.f})if(aim(g.id,640,Y,q,o,false)&&inView(o)){Sf s;surf(q,s);float u=pu(s,o),v=pv(s,o);if(nearFit(g.id,q,u,v,1)&&inView(mk(s,u,v)))o=mk(s,u,v);g.p=o;g.sf=q;break;}Sf s;surf(g.sf,s);g.yaw=s.ax==2?std::round(faceYaw()/(PI/4))*(PI/4):0;check();}
bool thingsKey(uint32_t&k){if(!busy)return false;VP=gfxVP().m[15]==1&&false?VP:VP;
    if(g.id>=0){if(!g.key)return true;if(k&(B_ZL|B_ZR)){k=k&B_ZL?B_L:B_R;g.t=-1;return false;}
        if(k&B_B){int i=g.id;g.id=-1;if(a[i].st!=1)a[i].op=0;else a[i].v=a[i].p;platSound(S_BACK);return true;}if(k&B_Y){int i=g.id;g.id=-1;if(a[i].st==1)toBox(i,true);else a[i].op=0;platSound(S_POP);snd("wood",.8f);return true;}
        if(k&B_L)turn(g.id,-PI/8);if(k&B_R)turn(g.id,PI/8);
        if(k&B_X){int c[NSF+4],n=0,cu=-1;for(int q=0;q<NSF+ND&&n<NSF+4;q++){int s=q<NSF?q:HOST+q-NSF;Sf f;if((q>=NSF&&(!hostOf(q-NSF)||hostOf(g.id)))||!allow(g.id,s)||!surf(s,f))continue;float u=pu(f,g.p),v=pv(f,g.p),x=(f.x0+f.x1)/2,y=(f.y0+f.y1)/2;(void)u;(void)v;bool see=false;for(float A:{.5f,.2f,.8f})for(float B:{.5f,.2f,.8f})if(!see){float U=mixf(f.x0,f.x1,A),V=mixf(f.y0,f.y1,B);if(inView(mk(f,U,V))&&(f.ax==2||(f.ax==0?(eyeP.x-f.at):(eyeP.y-f.at))*f.sg>0)&&nearFit(g.id,s,U,V,.7f)&&inView(mk(f,U,V))){see=true;x=U;y=V;}}if(!see&&s!=g.sf)continue;if(s==g.sf)cu=n;c[n++]=s;}if(n>1){int s=c[(cu+1)%n];Sf f,z;surf(s,f);surf(g.sf,z);for(float A:{.5f,.2f,.8f,.35f,.65f})for(float B:{.5f,.2f,.8f}){float U=mixf(f.x0,f.x1,A),V=mixf(f.y0,f.y1,B);if(nearFit(g.id,s,U,V,.7f)&&inView(mk(f,U,V))){g.p=mk(f,U,V);g.sf=s;goto got;}}got:if(f.ax!=z.ax)g.yaw=f.ax==2?std::round(faceYaw()/(PI/4))*(PI/4):0;check();platSound(S_ZONE);say(f.name);}else platSound(S_EDGE);return true;}
        if(k&15){Sf s;surf(g.sf,s);V3 o=g.p,r=rgt,f=norm(V3{dirP.x,dirP.y,0});float h=(k&B_RIGHT?1:0)-(k&B_LEFT?1:0),v=(k&B_UP?1:0)-(k&B_DOWN?1:0),st=s.kind==K_FL?.12f:.07f;V3 d=s.ax==2?r*h+f*v:(s.ax==1?V3{r.x>0?h:-h,0,v}:V3{0,r.y>0?h:-h,v});V3 n=g.p+d*st;float U=std::max(s.x0,std::min(s.x1,pu(s,n))),V=std::max(s.y0,std::min(s.y1,pv(s,n)));n=mk(s,U,V);if(!inView(n)&&inView(o))platSound(S_EDGE);else{g.p=n;platSound(S_FOCUS);}check();}
        if(k&B_A)drop();return true;}
    listUp();int n=(int)lst.size(),c=posOf(sel);if(k&B_B){shut();return true;}if(k&(B_ZL|B_ZR)){k=k&B_ZL?B_L:B_R;return false;}if(k&(B_L|B_R))return false;
    if(k&(B_LEFT|B_RIGHT)){sel=lst[(c+(k&B_RIGHT?1:n-1))%n];center(sel);platSound(S_FOCUS);}
    if(k&(B_UP|B_DOWN)){float bx=k&B_UP?1e9:1e9;int b=-1;float cx=-1,x0,y0,x1,y1,w;if(a[sel].st==1&&rectOf(sel,x0,y0,x1,y1,w))cx=(x0+x1)/2;for(int pass=0;pass<2&&b<0;pass++)for(int i=0;i<ND;i++)if(i!=sel&&a[i].st==1&&rectOf(i,x0,y0,x1,y1,w)&&(y0+y1)/2<SY-40){float x=(x0+x1)/2;float q=k&B_UP?x-cx:cx-x;if(pass)q+=2000;if(q>0&&q<bx){bx=q;b=i;}}if(b>=0){sel=b;center(b);platSound(S_FOCUS);}else platSound(S_EDGE);}
    if(k&B_X){carry=!carry;platSound(S_TOGGLE);say(carry?tr("A girl will carry it"):tr("You place it yourself"));}
    if((k&B_Y)&&a[sel].st==1){toBox(sel,true);platSound(S_POP);snd("wood",.8f);}
    if(k&B_A){if(!a[sel].open){platSound(S_EDGE);say(D[sel].how);}else{bool in=a[sel].st==1&&inView(a[sel].p);take(sel,a[sel].st!=1,640,420);g.key=1;if(!in)place0();else if(a[sel].st==1){V3 q=g.p;(void)q;}}}
    return true;}
// ---- every frame ----
static const char*mdl(int i){return a[i].on||strcmp(D[i].n,"candle")?D[i].n:"candle_off";}
static float wrap(float d){while(d>PI)d-=2*PI;while(d<-PI)d+=2*PI;return d;}
void thingsUpdate(double now,float dt,V3 eye,V3 dir,float tod){T=now;eyeP=eye;dirP=dir;rgt=norm(cross(dir,{0,0,1}));tod_=tod;start();if(!ready){int s=ld->st;if(!s||!propModel("table"))return;if(s==1)unpack(ld->s);ready=true;}
    {static double ck=-99;if(now-ck>20||now<ck){ck=now;time_t n=platNow();tm l=*localtime(&n);if(l.tm_year*400+l.tm_yday!=today)daily();if(l.tm_hour>=21||l.tm_hour<4)thingsEvent("night",0);else if(l.tm_hour>=5&&l.tm_hour<10)thingsEvent("morning",0);}}
    {static bool gi=false;bool q=giant.k>3&&giant.cam>.5f;if(q&&!gi)thingsEvent("giant",0);gi=q;}
    if(pop<0&&!popQ.empty()){pop=popQ[0];popQ.erase(popQ.begin());popT=now;roomEvent("thing_new",pop);int c=0;for(int i=0;i<ND;i++)c+=D[i].ev&&D[i].ev[0]!='@'&&a[i].open;if(c>=10)for(int i=0;i<ND;i++)if(D[i].ev&&!strcmp(D[i].ev,"unlock"))unlock(i);}if(pop>=0&&now-popT>4.2)pop=-1;
    sh+=((busy&&g.id<0?1.f:0)-sh)*std::min(1.f,dt*11);if(busy){listUp();if(tc.down&&g.id<0&&tc.y>SY){shelfDrag=true;shelfCand=cellAt(tc.x,tc.y);}if(tc.on&&shelfDrag&&g.id<0){if(shelfCand>=0&&a[shelfCand].open&&tc.y0-tc.y>34&&std::fabs(tc.x-tc.x0)<(tc.y0-tc.y)*1.6f){int c=shelfCand;shelfCand=-1;shelfDrag=false;take(c,a[c].st!=1,tc.x,tc.y-70);g.self=1;g.ox=0;g.oy=-70;sel=c;}else if(tc.drag){scr-=tc.dx;peek=scr;scrV=-tc.vx;if(std::fabs(tc.x-tc.x0)>40)shelfCand=-1;}}else if(!tc.on){if(shelfDrag&&g.id<0){shelfDrag=false;peek=scr+scrV*.22f;}peek=std::max(0.f,std::min(maxScr(),peek));scr+=(peek-scr)*std::min(1.f,dt*9);}}
    if(g.id>=0){g.t+=dt;if(g.self){if(tc.on&&(tc.dx||tc.dy))thingsDrag(VP,tc.x,tc.y);if(tc.up||!tc.on)drop();}else if(g.key&&g.t>=-.1f&&g.t<.1f&&!inView(g.p))place0();if(g.key&&g.t<0)g.t=std::max(g.t-dt*.0f,-1.f);}
    if(g.id>=0){V3 o=g.v;g.v=g.v+(g.p-g.v)*std::min(1.f,dt*16);g.vy+=wrap(g.yaw-g.vy)*std::min(1.f,dt*14);Th&t=a[g.id];float vx=dt>0?dot(g.v-o,rgt)/dt:0;t.tx+=(std::max(-.35f,std::min(.35f,vx*.22f))-t.tx)*std::min(1.f,dt*8);t.op+=(1-t.op)*std::min(1.f,dt*12);}
    int req=0;for(int i=0;i<ND;i++){Th&t=a[i];if(t.re>=0){t.re+=dt;if(t.re>3)t.re=-1;}if(g.id==i&&!(carry&&t.st==1))continue;if(t.st!=1&&t.op<=0){continue;}
        bool rd=propReady(mdl(i));if(!rd)req++;t.op+=((t.st==1&&rd?1.f:0)-t.op)*std::min(1.f,dt*9);if(t.op<.01f&&t.st!=1){t.op=0;continue;}if(t.st!=1)continue;if(t.op<.03f){t.v=t.p;t.vy=t.yaw;}
        t.tx*=1-std::min(1.f,dt*5);t.vy+=wrap(t.yaw-t.vy)*std::min(1.f,dt*12);if(t.gl>=0){t.gl+=dt*.7f;float q=smooth(t.gl);t.v=mix(t.g0,t.p,q);t.lift=.05f*std::sin(PI*clamp01(t.gl))*(1+.2f*std::sin(t.gl*30));if(t.gl>=1){t.gl=-1;t.lift=0;t.hop=.6f;snd("wood");}}
        else{t.v=t.v+(t.p-t.v)*std::min(1.f,dt*18);if(t.lift>0||t.vz>0){Sf s;bool w=surf(t.sf,s)&&s.ax!=2;t.vz-=(w?3.f:7.f)*dt;t.lift+=t.vz*dt;if(t.lift<=0){t.lift=0;if(t.vz<-.35f){if(t.hop>=1){t.hop=.5f;platSound(S_STEP);snd("wood",box(i).r>.2f?.75f:1.1f);if(!w)puff(t.p,P_DUST,4,box(i).r);}t.vz=-t.vz*(w?0:.42f);}else t.vz=0;}}}
        if(ca.id==i&&t.held&&now-ca.mt>1.5){V3 p=ca.to;float y=ca.yaw;thingPut(i,p,y);}
        if(t.on&&(int)(now*60)%50==0&&rand()%2){if(!strcmp(D[i].n,"radio"))puff(top(i),P_NOTE,1,.08f);else if(!strcmp(D[i].n,"bbq_set"))puff(top(i),P_STEAM,1,.2f);}}
    (void)req;if(ca.id>=0&&!ca.up&&now-ca.t>45){int i=ca.id;Ca c=ca;ca=Ca();V3 v0=a[i].v;land(i,c.sf,c.to,c.yaw,false);a[i].v=v0;a[i].g0=v0;a[i].gl=0;}
    for(size_t i=pc.size();i--;){Pc&q=pc[i];q.l-=dt;if(q.k==P_SNOW||q.k==P_DROP||q.k==P_STAR)q.v.z-=(q.k==P_STAR?.9f:2.6f)*dt;if(q.k==P_LEAF){q.v.z-=.7f*dt;q.p.x+=std::sin(q.l*9)*dt*.15f;}if(q.k==P_NOTE)q.p.x+=std::sin(q.l*5)*dt*.12f;q.p=q.p+q.v*dt;if(q.p.z<.02f){q.p.z=.02f;q.v={0,0,0};}if(q.l<=0){pc[i]=pc.back();pc.pop_back();}}
    if(dice>=0){dice+=dt;if(dice>4)dice=-1;}
    // not in the room and the box is closed: unload the picture, one at a time. Tea, instruments and other things in the girls' hands are kept by life.cpp
    if(!busy&&pop<0){static double ft=0;static int f=0;if(now-ft>.4||now<ft){ft=now;for(int q=0;q<ND;q++){f=(f+1)%ND;static const char*K[]={"cake_strawberry","cake_chocolate","cake_tart","cookies","taiyaki","castanets","tuner","microphone","lyrics_card","open_book","cat_ears"};bool kp=shown(f)||(!strcmp(D[f].n,"candle")&&a[byName("cake_strawberry")].st==1);for(auto k:K)kp=kp||!strcmp(k,D[f].n);if(!kp){propFree(D[f].n);if(!strcmp(D[f].n,"candle"))propFree("candle_off");if(q>8)break;}}}}
    if(dirty&&now-dirtyT>1)save();}
static int cakeI(){static int i=byName("cake_strawberry");return i;}
void thingsDraw(const M4&vp,V3 eye,Col L){VP=vp;if(!ready||gfxMuted())return;for(int i=0;i<ND;i++){Th&t=a[i];bool dr=g.id==i,gh=dr&&carry&&t.st==1;if(t.st==1||(t.op>.02f&&!dr)){if(!dr||gh){if(t.op<.02f)continue;M4 m=ca.id==i&&t.held?ca.m:matOf(i,t.v,t.vy,t.sf,t.lift,t.tx,t.op);propDraw(vp,mdl(i),m,L,1);if(i==cakeI())propDraw(vp,a[i].on?"candle_off":"candle",mul(m,M4{{.42f,0,0,0,0,.42f,0,0,0,0,.42f,0,-.02f,.01f,.105f,1}}),L,1);}}
        if(dr&&propReady(D[i].n)){float bob=std::sin((float)T*4.2f)*.012f;Sf s;bool w=surf(g.sf,s)&&s.ax!=2;propDraw(vp,D[i].n,matOf(i,g.v,g.vy,g.sf,(w?.06f:.10f)+bob,t.tx+.04f*std::sin((float)T*3.1f),1),gh?Col(1.15f,1,1.05f):Col(L.r*1.08f,L.g*1.08f,L.b*1.08f),gh?.55f:1);}}glDisable(GL_BLEND);(void)eye;}
static void shade(int i,V3 p,int sf,float lift,float al){Sf s;if(!surf(sf,s))return;const Bx&b=box(i);if(s.ax!=2)return;float r=b.r*(1+lift*1.2f)*1.35f,o=.50f*al/(1+lift*5);if(b.h<.05f)o*=.6f;V3 q=p;q.z=s.at+(sf==0?.018f:.004f);quad3(basis({1,0,0},{0,1,0},{0,0,1},q+V3{.02f,.01f,0}),-r,-r*.85f,r,r*.85f,tBlob.id,Col(.06f,.02f,.02f,o));}
static void cube(V3 c,float h,const M4&r,Col L,int n){static const int F[6][3]={{0,1,2},{0,1,-2},{1,2,0},{1,2,-0},{2,0,1},{2,0,-1}};static const int P[7]={0,0x010,0x101,0x111,0x505,0x515,0x707};(void)F;(void)P;V3 A[3]={{r.m[0],r.m[1],r.m[2]},{r.m[4],r.m[5],r.m[6]},{r.m[8],r.m[9],r.m[10]}};int opp=7-n,s1=n==1||n==6?2:1,s2=0;for(int q=1;q<=6;q++)if(q!=n&&q!=opp&&q!=s1&&q!=7-s1){s2=q;break;}int val[6]={n,opp,s1,7-s1,s2,7-s2};for(int f=0;f<6;f++){int ax=(f/2+2)%3;V3 N=A[ax]*(f&1?-1.f:1.f),U=A[(ax+1)%3],V=cross(N,U);if(dot(N,eyeP-c)<=0)continue;float k=.80f+.22f*N.z-.08f*N.x;M4 m=basis(U,V,N,c+N*h);quad3(m,-h,-h,h,h,tWhite.id,Col(.98f*k*L.r,.96f*k*L.g,.92f*k*L.b));int v=val[f];float e=h*.52f;m=basis(U,V,N,c+N*(h+.0006f));auto dot_=[&](float x,float y){float z=h*(v==1?.34f:.22f);quad3(m,x-z,y-z,x+z,y+z,tBlob.id,v==1?Col(.8f,.12f,.16f):Col(.1f,.08f,.1f));quad3(m,x-z*.7f,y-z*.7f,x+z*.7f,y+z*.7f,tBlob.id,v==1?Col(.8f,.12f,.16f):Col(.1f,.08f,.1f));};if(v&1)dot_(0,0);if(v>1){dot_(-e,-e);dot_(e,e);}if(v>3){dot_(-e,e);dot_(e,-e);}if(v==6){dot_(-e,0);dot_(e,0);}}}
static void flame(V3 p,V3 r,V3 u,float k){float f=1+.12f*std::sin((float)T*17+p.x*9)+.07f*std::sin((float)T*29);M4 m=basis(r,{0,0,1},cross(r,{0,0,1}),p);quad3(basis(r,u,cross(r,u),p+V3{0,0,.03f*k}),-.16f*k,-.16f*k,.16f*k,.16f*k,tBlob.id,Col(1,.62f,.22f,.42f*f),M_ADD);quad3(m,-.016f*k,-.012f*k,.016f*k,.058f*k*f,tBlob.id,Col(1,.62f,.15f),M_ADD);quad3(m,-.009f*k,-.006f*k,.009f*k,.036f*k*f,tBlob.id,Col(1,1,.8f),M_ADD);}
void thingsProps(const M4&vp,V3 r,V3 u,Col L){if(!ready)return;for(int i=0;i<ND;i++){Th&t=a[i];bool dr=g.id==i,gh=dr&&carry&&t.st==1;if((t.st==1||t.op>.02f)&&(!dr||gh)&&!t.held)shade(i,t.v,t.sf,t.lift,t.op);if(dr){shade(i,g.v,g.sf,.12f,1);}
        // chalk drawings: on a dark sheet, otherwise white lines on a white wall are invisible
        if(!strncmp(D[i].n,"doodle",6)&&(t.st==1||dr)){Sf s;V3 p=dr?g.v:t.v;int sf=dr?g.sf:t.sf;if(surf(sf,s)&&s.ax!=2){M4 m=matOf(i,p,dr?g.vy:t.vy,sf,dr?.06f+std::sin((float)T*4.2f)*.012f:t.lift,dr?t.tx+.04f*std::sin((float)T*3.1f):t.tx,1);V3 X{m.m[0],m.m[1],m.m[2]},Z{m.m[8],m.m[9],m.m[10]},Y{m.m[4],m.m[5],m.m[6]};M4 q=basis(X,Z,Y*-1,xf(m,{0,.018f,0}));depth(true,true);quad3(q,-1.0f,-.56f,1.0f,.56f,tWhite.id,Col(.90f*L.r,.86f*L.g,.78f*L.b));q=basis(X,Z,Y*-1,xf(m,{0,.010f,0}));quad3(q,-.95f,-.51f,.95f,.51f,tWhite.id,Col(.13f*L.r,.30f*L.g,.23f*L.b));q=basis(X,Z,Y*-1,xf(m,{0,.002f,0}));quad3(q,-.09f,.47f,.09f,.65f,tBlob.id,Col(.90f,.25f,.32f));quad3(q,-.05f,.51f,.05f,.61f,tBlob.id,Col(1,.6f,.62f));depth(true,false);}}
        if(t.st!=1||t.op<.5f||dr)continue;const char*n=D[i].n;if(!strcmp(n,"candle")&&t.on){flame(t.v+V3{0,0,t.lift+box(i).h*.93f},r,u,.9f);}
        else if(i==cakeI()){M4 m=matOf(i,t.v,t.vy,t.sf,t.lift,t.tx,1);if(!t.on)flame(xf(m,{-.02f,.01f,.21f}),r,u,.5f);time_t w=platNow();tm l=*localtime(&w);int b=bday(md(&l));if(b>=0&&t.sf==F_TABLE){M4 c=basis({1,0,0},norm(V3{0,.35f,1}),norm(V3{0,-1,.35f}),t.v+V3{0,-.17f,0});depth(true,true);quad3(c,-.155f,0,.155f,.085f,tWhite.id,Col(1*L.r,.97f*L.g,.92f*L.b));depth(true,false);c.m[13]-=.002f;text3(c,F_HAND,0,.050f,.030f,Col(0xC02C45),tr("Happy birthday,"),1);text3(c,F_HAND,0,.016f,.036f,Col(0x5C1F2B),string(tr(BN[b]))+"!",1);}}
        else if(!strcmp(n,"kotatsu")&&t.on){float q=.8f+.1f*std::sin((float)T*2),z=box(i).r;for(int k=0;k<2;k++)quad3(basis({1,0,0},{0,1,0},{0,0,1},{t.v.x,t.v.y,.022f}),-z*(2.0f-k*.5f),-z*(1.6f-k*.4f),z*(2.0f-k*.5f),z*(1.6f-k*.4f),tBlob.id,Col(1,.45f,.15f,.42f*q),M_ADD);}
        else if(!strcmp(n,"radio")&&t.on){V3 p=xf(matOf(i,t.v,t.vy,t.sf,t.lift,t.tx,1),{.0f,-.045f,.19f});quad3(basis(r,u,cross(r,u),p),-.03f,-.03f,.03f,.03f,tBlob.id,Col(.4f,1,.5f,.9f),M_ADD);}
        else if(!strcmp(n,"xmas_tree")&&t.on){static const Col K[]={Col(1,.35f,.35f),Col(1,.85f,.35f),Col(.45f,.8f,1),Col(.6f,1,.5f)};M4 m=matOf(i,t.v,t.vy,t.sf,t.lift,t.tx,1);for(int k=0;k<22;k++){float h=.18f+k*.047f,R_=(1.30f-h)*.25f+.02f,A=k*2.4f;V3 p=xf(m,{std::cos(A)*R_,std::sin(A)*R_,h}),e=norm(eyeP-p);float q=.45f+.55f*std::sin((float)T*2.6f+k*1.9f);if(q<=0)continue;Col c=K[k%4];c.a=q;p=p+e*.05f;quad3(basis(r,u,cross(r,u),p),-.055f,-.055f,.055f,.055f,tBlob.id,c,M_ADD);}}
        else if(!strcmp(n,"bbq_set")&&t.on){V3 p=t.v+V3{0,0,box(i).h};float q=.6f+.3f*std::sin((float)T*6);quad3(basis({1,0,0},{0,1,0},{0,0,1},p),-.3f,-.2f,.3f,.2f,tBlob.id,Col(1,.4f,.1f,q),M_ADD);}
        else if(!strcmp(n,"board_game")&&dice>=0){float q=clamp01(dice/.95f),h=.026f*clamp01((4-dice)*4)*clamp01(dice*12);V3 e=eyeP-t.v;e.z=0;e=norm(e);V3 si=cross({0,0,1},e);float dx=box(i).r*.35f+.20f*q;V3 c=t.v+si*(-dx)+e*(.02f+.05f*q);c.z+=h+.16f*std::fabs(std::sin(q*PI*2.4f))*(1-q);float w=(1-q)*(1-q)*11;quad3(basis({1,0,0},{0,1,0},{0,0,1},{c.x,c.y,t.v.z+.005f}),-h*1.6f,-h*1.5f,h*1.6f,h*1.5f,tBlob.id,Col(.05f,.02f,.02f,.5f));depth(true,true);cube(c,h,mul(yawM(.5f+w*.4f),mul(rotX(w),rotY(w*.7f))),L,diceN);depth(true,false);}}
    if(g.id>=0){Sf s;if(surf(g.sf,s)){float q=box(g.id).r*1.25f+.03f+.008f*std::sin((float)T*6);Col c=g.ok?Col(1,.60f,.68f,.85f):Col(.95f,.25f,.2f,.8f);if(s.ax==2){V3 p=g.p;p.z=s.at+(g.sf==0?.02f:.005f);M4 m=basis({1,0,0},{0,1,0},{0,0,1},p);for(int k=0;k<24;k++){if(k&1)continue;float t0=k*PI/12+(float)T*.5f;V3 n{std::cos(t0),std::sin(t0),0},v{-n.y,n.x,0};quad3(basis(v,n,{0,0,1},p+n*q),-q*.11f,-.007f,q*.11f,.007f,tWhite.id,c);}(void)m;}else{float hu,hv;half(g.id,s,hu,hv);hu+=.03f;hv+=.03f;V3 n=s.ax==0?V3{s.sg,0,0}:V3{0,s.sg,0};M4 m=wallB(s,g.p+n*.006f);m=basis({m.m[0],m.m[1],m.m[2]},{0,0,1},n,{m.m[12],m.m[13],m.m[14]});for(float e:{-1.f,1.f}){quad3(m,-hu,e*hv-.005f,hu,e*hv+.005f,tWhite.id,c);quad3(m,e*hu-.005f,-hv,e*hu+.005f,hv,tWhite.id,c);}}}}
    for(auto&q:pc){float al=clamp01(q.l*2.5f)*clamp01((q.m-q.l)*9);Col c=q.c;c.a*=al;M4 m=basis(r,u,cross(r,u),q.p);if(q.k==P_NOTE){text3(m,F_JP,.004f,-.004f,q.s,Col(.2f,.08f,.1f,al*.5f),"♪",1);text3(m,F_JP,0,0,q.s,c,"♪",1);}else if(q.k==P_HEART)text3(m,F_JP,0,0,q.s*2.6f,c,"♥",1);else quad3(m,-q.s,-q.s,q.s,q.s,tBlob.id,c,q.k==P_STAR?M_ADD:M_IMG);if(q.k==P_SNOW)quad3(m,-q.s*.7f,-q.s*.7f,q.s*.7f,q.s*.7f,tBlob.id,c);}(void)vp;}
// ---- on top ----
static void icon3(int i,float cx,float cy,float size,float yaw,Col L,float op=1){if(!propReady(D[i].n))return;const Bx&b=box(i);const chibi::Model*m=propModel(D[i].n);if(!m)return;V3 lo{m->lo[0],m->lo[1],m->lo[2]},hi{m->hi[0],m->hi[1],m->hi[2]},c=(lo+hi)*.5f;(void)b;float w=std::max(hi.x-lo.x,(hi.y-lo.y)*.8f),h=hi.z-lo.z+(hi.y-lo.y)*.25f,s=size/std::max(.02f,std::max(w,h));bool wd=!strncmp(D[i].n,"doodle",6);if(wd){s=size/1.9f;yaw=0;}M4 V{{s/640,0,0,0,0,0,.25f*s/size,0,0,s/360,0,0,cx/640-1,1-cy/360,0,1}};M4 at=mul(mul(rotX(wd?0:.22f),yawM(yaw)),tr(c*-1));propDraw(V,D[i].n,at,L,op);}
static float btn(float x,float y,const char*k,const string&s,float al){float w=uiKey(x,y,k,al);text(F_UI,x+w+8,y+20,19,Col(1,.95f,.93f,al),s);return w+8+textW(F_UI,19,s)+26;}
static void bar(std::initializer_list<std::pair<const char*,const char*>> h){float w=0;for(auto&p:h)w+=std::max(26.f,textW(F_UI,17,p.first)+14)+8+textW(F_UI,19,p.second)+26;float x=640-w/2+13;rect(x-18,672,w+10,38,Col(0x2A1013,.68f),19);for(auto&p:h)x+=btn(x,678,p.first,p.second,1);}
void things2D(const M4&vp){VP=vp;if(!ready)return;bool drag=g.id>=0&&!g.key;static float ds=0;static double lt=0;float dt=(float)std::min(.05,std::max(0.,T-lt));lt=T;ds+=((drag&&g.t>.25f?1.f:0)-ds)*std::min(1.f,dt*10);
    if(!busy&&!drag){int n=0;for(auto&t:a)n+=t.isnew&&t.open&&t.st!=1;rect(25,661,54,54,Col(0x2A1013,.25f),27);uiIconBtn(50,686,23,"",false);float x=50,y=687;rect(x-14,y-9,28,20,Col(0xB5764A),4);rect(x-14,y-9,28,8,Col(0xCF8F5E),4);rect(x-16,y-12,32,6,Col(0x8E5836),3);rect(x-4,y-1,8,5,Col(0xFFE3A0),2);if(n){rect(63,656,22,22,Col(0xE23E5A),11);text(F_UI,74,672,14,Col(1,1,1),std::to_string(std::min(n,99)),1);}}
    if(ds>.01f){float y=720-92*ds;bool on=g.y>618;rect(0,y,1280,92,Col(0x2A1013,(on?.88f:.62f)*ds));rect(0,y,1280,3,Col(0xF08FA0,ds));text(F_HAND,640,y+56,34,Col(1,.95f,.9f,ds),on?tr("Let go to put it in the box"):tr("Here: put it in the box"),1);}
    if(busy&&g.id<0&&a[sel].st==1&&!a[sel].held&&sh>.5f){float x0,y0,x1,y1,w;if(rectOf(sel,x0,y0,x1,y1,w)&&y0<SY-60){float p=8+2*std::sin((float)T*5),l=16;x0-=p;y0-=p;x1+=p;y1=std::min(y1+p,SY-64);Col c(0xFFD9DF);for(int k=0;k<4;k++){float x=k&1?x1:x0,y=k&2?y1:y0,s=k&1?-1:1,q=k&2?-1:1;rect(s>0?x:x-l,y-2,l,4,c,2);rect(x-2,q>0?y:y-l,4,l,c,2);}}}
    if(sh>.01f&&busy){listUp();float y0=SY+(1-sh)*230,al=clamp01(sh*1.5f);const Def&d=D[sel];rect(0,y0-58,1280,230,Col(0x3A1A1E,.80f*al));rect(0,y0,1280,170,Col(0xFDE8EA,.97f*al));for(int x=0;x<1280;x+=64)rect(x,y0,32,170,Col(1,.945f,.95f,.55f*al));rect(0,y0-4,1280,8,Col(0xC98A5E,al));rect(0,y0+4,1280,3,Col(0x7A4A30,.35f*al));
        text(F_HAND,28,y0-18,36,Col(1,.96f,.93f,al),a[sel].open?d.ru:tr("Still a secret"));float tw=textW(F_HAND,36,a[sel].open?d.ru:tr("Still a secret"));text(F_UI,44+tw,y0-20,19,Col(1,.80f,.84f,al),fit(F_UI,19,!a[sel].open?d.how:a[sel].st==1?tr("in the room"):tr("in the box"),660-tw));
        if(a[sel].st==1)uiButton(716,y0-52,118,42,tr("To the box"),false,false,al);uiButton(850,y0-52,228,42,tr("Have it carried"),false,carry,al);uiButton(1096,y0-52,160,42,tr("Done"),false,false,al);
        for(size_t k=0;k<lst.size();k++){float x=20+k*CW-scr;if(x>1280||x<-CW)continue;int i=lst[k];bool s=i==sel;rect(x+4,y0+14,CW-8,98,s?Col(0xF08FA0,al):Col(0xF3CDD3,al),16);rect(x+7,y0+17,CW-14,92,a[i].st==1?Col(0xFBE3D2,al):Col(0xFFFAF6,al),14);if(!a[i].open)text(F_LOGO,x+CW/2,y0+80,44,Col(0xE3AEB8,al),"?",1);else if(!strncmp(D[i].n,"doodle",6))rect(x+14,y0+38,CW-28,50,Col(.13f,.30f,.23f,al),6);}
        flush();glDepthMask(1);glClear(GL_DEPTH_BUFFER_BIT);for(size_t k=0;k<lst.size();k++){float x=20+k*CW-scr;int i=lst[k];if(x>1280||x<-CW||!a[i].open)continue;icon3(i,x+CW/2,y0+63,i==sel?82:72,i==sel?std::sin((float)T*1.6f)*.7f:.25f,Col(1.02f,1,1));}depth(false,false);
        for(size_t k=0;k<lst.size();k++){float x=20+k*CW-scr;int i=lst[k];if(x>1280||x<-CW||!a[i].open)continue;if(a[i].st==1)rect(x+CW-28,y0+22,14,14,Col(0x7CC47F,al),7);if(a[i].isnew){rect(x+10,y0+20,46,19,Col(0xE23E5A,al),9);text(F_UI,x+33,y0+34,13,Col(1,1,1,al),tr("new"),1);}}
        int on=0;for(auto&t:a)on+=t.open;if(maxScr()>0){float q=clamp01(scr/maxScr());rect(430,y0+121,420,4,Col(0xF0C6CD,al),2);rect(430+q*340,y0+119,80,8,Col(0xE08394,al),4);}text(F_UI,1256,y0+130,16,Col(0x9A5A66,al),std::to_string(on)+tr(" of ")+std::to_string(ND),2);
        float x=24;const float yy=y0+128;(void)x;(void)yy;if(sh>.9f){float w=0,X=24;struct B{const char*k,*s;}h[]={{"A",a[sel].st==1?tr("take##2"):tr("get out")},{"Y",tr("to the box")},{"X",tr("carry")},{"L R",tr("another corner")},{"B",tr("done")}};(void)w;X=24;for(auto&b:h){float q=std::max(24.f,textW(F_UI,15,b.k)+12);if(X+q+textW(F_UI,16,b.s)>424)break;rect(X,y0+118,q,22,Col(0x6B1F30),11);text(F_UI,X+q/2,y0+134,15,Col(1,.95f,.95f),b.k,1);text(F_UI,X+q+6,y0+135,16,Col(0x6B1F30),b.s);X+=q+textW(F_UI,16,b.s)+18;}}}
    if(g.id>=0&&g.key)bar({{"←↑↓→",tr("move")},{"L R",tr("turn")},{"X",tr("another place")},{"ZL ZR",tr("another corner")},{"A",tr("place")},{"Y",tr("to the box")},{"B",tr("cancel")}});
    float m=clamp01((float)(2.2-(T-msgT))*3)*clamp01((float)(T-msgT)*7);if(m>0&&!msg.empty()){float w=textW(F_UI,22,msg)+48,y=busy&&g.id<0?430:560;rect(640-w/2,y,w,44,Col(1,.97f,.93f,.96f*m),22);text(F_UI,640,y+30,22,Col(0x7A2036,m),msg,1);}
    if(pop>=0){float t=(float)(T-popT),k=back(t/.45f)*clamp01((4.2f-t)*4),x=640,y=mixf(-80,96,k);if(t<4.2f){uiPanel(x-235,y-56,470,112,UI_PAPER,clamp01(k));text(F_UI,x-112,y-12,20,Col(0x9A5A66),tr("New thing in the box"));text(F_HAND,x-112,y+28,34,Col(0xC02C45),fit(F_HAND,34,D[pop].ru,330));rect(x-222,y-44,92,88,Col(0xFBE3D2),14);flush();glDepthMask(1);glClear(GL_DEPTH_BUFFER_BIT);icon3(pop,x-176,y,74,(float)T*1.8f,Col(1.02f,1,1));depth(false,false);}}}
// ---- scene, girls ----
void thingsSer(Ser&q){if(q.w&&ready&&dirty)save();uint8_t r=ready;q.v(r);q.v(today);q.m(evN);int m=ND;q.v(m);if(m!=ND){q.ok=false;return;}for(auto&t:a)q.v(t);q.a(pc);q.v(dice);q.v(diceN);q.v(g);q.v(busy);q.v(carry);q.v(sh);q.v(scr);q.v(scrV);q.v(peek);q.v(sel);q.s(msg);q.v(msgT);q.v(pop);q.v(popT);q.a(popQ);q.v(ca);
    if(!q.w){if(!q.ok||sel<0||sel>=ND||g.id>=ND||pop>=ND||ca.id>=ND){q.ok=false;for(auto&t:a)t=Th();g=Dg();ca=Ca();busy=false;sel=0;pop=-1;popQ.clear();return;}for(auto&t:a)if(t.sf<0||t.sf>=HOST+ND||(t.sf>=NSF&&t.sf<HOST))t.sf=0;for(int i:popQ)if(i<0||i>=ND){popQ.clear();break;}g.self=0;if(g.id>=0&&!g.key)g.id=-1;if(r){ser=true;for(int i=0;i<ND;i++)if(a[i].st==1)propReady(D[i].n);}}}
int thingsObst(const V3**o){static V3 v[ND];int n=0;for(int i=0;i<ND;i++)if(a[i].st==1&&a[i].sf==0&&!a[i].held&&g.id!=i&&box(i).h>.05f)v[n++]={a[i].p.x,a[i].p.y,box(i).r};*o=v;return n;}
bool thingLift(int i){if(i<0||i>=ND||a[i].st!=1||g.id==i)return false;if(ca.id!=i){ca=Ca();ca.id=i;ca.to=a[i].p;ca.yaw=a[i].yaw;ca.sf=a[i].sf;}ca.up=1;ca.mt=T;a[i].held=1;ca.m=matOf(i,a[i].v,a[i].vy,a[i].sf,0,0,1);platSound(S_POP);return true;}
void thingAt(int i,const M4&m){if(i<0||i>=ND||ca.id!=i||!a[i].held)return;ca.m=mul(m,mul(sc(D[i].k,D[i].k,D[i].k),box(i).o));ca.mt=T;}
void thingPut(int i,V3 p,float yaw){if(i<0||i>=ND||a[i].st!=1)return;int sf=0;if(ca.id==i){V3 d=p-ca.to;if(dot(d,d)<.09f){p=ca.to;yaw=ca.yaw;sf=ca.sf;}else{float b=1e9;for(int q=0;q<NSF;q++){Sf s;if(!allow(i,q)||!surf(q,s)||s.ax!=2)continue;if(p.x>=s.x0-.05f&&p.x<=s.x1+.05f&&p.y>=s.y0-.05f&&p.y<=s.y1+.05f&&std::fabs(p.z-s.at)<b){b=std::fabs(p.z-s.at);sf=q;}}Sf s;surf(sf,s);float u=p.x,v=p.y;if(!nearFit(i,sf,u,v,1)){p=a[i].p;sf=a[i].sf;yaw=a[i].yaw;}else p=mk(s,u,v);}}
    V3 v0{ca.m.m[12],ca.m.m[13],ca.m.m[14]};bool h=a[i].held;a[i].held=0;ca=Ca();land(i,sf,p,yaw,false);a[i].v=p;a[i].vy=yaw;if(h){a[i].lift=std::max(.02f,std::min(.3f,v0.z-p.z));a[i].vz=0;}a[i].hop=1;}
