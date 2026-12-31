// bake FONT_FOLDER set0..set4 > glyphs : glyph atlas of the first screen. Rasterizing and packing are the same as in glyph() of src/gfx.cpp (PX, AS, order of fallback fonts).
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
static const float PX=56;static const int AS=2048;static const char*FN[]={"Neucha.ttf","BalsamiqSans-Bold.ttf","Yomogi-Regular.ttf","PTM55FT.ttf","DelaGothicOne-Regular.ttf"};
struct G{float x0,y0,x1,y1,u0,v0,u1,v1,adv;uint32_t ok;};struct E{uint32_t f,c;G g;};
static uint32_t u8(const char*&s){unsigned char c=*s++;if(c<128)return c;int n=c>=0xF0?3:c>=0xE0?2:1;uint32_t r=c&(0x3F>>n);while(n--&&*s)r=r<<6|(*s++&63);return r;}
int main(int n,char**v){if(n<7)return 1;std::vector<uint8_t> fd[5],im(AS*AS);stbtt_fontinfo fi[5];for(int i=0;i<5;i++){FILE*f=fopen((std::string(v[1])+FN[i]).c_str(),"rb");if(!f)return 2;fseek(f,0,SEEK_END);fd[i].resize(ftell(f));rewind(f);fread(fd[i].data(),1,fd[i].size(),f);fclose(f);if(!stbtt_InitFont(&fi[i],fd[i].data(),0))return 3;}
    std::vector<E> o;uint32_t ax=10,ay=1,ah=8;for(int y=0;y<8;y++)memset(&im[y*AS],255,8);/* white corner: rectangles are drawn with it */struct J{int f,s,gi,x0,y0,w,h;uint32_t c;float k,adv;};std::vector<J> js;
    for(int f=0;f<5;f++)for(const char*p=v[2+f];*p;){uint32_t c=u8(p);int s=f;if(!stbtt_FindGlyphIndex(&fi[f],c))for(int k:{2,1,4})if(stbtt_FindGlyphIndex(&fi[k],c)){s=k;break;}int gi=stbtt_FindGlyphIndex(&fi[s],c);if(!gi)continue;float k=stbtt_ScaleForPixelHeight(&fi[s],PX);int x0,y0,x1,y1,adv,lsb;stbtt_GetGlyphBitmapBox(&fi[s],gi,k,k,&x0,&y0,&x1,&y1);stbtt_GetGlyphHMetrics(&fi[s],gi,&adv,&lsb);js.push_back({f,s,gi,x0,y0,x1-x0,y1-y0,c,k,adv*k/PX});}
    std::stable_sort(js.begin(),js.end(),[](const J&a,const J&b){return a.h>b.h;});   // tall ones first: denser rows
    for(auto&j:js){G g{};g.adv=j.adv;g.ok=j.w>0&&j.h>0;if(g.ok){int w=j.w,h=j.h;const E*same=nullptr;if(j.s!=j.f)for(auto&e:o)if((int)e.f==j.s&&e.c==j.c)same=&e;if(same){o.push_back({(uint32_t)j.f,j.c,same->g});continue;}
            if(ax+w+3>AS){ax=1;ay+=ah+3;ah=0;}if(ay+h+3>AS){fprintf(stderr,"bake: the atlas is full\n");return 4;}stbtt_MakeGlyphBitmap(&fi[j.s],&im[(ay+1)*AS+ax+1],w,h,AS,j.k,j.k,j.gi);
            g.x0=(j.x0-1)/PX;g.y0=(j.y0-1)/PX;g.x1=(j.x0+w+1)/PX;g.y1=(j.y0+h+1)/PX;g.u0=ax/(float)AS;g.v0=ay/(float)AS;g.u1=(ax+w+2)/(float)AS;g.v1=(ay+h+2)/(float)AS;ax+=w+3;ah=std::max(ah,(uint32_t)h);}
        o.push_back({(uint32_t)j.f,j.c,g});}
    fprintf(stderr,"bake: %zu glyphs, %d%% of the atlas used\n",o.size(),(int)(100*(ay+ah)/AS));uint32_t h[8]={0x31594C47,(uint32_t)o.size(),(uint32_t)AS,ax,ay,ah,0,0};fwrite(h,1,32,stdout);fwrite(o.data(),sizeof(E),o.size(),stdout);fwrite(im.data(),1,im.size(),stdout);return 0;}
