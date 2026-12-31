#include "prof.h"
#include "plat.h"
#include <chrono>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <vector>
ProfC profC;int profOn=0;static const char*SN[]={"input","background","logic","girls","room","3D","2D","screen"};
static double at=0,cur_[PS_N],wst[PS_N],sum[PS_N],fA=0,wT=0,tA=0;static int sec=PS_IN,fN=0,over=0;static const char*nt[4];static int nn=0;static char wn[96];static ProfC wc;
double profNow(){
#ifdef __SWITCH__
    return platTime();
#else
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}
void profNote(const char*s){for(int i=0;i<nn;i++)if(!strcmp(nt[i],s))return;if(nn<4)nt[nn++]=s;}
#ifndef __SWITCH__
// scenarios: average and worst times, drawing, allocations; filled pixels and GPU time per pass
static std::string scn="start";static std::vector<float> cpu;static double sS[PS_N],wS=0;static double sD=0,sV=0,sB=0,sA=0,sG=0,sU=0,gpu[PS_N];static int sN=0,wF=0;static std::string wW;static GLuint q=0;static int qS=-1;
static void qEnd(){if(qS<0)return;GLenum k=profOn==2?GL_SAMPLES_PASSED:0x88BF;glEndQuery(k);GLuint64EXT r=0;GLuint r1=0;if(profOn==2){glGetQueryObjectuiv(q,GL_QUERY_RESULT,&r1);r=r1;}else glGetQueryObjectui64vEXT(q,GL_QUERY_RESULT,&r);gpu[qS]+=r;qS=-1;}
static void qBeg(int s){if(s<PS_LIFE||s>PS_2D)return;if(!q)glGenQueries(1,&q);glBeginQuery(profOn==2?GL_SAMPLES_PASSED:0x88BF,q);qS=s;}
static void scEnd(){if(!sN)return;std::vector<float> v=cpu;std::sort(v.begin(),v.end());printf("PROF %-10s n %4d cpu avg %.2f p99 %.2f max %.2f |",scn.c_str(),sN,[&]{double s=0;for(float x:v)s+=x;return s/v.size();}(),v[(size_t)((v.size()-1)*.99)],v.back());for(int i=0;i<PS_SWAP;i++)printf(" %s %.2f",SN[i],sS[i]/sN*1000);printf(" | draws %.0f verts %.0f binds %.0f KB %.0f alloc %.0f glyphs %.0f | worst: %s",sD/sN,sV/sN,sB/sN,sU/sN/1024,sA/sN,sG,wW.c_str());if(profOn>1){printf(" |");double t=0;for(int i=PS_LIFE;i<=PS_2D;i++){double g=profOn==2?gpu[i]/sN/(1280*720*4.):gpu[i]/sN/1e6;t+=g;printf(" %s %.2f",SN[i],g);}printf(profOn==2?" = %.2f screens":" = %.2f ms GPU",t);}puts("");fflush(stdout);}
void profScene(const char*s){if(!profOn)return;scEnd();scn=s;cpu.clear();sN=0;sD=sV=sB=sA=sG=sU=wS=0;wW="";for(int i=0;i<PS_N;i++)sS[i]=gpu[i]=0;}
#else
void profScene(const char*){}
#endif
void profMark(ProfS s){double t=profNow();if(at>0)cur_[sec]+=t-at;at=t;
#ifndef __SWITCH__
    if(profOn>1&&s!=sec){qEnd();qBeg(s);}
#endif
    sec=s;}
void profFrame(double budget){double t=profNow();if(at>0)cur_[sec]+=t-at;at=t;
#ifndef __SWITCH__
    if(profOn>1)qEnd();
#endif
    if(fA>0){double f=t-fA;fN++;for(int i=0;i<PS_N;i++)sum[i]+=cur_[i];if(f*1000>budget)over++;if(f>wT){wT=f;memcpy(wst,cur_,sizeof wst);wc=profC;wn[0]=0;for(int i=0;i<nn;i++){strncat(wn," ",sizeof wn-strlen(wn)-1);strncat(wn,nt[i],sizeof wn-strlen(wn)-1);}}}else tA=t;fA=t;
#ifndef __SWITCH__
    if(profOn){double c=0;for(int i=0;i<PS_SWAP;i++)c+=cur_[i];cpu.push_back((float)(c*1000));sN++;for(int i=0;i<PS_N;i++)sS[i]+=cur_[i];sD+=profC.draws;sV+=profC.verts;sB+=profC.binds;sA+=profC.allocs;sG+=profC.glyphs;sU+=profC.bytes;if(c>wS){wS=c;int b=0;for(int i=1;i<PS_SWAP;i++)if(cur_[i]>cur_[b])b=i;char z[200];snprintf(z,200,"%s %.1f",SN[b],cur_[b]*1000);wW=z;for(int i=0;i<nn;i++)wW+=std::string(" ")+nt[i];if(profC.glyphs)wW+=" glyphs "+std::to_string(profC.glyphs);}}
#endif
    profC=ProfC();nn=0;memset(cur_,0,sizeof cur_);sec=PS_IN;
    if(t-tA>10&&fN){int b=0;double c=0;for(int i=0;i<PS_N;i++){if(wst[i]>wst[b])b=i;if(i<PS_SWAP)c+=sum[i];}
        platLog("fps %.1f, cpu %.1f ms (life %.1f room %.1f 3d %.1f 2d %.1f), missed %d; worst %.1f ms: %s %.1f, cpu %.1f, draws %u glyphs %u upload %u KB%s",fN/(t-tA),c*1000/fN,sum[PS_LIFE]*1000/fN,sum[PS_ROOM]*1000/fN,sum[PS_3D]*1000/fN,sum[PS_2D]*1000/fN,over,wT*1000,SN[b],wst[b]*1000,(wT-wst[PS_SWAP])*1000,wc.draws,wc.glyphs,wc.bytes>>10,wn);
        tA=t;fN=over=0;wT=0;memset(sum,0,sizeof sum);}}
#ifndef __SWITCH__
#include <new>
void*operator new(size_t n){profC.allocs++;void*p=malloc(n?n:1);if(!p)abort();return p;}void operator delete(void*p)noexcept{free(p);}void operator delete(void*p,size_t)noexcept{free(p);}
#endif
#ifndef __SWITCH__
extern "C"{static uint32_t rs=1;int keRand(void){rs=rs*1103515245u+12345u;return(int)(rs>>1);}void keSrand(unsigned s){rs=s;}}   /* our own random numbers: libraries do not disturb the scenarios */
#endif
// ---- background queue ----
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include "prof.h"
bool bgLive=false;static std::deque<std::function<void()>> bq;static std::mutex bm;static std::condition_variable bc,bd;static std::thread bt_;static bool bBusy=false,bEnd=false,bOn=false;
static void bLoop(){platWorker(1);std::unique_lock<std::mutex> l(bm);while(true){bc.wait(l,[]{return bEnd||!bq.empty();});if(bq.empty())return;auto f=std::move(bq.front());bq.pop_front();bBusy=true;l.unlock();f();f=nullptr;l.lock();bBusy=false;bd.notify_all();}}
void bgRun(std::function<void()> f){{std::lock_guard<std::mutex> l(bm);if(!bEnd){if(!bOn){bOn=true;bt_=std::thread(bLoop);}bq.push_back(std::move(f));bc.notify_one();return;}}f();}
void bgDrain(){std::unique_lock<std::mutex> l(bm);if(bOn&&bt_.get_id()!=std::this_thread::get_id())bd.wait(l,[]{return bq.empty()&&!bBusy;});}
void bgStop(){{std::lock_guard<std::mutex> l(bm);if(bEnd)return;bEnd=true;}bc.notify_all();if(bt_.joinable())bt_.join();}
