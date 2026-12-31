#pragma once
#include "plat.h"
#include "prof.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
struct V3{float x=0,y=0,z=0;};
inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}inline V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}inline V3 operator*(V3 a,float k){return{a.x*k,a.y*k,a.z*k};}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}inline V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}inline V3 norm(V3 a){float l=std::sqrt(dot(a,a));return l>1e-9f?a*(1/l):a;}
inline float mixf(float a,float b,float t){return a+(b-a)*t;}inline V3 mix(V3 a,V3 b,float t){return a+(b-a)*t;}inline float clamp01(float t){return t<0?0:t>1?1:t;}inline float smooth(float t){t=clamp01(t);return t*t*t*(t*(6*t-15)+10);}
inline float back(float t){t=clamp01(t)-1;return 1+2.2f*t*t*t+1.2f*t*t;}
struct M4{float m[16];};
inline M4 mul(const M4&a,const M4&b){M4 r;for(int c=0;c<4;c++)for(int i=0;i<4;i++){float s=0;for(int k=0;k<4;k++)s+=a.m[k*4+i]*b.m[c*4+k];r.m[c*4+i]=s;}return r;}
inline M4 ident(){return{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};}
inline M4 basis(V3 x,V3 y,V3 z,V3 o){return{{x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,o.x,o.y,o.z,1}};}
inline V3 xf(const M4&a,V3 p){return{a.m[0]*p.x+a.m[4]*p.y+a.m[8]*p.z+a.m[12],a.m[1]*p.x+a.m[5]*p.y+a.m[9]*p.z+a.m[13],a.m[2]*p.x+a.m[6]*p.y+a.m[10]*p.z+a.m[14]};}
M4 persp(float fovy,float asp,float n,float f);M4 lookAt(V3 e,V3 t,float roll=0);M4 rotZ(float a,V3 o);
struct Col{float r=1,g=1,b=1,a=1;Col()=default;Col(float r,float g,float b,float a=1):r(r),g(g),b(b),a(a){}Col(uint32_t h,float a=1):r((h>>16&255)/255.f),g((h>>8&255)/255.f),b((h&255)/255.f),a(a){}};
inline Col fade(Col c,float a){c.a*=a;return c;}
enum Mode{M_IMG=0,M_TEXT=1,M_CHALK=2,M_ADD=3,M_ROUND=4,M_WATER=5};
enum Font{F_HAND,F_UI,F_JP,F_MONO,F_LOGO,F_N};
struct Tex{GLuint id=0;int w=1,h=1;};
void preload(const std::vector<std::string>&);bool preDone(const std::string&);bool preIdle();void preStop();   // reading and unpacking in the background on three cores
bool pakOpen();void preloadZone(int zone,std::vector<std::string> first);   // room.pak: first what the zone needs, then the rest, all sequentially from the card
void gfxShow(GLuint);void roomPump();bool roomFull();   // full-screen snapshot; loading the remaining room pictures after the first frame
void roomTod(int i);   // light: 0 day, 1 sunset, 2 evening
void gfxInit();Tex loadTex(const std::string&,bool mip=true,bool rep=false);GLuint texFromMem(const uint8_t*,size_t,int*w=nullptr,int*h=nullptr);GLuint texRGBA(const uint8_t*,int,int,bool mip,bool rep);
extern Tex tWhite,tBlob,tRay;
GLuint gfxProg(const char*,const char*,std::initializer_list<const char*>);const M4&gfxVP();void begin3D(const M4&vp);void begin2D();void flush();
void gfxMute(bool);bool gfxMuted();   /* the screen is covered by an opaque picture: the scene below is not drawn */
bool boxOut(const M4&vp,const M4&m,V3 lo,V3 hi);bool fontWarm(double ms);void fontWant(Font,const std::string&);   /* glyphs are prepared little by little in advance */
void depth(bool test,bool write);void bite(float n,float bx,float by);void gtime(float);
void quad3(const M4&m,float x0,float y0,float x1,float y1,GLuint t,Col c=Col(),Mode md=M_IMG,float u0=0,float v0=0,float u1=1,float v1=1,float rad=0);   // y up
void rect(float x,float y,float w,float h,Col c,float rad=0);void img(GLuint t,float x,float y,float w,float h,Col c=Col(),Mode md=M_IMG,float rot=0,float u0=0,float v0=0,float u1=1,float v1=1);
float textW(Font,float size,const std::string&);
void text(Font,float x,float y,float size,Col,const std::string&,int align=0,Mode md=M_TEXT);                 // 2D, y = baseline
void text3(const M4&,Font,float x,float y,float size,Col,const std::string&,int align=0,Mode md=M_TEXT);     // on a plane in the world
std::string fit(Font,float size,const std::string&,float w);
// room
bool roomLoad();void roomDraw(const M4&vp,V3 eye,float tod,const M4*anim,const float*hi,float expo,V3 hole={},float holeR=0);M4 inv(const M4&);bool roomReady(float a,float b);bool roomWarm(float tod);   /* is the light for a..b in video memory already? if not, prepares it in the background */
   // tod 0..2, anim/hi for 16 objects
bool rayPlane(const M4&vp,float sx,float sy,int axis,float at,V3&out);   // a point of the 1280x720 screen on a plane: axis 0 x=at, 1 y=at, 2 z=at (floor, table, wall)
bool toScreen(const M4&vp,V3 p,float&x,float&y);
