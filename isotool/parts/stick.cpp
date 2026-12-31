// Stickers: heads of the girls and things from the game models, drawn on the CPU (no GPU needed), then a white border and a shadow.
// The same formulas as in src/girls.cpp (light, outline) and tools/uiart/art.py (border).
#include "chibi.cpp"
#include <vector>
#include <algorithm>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif
typedef std::vector<float> F;typedef unsigned char u8;static const int S=1024;
struct V3{float x,y,z;};static V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}static V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}static V3 operator*(V3 a,float k){return{a.x*k,a.y*k,a.z*k};}static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}static V3 norm(V3 a){float l=std::sqrt(dot(a,a));return l>1e-9f?a*(1/l):a;}static V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct M4{float m[16];};static M4 mul(const M4&a,const M4&b){M4 r;for(int c=0;c<4;c++)for(int i=0;i<4;i++){float s=0;for(int k=0;k<4;k++)s+=a.m[k*4+i]*b.m[c*4+k];r.m[c*4+i]=s;}return r;}
static M4 basis(V3 x,V3 y,V3 z,V3 o){return{{x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,o.x,o.y,o.z,1}};}static V3 dir(const M4&a,V3 p){return{a.m[0]*p.x+a.m[4]*p.y+a.m[8]*p.z,a.m[1]*p.x+a.m[5]*p.y+a.m[9]*p.z,a.m[2]*p.x+a.m[6]*p.y+a.m[10]*p.z};}static V3 xf(const M4&a,V3 p){return dir(a,p)+V3{a.m[12],a.m[13],a.m[14]};}
static M4 persp(float fy,float a,float n,float f){float t=1/std::tan(fy/2);return{{t/a,0,0,0,0,t,0,0,0,0,(f+n)/(n-f),-1,0,0,2*f*n/(n-f),0}};}
static M4 lookAt(V3 e,V3 t){V3 f=norm(t-e),r=norm(cross(f,{0,0,1})),u=cross(r,f);return{{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,e),-dot(u,e),dot(f,e),1}};}
struct Px{float a[14];float w;};   // clip x y z, p3 n3 c3 u2
struct Tx{const u8*d;int w,h;};static F col,dep;
static float ss(float a,float b,float x){x=std::min(1.f,std::max(0.f,(x-a)/(b-a)));return x*x*(3-2*x);}
struct Sh{V3 eye,sun,L;float K;bool out;};
static void tri(const Px*q,const Tx&t,const Sh&s,int cull,float k1,float k2){   // cull: 1 hides back faces, -1 front faces, 0 nothing
    float X[3],Y[3],Z[3],W[3];for(int i=0;i<3;i++){if(q[i].w<1e-4f)return;W[i]=1/q[i].w;X[i]=(q[i].a[0]*W[i]*.5f+.5f)*S;Y[i]=(.5f-q[i].a[1]*W[i]*.5f)*S;Z[i]=q[i].a[2]*W[i]*.5f+.5f;}
    float A=(X[1]-X[0])*(Y[2]-Y[0])-(Y[1]-Y[0])*(X[2]-X[0]);if(std::fabs(A)<1e-9f)return;bool front=A<0;if((cull>0&&!front)||(cull<0&&front))return;
    float dx=((Z[1]-Z[0])*(Y[2]-Y[0])-(Z[2]-Z[0])*(Y[1]-Y[0]))/A,dy=((Z[2]-Z[0])*(X[1]-X[0])-(Z[1]-Z[0])*(X[2]-X[0]))/A,off=k1*std::max(std::fabs(dx),std::fabs(dy))+k2*6e-8f;
    int x0=std::max(0,(int)std::floor(std::min({X[0],X[1],X[2]}))),x1=std::min(S-1,(int)std::max({X[0],X[1],X[2]})),y0=std::max(0,(int)std::floor(std::min({Y[0],Y[1],Y[2]}))),y1=std::min(S-1,(int)std::max({Y[0],Y[1],Y[2]}));
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f,py=y+.5f,b1=((px-X[0])*(Y[2]-Y[0])-(py-Y[0])*(X[2]-X[0]))/A,b2=((X[1]-X[0])*(py-Y[0])-(Y[1]-Y[0])*(px-X[0]))/A,b0=1-b1-b2;if(b0<0||b1<0||b2<0)continue;
        float z=b0*Z[0]+b1*Z[1]+b2*Z[2]+off;int o=y*S+x;if(z<0||z>1||z>dep[o])continue;float w0=b0*W[0],w1=b1*W[1],w2=b2*W[2],k=1/(w0+w1+w2),v[14];for(int i=3;i<14;i++)v[i]=(q[0].a[i]*w0+q[1].a[i]*w1+q[2].a[i]*w2)*k;
        float c[4]={1,1,1,1};if(t.d){float u=v[12]*t.w-.5f,g=v[13]*t.h-.5f;int iu=(int)std::floor(u),ig=(int)std::floor(g);float fu=u-iu,fg=g-ig;auto P=[&](int a,int b){a=((a%t.w)+t.w)%t.w;b=((b%t.h)+t.h)%t.h;return t.d+(b*t.w+a)*4;};const u8*p0=P(iu,ig),*p1=P(iu+1,ig),*p2=P(iu,ig+1),*p3=P(iu+1,ig+1);for(int i=0;i<4;i++)c[i]=((p0[i]*(1-fu)+p1[i]*fu)*(1-fg)+(p2[i]*(1-fu)+p3[i]*fu)*fg)/255;}
        if(c[3]<.35f)continue;float b[3]={c[0]*v[9],c[1]*v[10],c[2]*v[11]};dep[o]=z;float*O=&col[o*4];O[3]=1;const float L[3]={s.L.x,s.L.y,s.L.z};
        if(s.out){static const float T[3]={.42f,.30f,.32f};for(int i=0;i<3;i++)O[i]=std::min(1.f,b[i]*b[i]*T[i]*L[i]);continue;}O[3]=c[3];
        V3 N=norm({v[6],v[7],v[8]}),V=norm(s.eye-V3{v[3],v[4],v[5]});float hl=ss(.34f,.56f,dot(N,s.sun)*.5f+.5f);hl=hl*(1-s.K)+s.K;static const float D[3]={.80f,.74f,.80f};float r=1-std::min(1.f,std::max(0.f,dot(N,V)));r=r*r*r*.16f*(1-s.K);
        for(int i=0;i<3;i++)O[i]=std::min(1.f,std::max(0.f,(b[i]*(D[i]*(1-hl)+1.03f*hl)*(.93f+.09f*N.z)+r*(b[i]+.2f))*L[i]));}}
static void draw(const chibi::File&f,const chibi::Model&m,const chibi::Mat34*pal,const M4&VP,const M4&R,const Tx*T,const Sh&s0,const chibi::Face*face){
    int n=m.nVertices;F P(n*3),N(n*3);if(pal)chibi::skin(f,m,pal,P.data(),N.data());const chibi::Vertex*v=f.vertices(m);if(!pal)for(int i=0;i<n;i++)for(int k=0;k<3;k++)P[i*3+k]=v[i].pos[k],N[i*3+k]=v[i].normal[k]/127.f;std::vector<Px> Q(n);const uint16_t*I=f.indices(m);const chibi::Submesh*sb=f.submeshes(m);
    for(int pass=0;pass<(face?2:1);pass++){for(int i=0;i<n;i++){V3 w=xf(R,{P[i*3],P[i*3+1],P[i*3+2]}),e=norm(dir(R,{N[i*3],N[i*3+1],N[i*3+2]})),o=w;if(pass)o=w+norm(w-s0.eye)*.035f;Px&q=Q[i];const float*M=VP.m;float c[4];for(int k=0;k<4;k++)c[k]=M[k]*o.x+M[4+k]*o.y+M[8+k]*o.z+M[12+k];
            if(pass){V3 g{M[0]*e.x+M[4]*e.y+M[8]*e.z+1e-5f,M[1]*e.x+M[5]*e.y+M[9]*e.z+1e-5f,M[2]*e.x+M[6]*e.y+M[10]*e.z+1e-5f};g=norm(g);float k=.0030f*std::min(c[3],3.f);c[0]+=g.x*.62f*k;c[1]+=g.y*1.1f*k;}
            q.w=c[3];float a[14]={c[0],c[1],c[2],w.x,w.y,w.z,e.x,e.y,e.z,v[i].color[0]/255.f,v[i].color[1]/255.f,v[i].color[2]/255.f,v[i].uv[0],v[i].uv[1]};memcpy(q.a,a,sizeof a);}
        for(uint32_t i=0;i<m.nSubmeshes;i++){auto&b=sb[i];if(face&&(!chibi::visible(b,*face)||(pass&&b.group)))continue;Sh s=s0;s.out=pass;s.K=face?(!strncmp(b.name,"face",4)||b.group?.85f:0):.7f;static const Tx no{nullptr,0,0};const Tx&t=b.texture>=0?T[b.texture]:no;
            for(uint32_t k=0;k+2<b.count;k+=3){Px q[3]={Q[I[b.first+k]],Q[I[b.first+k+1]],Q[I[b.first+k+2]]};tri(q,t,s,pass?-1:!face&&(b.flags&chibi::TWOSIDED)?0:1,pass?3:b.group?-1:0,pass?6:b.group?-2:0);}}}}
// ---- border ----
static F blur(const F&a,int w,int h,int ch,float s){int r=(int)(s*4+.5f);F k(2*r+1),t(a.size()),o(a.size());float z=0;for(int i=-r;i<=r;i++)z+=k[i+r]=std::exp(-i*i/(2*s*s));for(auto&x:k)x/=z;auto f=[](int i,int n){if(n==1)return 0;while(i<0||i>=n)i=i<0?-i:2*n-2-i;return i;};
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<ch;c++){float v=0;for(int i=-r;i<=r;i++)v+=a[(y*w+f(x+i,w))*ch+c]*k[i+r];t[(y*w+x)*ch+c]=v;}
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<ch;c++){float v=0;for(int i=-r;i<=r;i++)v+=t[(f(y+i,h)*w+x)*ch+c]*k[i+r];o[(y*w+x)*ch+c]=v;}return o;}
static F area(const F&a,int w,int h,int W,int H){F t(W*h*4),o(W*H*4);auto ax=[](int n,int m,auto put){double k=(double)n/m;for(int i=0;i<m;i++){double p=i*k,q=std::min((double)n,(i+1)*k);for(int j=(int)p;j<n&&j<q;j++){double g=std::min(q,j+1.)-std::max(p,(double)j);if(g>0)put(i,j,(float)(g/(q-p)));}}};
    ax(w,W,[&](int i,int j,float g){for(int y=0;y<h;y++)for(int c=0;c<4;c++)t[(y*W+i)*4+c]+=a[(y*w+j)*4+c]*g;});ax(h,H,[&](int i,int j,float g){for(int x=0;x<W*4;x++)o[i*W*4+x]+=t[j*W*4+x]*g;});return o;}
static F disk(const F&a,int w,int h,int r,bool mx){F o(a.size());std::vector<int> e(2*r+1);for(int j=-r;j<=r;j++)e[j+r]=(int)std::lround(std::sqrt((float)(r*r-j*j)));for(int y=0;y<h;y++)for(int x=0;x<w;x++){float v=mx?0:1;for(int j=-r;j<=r&&v!=(mx?1:0);j++){int Y=y+j;if(Y<0||Y>=h)continue;for(int X=std::max(0,x-e[j+r]);X<=std::min(w-1,x+e[j+r]);X++)if((a[Y*w+X]>.5f)==mx){v=mx?1:0;break;}}o[y*w+x]=v;}return o;}
static std::vector<u8> out;static int oW,oH;
static bool die(int size){int x0=S,x1=-1,y0=S,y1=-1;for(int y=0;y<S;y++)for(int x=0;x<S;x++)if(col[(y*S+x)*4+3]>.03f){x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);}if(x1<0)return false;int w=x1-x0+1,h=y1-y0+1;F c(w*h*4);for(int y=0;y<h;y++)memcpy(&c[y*w*4],&col[((y+y0)*S+x0)*4],w*16);
    double k=(double)(size-22)/std::max(w,h);int W=std::max(1,(int)std::nearbyint(w*k)),H=std::max(1,(int)std::nearbyint(h*k));F q=area(c,w,h,W,H);oW=W+22;oH=H+22;int n=oW*oH;F b(n*4);for(int y=0;y<H;y++)memcpy(&b[((y+11)*oW+11)*4],&q[y*W*4],W*16);
    int tw=oW*3,th=oH*3;F A(tw*th);auto cu=[](float t,float*o){const float a=-.75f;o[0]=((a*(t+1)-5*a)*(t+1)+8*a)*(t+1)-4*a;o[1]=((a+2)*t-(a+3))*t*t+1;float u=1-t;o[2]=((a+2)*u-(a+3))*u*u+1;o[3]=1-o[0]-o[1]-o[2];};
    for(int y=0;y<th;y++){float fy=(y+.5f)/3-.5f;int iy=(int)std::floor(fy);float ky[4];cu(fy-iy,ky);for(int x=0;x<tw;x++){float fx=(x+.5f)/3-.5f;int ix=(int)std::floor(fx);float kx[4],v=0;cu(fx-ix,kx);for(int j=0;j<4;j++)for(int i=0;i<4;i++)v+=b[(std::min(oH-1,std::max(0,iy-1+j))*oW+std::min(oW-1,std::max(0,ix-1+i)))*4+3]*kx[i]*ky[j];A[y*tw+x]=v>.35f;}}
    F D=disk(disk(disk(A,tw,th,15,true),tw,th,9,true),tw,th,9,false);std::vector<char> seen(tw*th);std::vector<int> st,all;for(int i=0;i<tw*th;i++)if(!seen[i]&&D[i]<.5f){all.clear();st={i};seen[i]=1;while(!st.empty()){int p=st.back();st.pop_back();all.push_back(p);int x=p%tw;auto go=[&](int z,bool ok){if(ok&&!seen[z]&&D[z]<.5f){seen[z]=1;st.push_back(z);}};go(p-1,x>0);go(p+1,x<tw-1);go(p-tw,p>=tw);go(p+tw,p<tw*(th-1));}if(all.size()<2600)for(int p:all)D[p]=1;}
    D=blur(D,tw,th,1,1.2f);F d(n);for(int y=0;y<oH;y++)for(int x=0;x<oW;x++){float v=0;for(int j=0;j<3;j++)for(int i=0;i<3;i++)v+=D[(y*3+j)*tw+x*3+i];d[y*oW+x]=v/9;}F ro(n);for(int i=0;i<n;i++)ro[(i+2*oW)%n]=d[i];ro=blur(ro,oW,oH,1,2.2f);out.assign(n*4,0);
    for(int y=0;y<oH;y++)for(int x=0;x<oW;x++){int i=y*oW+x;float e=1;for(int j=-1;j<2;j++)for(int l=-1;l<2;l++){int Y=y+j,X=x+l;if(Y>=0&&Y<oH&&X>=0&&X<oW)e=std::min(e,d[Y*oW+X]);}float s=ro[i]*.42f,sh=.86f+.14f*e;static const float SC[3]={.18f,.04f,.08f},WC[3]={.995f,.985f,.975f};float a=b[i*4+3],r[4];
        for(int c2=0;c2<3;c2++){float v=SC[c2]*s;v=d[i]*WC[c2]*sh+v*(1-d[i]);r[c2]=b[i*4+c2]+v*(1-a);}r[3]=d[i]+s*(1-d[i]);r[3]=a+r[3]*(1-a);for(int c2=0;c2<3;c2++)out[i*4+c2]=(u8)std::min(255.f,std::max(0.f,(r[3]>1e-4f?r[c2]/r[3]:0)*255+.5f));out[i*4+3]=(u8)std::min(255.f,std::max(0.f,r[3]*255+.5f));}return true;}
extern "C"{
EMSCRIPTEN_KEEPALIVE u8*stick_out(){return out.data();}EMSCRIPTEN_KEEPALIVE int stick_w(){return oW;}EMSCRIPTEN_KEEPALIVE int stick_h(){return oH;}
// bin: chibi.bin or props.bin; tex: all pictures as RGBA in the order of the texture table; girl>=0: a girl, otherwise the thing called name with a rotation
EMSCRIPTEN_KEEPALIVE int stick(const u8*bin,int len,const u8*tex,int tn,int girl,const char*name,float yaw,float pitch,float roll,int size){
    chibi::File f;if(!f.attach(bin,len))return -1;std::vector<Tx> T;size_t p=0;for(uint32_t i=0;i<f.h().nTextures;i++){auto&t=f.texture(i);T.push_back({tex+p,t.w,t.h});p+=(size_t)t.w*t.h*4;}if(p>(size_t)tn)return -2;col.assign(S*S*4,0);dep.assign(S*S,1);
    if(girl>=0){using namespace chibi;static const struct{Eyes e;Mouth m;Brows b;float yaw;}Q[8]={{EYES_HAPPY,MOUTH_BIG,BROWS_NORMAL,.25f},{EYES_OPEN,MOUTH_CLOSED,BROWS_NORMAL,-.3f},{EYES_SPARKLE,MOUTH_BIG,BROWS_NORMAL,.3f},{EYES_CLOSED,MOUTH_HALF,BROWS_NORMAL,-.2f},{EYES_OPEN,MOUTH_OPEN,BROWS_NORMAL,.3f},{EYES_OPEN,MOUTH_CLOSED,BROWS_NORMAL,-.25f},{EYES_OPEN,MOUTH_HALF,BROWS_NORMAL,.25f},{EYES_HAPPY,MOUTH_OPEN,BROWS_NORMAL,-.25f}};
        auto&q=Q[girl];const char*g=NAMES[girl];int k=f.findModel(g);if(k<0)return -3;Player P;P.play(f,f.findMotion(1),true);P.update(.4f);Face fc;fc.eyes=eyes(g,q.e);fc.mouth=mouth(g,q.m);fc.brows=brows(g,q.b);float C=std::cos(q.yaw)*1.16f,Z=std::sin(q.yaw)*1.16f;M4 R{{C,Z,0,0,-Z,C,0,0,0,0,1.16f,0,0,0,0,1}};const float*m=P.bones[6].m;V3 h=xf(R,{m[3],m[7],m[11]}),e{h.x,h.y-4,h.z+.35f},t{h.x,h.y,h.z+.16f};
        draw(f,f.model(k),P.pal,mul(persp(.25f,1,.1f,30),lookAt(e,t)),R,T.data(),{e,norm({-.4f,-.7f,.75f}),{1.02f,1,1},0,false},&fc);}
    else{int k=f.findModel(name);if(k<0)return -3;auto&m=f.model(k);V3 lo{m.lo[0],m.lo[1],m.lo[2]},hi{m.hi[0],m.hi[1],m.hi[2]},ce=(lo+hi)*.5f,s=hi-lo;float R=std::sqrt(dot(s,s))*.5f,D=R*8;V3 e{0,-D*std::cos(pitch),D*std::sin(pitch)};float C=std::cos(yaw),Z=std::sin(yaw);M4 a=basis({C,Z,0},{-Z,C,0},{0,0,1},{0,0,0});C=std::cos(roll);Z=std::sin(roll);a=mul(basis({C,0,Z},{0,1,0},{-Z,0,C},{0,0,0}),a);a=mul(a,basis({1,0,0},{0,1,0},{0,0,1},ce*-1));
        draw(f,m,nullptr,mul(persp(2*std::asin(R/D)*1.03f,1,D*.3f,D*3),lookAt(e,{0,0,0})),a,T.data(),{{a.m[12],a.m[13]-5,a.m[14]+3},{-.45f,-.45f,.77f},{1.05f,1.03f,1.03f},.7f,false},nullptr);}
    for(int i=0;i<S*S;i++){float*o=&col[i*4];float x=((i%S)-512)/470.f,y=(i/S-430)/395.f;if(o[3]<=.5f||(girl>=0&&x*x+y*y>1))o[0]=o[1]=o[2]=o[3]=0;else o[3]=1;}
    return die(size)?0:-4;}
}
