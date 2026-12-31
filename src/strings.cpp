#include "strings.h"
#include "plat.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
// Recordings of live instruments from romfs/instr/*.smp (built by tools/smp.py, source Karoryfer Samples, CC0)
struct Smp{uint8_t key,lay,rr,z;uint32_t off,len;float f;};struct Set{std::vector<Smp> s;std::vector<int16_t> d;};
static std::atomic<Set*> set_[3];static std::thread*const ld=new std::thread[3];static std::mutex ldM;
static int kindOf_(char k){return k=='g'?0:k=='b'?1:2;}
void instrLoad(char k){int i=kindOf_(k);std::lock_guard<std::mutex> l(ldM);if(set_[i]||ld[i].joinable())return;ld[i]=std::thread([i]{static const char*N[]={"instr/g.smp","instr/b.smp","instr/d.smp"};FILE*f=fopen(platRes(N[i]).c_str(),"rb");if(!f)return;char m[4];uint32_t n=0;auto*s=new Set;bool ok=fread(m,1,4,f)==4&&!memcmp(m,"KSMP",4)&&fread(&n,4,1,f)==1&&n&&n<1000;
    if(ok){s->s.resize(n);ok=fread(s->s.data(),sizeof(Smp),n,f)==n;size_t t=0;for(auto&x:s->s)t=std::max(t,(size_t)x.off+x.len);ok=ok&&t<20000000;if(ok){s->d.resize(t+4);size_t q=0;while(q<t){size_t r=fread(s->d.data()+q,2,std::min<size_t>(262144,t-q),f);if(!r)break;q+=r;}ok=q==t;}}
    fclose(f);if(ok)set_[i]=s;else delete s;});}
bool instrReady(char k){return set_[kindOf_(k)]!=nullptr;}
void instrStop(){std::lock_guard<std::mutex> l(ldM);for(int i=0;i<3;i++)if(ld[i].joinable())ld[i].join();}   // the memory lives to the end: the sound may be reading it
// Presses come from the main thread through a lock-free ring
struct Cmd_{uint8_t k,i;bool mute;float f,v;};static Cmd_ q[64];static std::atomic<uint32_t> qw{0},qr{0};static std::atomic<float> drv{.0f},lev[10];
static void put(Cmd_ c){uint32_t w=qw;if(w-qr>=64)return;q[w%64]=c;qw=w+1;}
void strPluck(int s,float f,float v,bool m){if(s>=0&&s<10&&f>20)put({0,(uint8_t)s,m,f,v});}void strDamp(int s){for(int i=0;i<10;i++)if(s<0||s==i)put({1,(uint8_t)i,false,0,0});}void strDrive(float k){drv=k;}void drumHit(Drum d,float v,int w){put({2,(uint8_t)d,false,(float)std::max(0,w),v});}float strLevel(int s){return s<0||s>9?0:std::min(1.f,lev[s].load());}
struct Voc{const int16_t*d=nullptr;uint32_t n=0;double p=0,st=1;float g=0,fall=1,e=0,pan=0;int k=0,wait=0;};
static Voc sv[20],dv[16];   // strings: 10 sounding and 10 fading after a repeated pluck
static float t60(float s){return std::pow(.001f,1/(s*48000));}
static const Smp*pickS(const Set&S,float key,int lay,int&rr){const Smp*b=nullptr;float bd=1e9f;int n=0;for(auto&x:S.s){float d=std::fabs(x.key-key)*10+std::abs((int)x.lay-lay);if(d<bd-.01f)bd=d,n=0;if(d<bd+.01f)n++;}if(!n)return nullptr;int w=rr++%n;for(auto&x:S.s){float d=std::fabs(x.key-key)*10+std::abs((int)x.lay-lay);if(d<bd+.01f&&!w--)b=&x;}return b;}
static void pluck(const Cmd_&c){bool bass=c.i>5;Set*S=set_[bass];if(!S)return;static int rr=0;const Smp*x=pickS(*S,69+12*std::log2(c.f/440),c.v>(bass?.5f:.6f),rr);if(!x)return;Voc&v=sv[c.i],&o=sv[c.i+10];if(v.d){o=v;o.fall=t60(.03f);}
    v=Voc();v.d=S->d.data()+x->off;v.n=x->len;v.st=c.f/x->f*44100/48000;v.g=.25f+.75f*c.v;v.fall=c.mute?t60(.14f):1;v.e=v.g;}
static void hit(const Cmd_&c){Set*S=set_[2];if(!S)return;static int rr[D_NUM]={};const Smp*x=pickS(*S,c.i,c.v<.45f?0:c.v<.8f?1:2,rr[c.i]);if(!x)return;if(c.i==D_HAT||c.i==D_OPEN)for(auto&y:dv)if(y.d&&(y.k==D_OPEN||y.k==D_HAT))y.fall=t60(.06f);
    Voc*b=&dv[0];for(auto&y:dv){if(!y.d){b=&y;break;}if(y.p*(1-y.g*.5f)>b->p*(1-b->g*.5f))b=&y;}static const float G[]={1.f,.92f,.85f,.85f,.9f,.42f,.42f,.62f,.45f,.5f,.6f},P[]={0,.05f,.18f,-.12f,-.32f,.38f,.38f,-.35f,.32f,0,.22f};
    *b=Voc();b->k=c.i;b->wait=(int)c.f;b->d=S->d.data()+x->off;b->n=x->len;b->st=44100/48000.;b->g=c.v*G[c.i];b->pan=P[c.i];}
static inline float run(Voc&v){if(v.wait>0){v.wait--;return 0;}uint32_t i=(uint32_t)v.p;if(i+2>=v.n){v.d=nullptr;return 0;}float f=(float)(v.p-i),a=v.d[i?i-1:0],b=v.d[i],c=v.d[i+1],d=v.d[i+2];   /* cubic interpolation */
    float y=b+.5f*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*(b-c)+d-a)));v.p+=v.st;y*=v.g*(1/32768.f);if(v.fall<1){v.g*=v.fall;if(v.g<.0004f)v.d=nullptr;}return y;}
struct Bq{float b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0;Bq(int t,float f,float Q,float db=0){float w=6.2831853f*f/48000,c=std::cos(w),s=std::sin(w)/(2*Q),A=std::pow(10.f,db/40),a0;if(t==0){b0=b2=(1-c)/2;b1=1-c;a0=1+s;a1=-2*c;a2=1-s;}else if(t==1){b0=b2=(1+c)/2;b1=-1-c;a0=1+s;a1=-2*c;a2=1-s;}else{b0=1+s*A;b1=-2*c;b2=1-s*A;a0=1+s/A;a1=-2*c;a2=1-s/A;}b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;}
    float operator()(float x){float y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=std::fabs(y)<1e-15f?0:y;return y;}};
struct Rev{float b[8][2000]={},lp[8]={},ap[4][700]={};int p[8]={},q[4]={};void go(float x,float&L,float&R){static const int C[]={1215,1293,1390,1476,1238,1316,1413,1499},A[]={605,480,628,503};float o[2]={0,0};for(int i=0;i<8;i++){float y=b[i][p[i]];lp[i]+=(y-lp[i])*.55f;b[i][p[i]]=x+lp[i]*.74f+1e-18f;if(++p[i]>=C[i])p[i]=0;o[i>3]+=y*.25f;}
    for(int c=0;c<2;c++)for(int j=0;j<2;j++){int k=c*2+j;float d=ap[k][q[k]],y=d-.5f*o[c];ap[k][q[k]]=o[c]+.5f*y;if(++q[k]>=A[k])q[k]=0;o[c]=y;}L+=o[0];R+=o[1];}};
void instrMix(int16_t*o,int n){while(qr!=qw){Cmd_ c=q[qr%64];qr=qr+1;if(c.k==0)pluck(c);else if(c.k==1){if(sv[c.i].d)sv[c.i].fall=std::min(sv[c.i].fall,t60(.18f));}else hit(c);}
    bool any=false;for(auto&v:sv)any|=v.d!=nullptr;for(auto&v:dv)any|=v.d!=nullptr;static float tail=0;for(int k=0;k<10;k++)if(!sv[k].d)lev[k]=0;if(!any&&tail<2e-4f)return;
    static Bq dcb(1,60,.7f),hp(1,85,.7f),tight(1,170,.7f),clo(0,7600,.7f),dlo(0,4600,.75f),dl2(0,5600,.6f),mid(2,900,.8f,3),bhp(1,34,.7f),bmid(2,750,.9f,2.5f),blo(0,5200,.7f);static Rev rv;static float D=0,ps=0,env=0;float D1=drv;
    for(int i=0;i<n;i++){D+=(D1-D)*.002f;float g=0,b=0;for(int k=0;k<20;k++)if(sv[k].d){float x=run(sv[k]);((k%10)<6?g:b)+=x;if(k<10)sv[k].e=std::max(std::fabs(x),sv[k].e*.99988f);}
        g=hp(g);float s=0;if(D<.995f){float x=clo(g)*.62f;env=std::max(std::fabs(x),env*.99992f);x*=1/(1+.55f*env);s+=std::tanh(x*1.15f)*.80f*(1-D);}   /* clean channel, light compressor */
        if(D>.005f){float x=tight(g)*11,m=(x+ps)*.5f;ps=x;auto sh=[](float v){return std::tanh(v+.18f)-.178f;};float w=(sh(m)+sh(x))*.5f;s+=dcb(dl2(dlo(mid(w))))*.46f*D;}
        b=bhp(b);b=std::tanh(blo(bmid(b))*1.25f)*.72f;float L=s+b,R=s+b,sd=s*.16f+b*.02f;
        for(auto&v:dv)if(v.d){float z=run(v)*.85f;L+=z*(1-v.pan);R+=z*(1+v.pan);sd+=z*.10f;}rv.go(sd,L,R);
        tail=std::max(tail*.9998f,std::max(std::fabs(L),std::fabs(R)));float w[2]={L,R};for(int c=0;c<2;c++){int z=o[i*2+c]+(int)(std::tanh(w[c]*.95f)*17000);o[i*2+c]=(int16_t)(z>32767?32767:z<-32768?-32768:z);}}
    for(int k=0;k<10;k++)lev[k]=sv[k].d?sv[k].e:0;}
