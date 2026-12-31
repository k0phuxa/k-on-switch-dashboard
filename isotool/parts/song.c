// Concert songs: two ATRAC3+ tracks (without drums and drums only) -> 48 kHz, mix, Ogg Vorbis. Also CRILAYLA unpacking (crilayla.c).
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavutil/opt.h>
#include <libavutil/channel_layout.h>
#include <vorbis/vorbisenc.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <emscripten.h>
typedef unsigned char u8;static unsigned g32(const u8*p){return p[0]|p[1]<<8|p[2]<<16|(unsigned)p[3]<<24;}static int g16(const u8*p){return p[0]|p[1]<<8;}
typedef struct{short*d;int n,cap;}Pcm;   // n: pairs
static int dec(const u8*w,int len,Pcm*o,int rate){
    const u8*f=0,*d=0;int fn=0,dn=0;for(int p=12;p+8<=len;){unsigned s=g32(w+p+4);if(!memcmp(w+p,"fmt ",4)){f=w+p+8;fn=s;}if(!memcmp(w+p,"data",4)){d=w+p+8;dn=s;break;}p+=8+s+(s&1);}
    if(!f||!d||fn<40)return -1;if(dn>len-(int)(d-w))dn=len-(int)(d-w);
    const AVCodec*c=avcodec_find_decoder(AV_CODEC_ID_ATRAC3P);if(!c)return -2;AVCodecContext*x=avcodec_alloc_context3(c);int ba=g16(f+12);
    x->sample_rate=g32(f+4);av_channel_layout_default(&x->ch_layout,g16(f+2));x->block_align=ba;if(avcodec_open2(x,c,0)<0)return -3;
    SwrContext*sw=0;AVChannelLayout st=AV_CHANNEL_LAYOUT_STEREO;if(swr_alloc_set_opts2(&sw,&st,AV_SAMPLE_FMT_S16,rate,&x->ch_layout,x->sample_fmt,x->sample_rate,0,0)<0||swr_init(sw)<0)return -4;
    AVPacket*k=av_packet_alloc();AVFrame*r=av_frame_alloc();u8*b=calloc(1,ba+64);
    for(int p=0;;p+=ba){int end=p+ba>dn;if(end)avcodec_send_packet(x,0);else{memcpy(b,d+p,ba);k->data=b;k->size=ba;avcodec_send_packet(x,k);}
        for(;;){int e=avcodec_receive_frame(x,r);if(e<0&&!(end&&e==AVERROR_EOF))break;int in=e<0?0:r->nb_samples,mx=in*2+8192;
            if(o->n+mx>o->cap){o->cap=(o->n+mx)*3/2;o->d=realloc(o->d,o->cap*4);if(!o->d)return -5;}
            u8*q=(u8*)(o->d+o->n*2);int g=swr_convert(sw,&q,mx,in?(const u8**)r->extended_data:0,in);if(g>0)o->n+=g;if(e<0)break;}
        if(end)break;}
    free(b);av_packet_free(&k);av_frame_free(&r);swr_free(&sw);avcodec_free_context(&x);return o->n;}
static u8*out;static int outN,outC;static void put(const void*p,int n){if(outN+n>outC){outC=(outN+n)*2;out=realloc(out,outC);}memcpy(out+outN,p,n);outN+=n;}
static int page(ogg_page*g){put(g->header,g->header_len);put(g->body,g->body_len);return 0;}
EMSCRIPTEN_KEEPALIVE u8*song_out(void){return out;}
static int enc(const int*d,int n,double g,float q){
    outN=0;vorbis_info vi;vorbis_info_init(&vi);if(vorbis_encode_init_vbr(&vi,2,48000,q))return -10;vorbis_comment vc;vorbis_comment_init(&vc);vorbis_dsp_state v;vorbis_analysis_init(&v,&vi);vorbis_block vb;vorbis_block_init(&v,&vb);
    ogg_stream_state os;ogg_stream_init(&os,39);ogg_packet p,k,r;ogg_page og;vorbis_analysis_headerout(&v,&vc,&p,&k,&r);ogg_stream_packetin(&os,&p);ogg_stream_packetin(&os,&k);ogg_stream_packetin(&os,&r);while(ogg_stream_flush(&os,&og))page(&og);
    for(int i=0;i<=n;){int m=n-i<1024?n-i:1024;if(m){float**f=vorbis_analysis_buffer(&v,m);for(int j=0;j<m;j++)for(int c=0;c<2;c++){double s=d[(i+j)*2+c]*g;s=s>32700?32700:s<-32700?-32700:trunc(s);f[c][j]=s/32768;}}
        vorbis_analysis_wrote(&v,m);while(vorbis_analysis_blockout(&v,&vb)==1){vorbis_analysis(&vb,0);vorbis_bitrate_addblock(&vb);while(vorbis_bitrate_flushpacket(&v,&p)){ogg_stream_packetin(&os,&p);while(ogg_stream_pageout(&os,&og))page(&og);}}if(!m)break;i+=m;}
    while(ogg_stream_flush(&os,&og))page(&og);return outN;}
EMSCRIPTEN_KEEPALIVE int song(const u8*a,int an,const u8*b,int bn){
    Pcm A={0},B={0};int e;if((e=dec(a,an,&A,48000))<0||(e=dec(b,bn,&B,48000))<0)return e;int n=A.n<B.n?A.n:B.n;int*m=malloc((size_t)n*8);if(!m)return -5;for(int i=0;i<n*2;i++)m[i]=A.d[i]+B.d[i];free(A.d);free(B.d);
    int*h=calloc(65537,4);for(int i=0;i<n*2;i++){int v=abs(m[i]);h[v>65536?65536:v]++;}int t=0,pk=65536;for(;pk>1;pk--){t+=h[pk];if(t>=2000)break;}free(h);double g=31000./pk;if(g>1)g=1;e=enc(m,n,g,.3f);free(m);return e;}
// background tune: exactly the segment from the header (a loop), 48 kHz, volume db
EMSCRIPTEN_KEEPALIVE int bgm(const u8*a,int an,double db){
    unsigned total=0,skip=0;for(int p=12;p+8<=an;){unsigned s=g32(a+p+4);if(!memcmp(a+p,"fact",4)&&s>=12){total=g32(a+p+8);skip=g32(a+p+16);break;}p+=8+s+(s&1);}
    Pcm A={0};int e=dec(a,an,&A,44100);if(e<0)return e;if(!total||total>30000000||skip+total>(unsigned)A.n){free(A.d);return -6;}
    SwrContext*w=0;AVChannelLayout st=AV_CHANNEL_LAYOUT_STEREO;if(swr_alloc_set_opts2(&w,&st,AV_SAMPLE_FMT_S16,48000,&st,AV_SAMPLE_FMT_S16,44100,0,0)<0||swr_init(w)<0)return -4;
    int m=(int)floor(total*48000./44100+.5),cap=m+8192,n=0;short*o=calloc(cap,4);const u8*in=(const u8*)(A.d+skip*2);u8*q=(u8*)o;int g=swr_convert(w,&q,cap,&in,total);if(g>0)n=g;q=(u8*)(o+n*2);g=swr_convert(w,&q,cap-n,0,0);swr_free(&w);free(A.d);
    int*d=malloc((size_t)m*8);for(int i=0;i<m*2;i++)d[i]=o[i];free(o);e=enc(d,m,pow(10,db/20),.25f);free(d);return e;}
