/* Fast CRILAYLA unpacker, built on the fly by nnpsp.py when a C compiler is there. */
#include <stdint.h>
#include <string.h>
typedef struct{const uint8_t*s;long ip;uint64_t b;int n;}S;
static unsigned g(S*s,int k){while(s->n<k){s->b=(s->b<<8)|(s->ip>=0?s->s[s->ip]:0);s->ip--;s->n+=8;}s->n-=k;return(unsigned)((s->b>>s->n)&((1u<<k)-1));}
int layla(const uint8_t*src,long n,uint8_t*out,long us){S s={src,n-1,0,0};long w=us-1;static const int V[4]={2,3,5,8};
 while(w>=0){if(g(&s,1)){long o=g(&s,13)+3,c=3;int i;unsigned t;for(i=0;i<4;i++){t=g(&s,V[i]);c+=t;if(t!=(1u<<V[i])-1)break;}if(i==4)do{t=g(&s,8);c+=t;}while(t==255&&s.ip>-16);
  for(;c-->0&&w>=0;w--){if(w+o>=us)return -1;out[w]=out[w+o];}}else out[w--]=g(&s,8);}return 0;}
