/* Stage 224 freestanding bounded boot decoders. No libc or OS services. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define BAD 0
#define OK 1
#define U32MAX 0xffffffffu
/* Match the Stage 30 output reservation; native output is smaller. */
#define BOOT_MAX_OUTPUT 458752u
/* Boot-only, non-reentrant decoder. Initialize this state on every entry;
   the extension's NOLOAD workspace need not have been zeroed by the BIOS.
   Report only bytes already written, including within long LZ4 matches.
   The final notification is reserved for a successfully verified stream. */
typedef void (*Progress224)(u32 done);
static Progress224 progress224;
static u32 next224, total224;
static __inline__ __attribute__((always_inline)) void wrote224(u32 done){
    if(done>=next224 && done<total224){
        next224=done+1024u;
        if(progress224)progress224(done);
    }
}
static u32 le32(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
#define DEFLATE_WROTE244(n) wrote224(n)
#include "../common/inflate244.h"
static int lzss(const u8 *p,u32 n,u8 *o,u32 cap){u32 i=0,j=0,c,k,d;while(i<n){c=p[i++];k=(c&127)+((c&128)?3:1);if(c&128){if(n-i<2)return BAD;d=p[i]|(u32)p[i+1]<<8;i+=2;if(!df244_match(o,&j,cap,d,k))return BAD;}else{if(k>n-i||k>cap-j)return BAD;while(k--){o[j++]=p[i++];wrote224(j);}}}return j==cap;}
static int lz4len(const u8 *p,u32 n,u32 *i,u32 *k){u32 a;do{if(*i>=n)return BAD;a=p[(*i)++];if(*k>U32MAX-a)return BAD;*k+=a;}while(a==255);return OK;}
static int lz4(const u8 *p,u32 n,u8 *o,u32 cap){u32 i=0,j=0,t,k,d;while(i<n){t=p[i++];k=t>>4;if(k==15&&!lz4len(p,n,&i,&k))return BAD;if(k>n-i||k>cap-j)return BAD;while(k--){o[j++]=p[i++];wrote224(j);}if(i==n)return j==cap;if(n-i<2)return BAD;d=p[i]|(u32)p[i+1]<<8;i+=2;k=(t&15)+4;if((t&15)==15&&!lz4len(p,n,&i,&k))return BAD;if(!df244_match(o,&j,cap,d,k))return BAD;}return BAD;}
/* Raw LZMA1 with fixed lc=3, lp=0, pb=2, dictionary 1 MiB. The output
   itself is the dictionary; the bounded probability workspace is in .bss. */
#define PS 4
#define LIT 0x300
#define NUM_ST 12
#define LENP (2+PS*8*2+256)
typedef struct {u16 ism[12][PS],rep[12],g0[12],g1[12],g2[12],r0l[12][PS],slot[4][64],special[114],align[16],len[LENP],rlen[LENP],literal[8][LIT];} Probs;
static Probs prob;
typedef struct {const u8 *p;u32 n,i,range,code,err;} RC;
static void norm(RC *r){if(r->range<0x01000000u){if(r->i>=r->n){r->err=1;return;}r->range<<=8;r->code=(r->code<<8)|r->p[r->i++];}}
static u32 bit(RC *r,u16 *p){u32 bound=(r->range>>11)* *p,v;if(r->code<bound){r->range=bound;*p=(u16)(*p+((2048-*p)>>5));v=0;}else{r->range-=bound;r->code-=bound;*p=(u16)(*p-(*p>>5));v=1;}norm(r);return v;}
static u32 bt(RC *r,u16 *p,u32 n){u32 m=1,i;for(i=0;i<n;i++)m=(m<<1)|bit(r,p+m);return m-(1u<<n);}
static u32 rev(RC *r,u16 *p,u32 n){u32 m=1,v=0,i,b;for(i=0;i<n;i++){b=bit(r,p+m);m=(m<<1)|b;v|=b<<i;}return v;}
/* Special distance trees have an implicit base of -1 for slot 4; avoid
   forming a pointer before the array. */
static u32 special(RC *r,int base,u32 n){u32 m=1,v=0,i,b;for(i=0;i<n;i++){b=bit(r,prob.special+(base+(int)m));m=(m<<1)|b;v|=b<<i;}return v;}
static u32 direct(RC *r,u32 n){u32 v=0,b;while(n--){r->range>>=1;b=r->code>=r->range;if(b)r->code-=r->range;v=(v<<1)|b;norm(r);}return v;}
static u32 length(RC *r,u16 *p,u32 ps){if(!bit(r,p))return bt(r,p+2+ps*8,3);if(!bit(r,p+1))return 8+bt(r,p+2+PS*8+ps*8,3);return 16+bt(r,p+2+PS*16,8);}
static int lzma1(const u8 *p,u32 n,u8 *o,u32 cap){RC r={p,n,0,U32MAX,0,0};u32 j=0,state=0,r0=0,r1=0,r2=0,r3=0,ps,m,v,k,s,d,t,i,mb,b;u16 *q;if(n<5||p[0])return BAD;for(i=0;i<5;i++)r.code=(r.code<<8)|p[r.i++];if(r.code==U32MAX)return BAD;for(i=0;i<sizeof(prob);i+=2){((u8*)&prob)[i]=0;((u8*)&prob)[i+1]=4;}for(;;){ps=j&3;if(!bit(&r,&prob.ism[state][ps])){if(r.err||j==cap)return BAD;q=prob.literal[j?o[j-1]>>5:0];m=1;if(state>=7){if(r0>=j)return BAD;mb=o[j-r0-1];do{b=(mb>>7)&1;mb<<=1;v=bit(&r,q+((1+b)<<8)+m);m=(m<<1)|v;if(v!=b)break;}while(m<256);}while(m<256)m=(m<<1)|bit(&r,q+m);if(r.err)return BAD;o[j++]=(u8)m;wrote224(j);state=state<4?0:state<10?state-3:state-6;continue;}if(bit(&r,&prob.rep[state])){if(!bit(&r,&prob.g0[state])){if(!bit(&r,&prob.r0l[state][ps])){state=state<7?9:11;if(r.err||r0>=j||!df244_match(o,&j,cap,r0+1,1))return BAD;continue;}}else{if(!bit(&r,&prob.g1[state]))d=r1;else{if(!bit(&r,&prob.g2[state]))d=r2;else{d=r3;r3=r2;}r2=r1;}r1=r0;r0=d;}k=length(&r,prob.rlen,ps)+2;state=state<7?8:11;}else{r3=r2;r2=r1;r1=r0;k=length(&r,prob.len,ps)+2;state=state<7?7:10;s=bt(&r,prob.slot[k<6?k-2:3],6);if(s<4)r0=s;else{t=(s>>1)-1;d=(2|(s&1))<<t;if(s<14)d+=special(&r,(int)d-(int)s-1,t);else{d+=direct(&r,t-4)<<4;d+=rev(&r,prob.align,4);}r0=d;if(r0==U32MAX)return !r.err&&j==cap&&r.code==0&&r.i==n;}}if(r.err||r0>=j||!df244_match(o,&j,cap,r0+1,k))return BAD;}}
/* KCP2 LZSS, KCD3 DEFLATE, KCL3 LZ4, KCM3 LZMA. All share the 16-byte
   header. Decoder entry has cdecl ABI and checks the exact output length. */
__attribute__((section(".entry"),force_align_arg_pointer)) int boot_decode223(const u8 *src,u32 avail,u8 *dst,u32 expected,Progress224 notify){u32 magic,n,hash=2166136261u,i;int ok;if(avail<16||!expected||expected>BOOT_MAX_OUTPUT||le32(src+4)!=expected)return BAD;magic=le32(src);n=le32(src+8);if(n<=16||n>avail)return BAD;progress224=notify;next224=1024u;total224=expected;if(notify)notify(0);switch(magic){case 0x3250434b:ok=lzss(src+16,n-16,dst,expected);break;case 0x3344434b:ok=df244_inflate(src+16,n-16,dst,expected);break;case 0x334c434b:ok=lz4(src+16,n-16,dst,expected);break;case 0x334d434b:ok=lzma1(src+16,n-16,dst,expected);break;default:return BAD;}if(!ok)return BAD;for(i=0;i<expected;i++)hash=(hash^dst[i])*16777619u;if(hash!=le32(src+12))return BAD;if(notify)notify(expected);return OK;}
