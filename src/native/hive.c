#include "native.h"
/* Two preallocated files. Commit header last; caller must provide durable sector writes. */
static u32 crc(const u8*p,u32 n){u32 c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u & (0u-(c&1)));}return ~c;}
static void put(u8*p,u32 v){for(int i=0;i<4;i++)p[i]=(u8)(v>>(i*8));}
static u32 get(const u8*p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static int rd(fatfile*f,u32 pos,void*b,u32 n){u32 d;return fat_seek(f,pos)||fat_read(f,b,n,&d)||d!=n;}
static int wr(fatfile*f,u32 pos,const void*b,u32 n){u32 d;return fat_seek(f,pos)||fat_write(f,b,n,&d)||d!=n;}
static int check(fatfile*f,void*b,u32 n,u32*seq){u8 h[512];if(f->size<512||n>f->size-512||rd(f,0,h,512)||get(h)!=0x31485652||get(h+8)!=n||rd(f,512,b,n)||crc(b,n)!=get(h+12))return -1;*seq=get(h+4);return 0;}
int hive_load_checked(fatfile*a,fatfile*b,void*out,u32 n,u32*seq,int (*validate)(const u8*)){u32 x=0,y=0;int va=!check(a,out,n,&x);if(va&&validate&&!validate(out))va=0;int vb=!check(b,out,n,&y);if(vb&&validate&&!validate(out))vb=0;if(!va&&!vb)return -1;if(va&&(!vb||x>=y)){if(check(a,out,n,&x)||(validate&&!validate(out)))return -1;*seq=x;}else *seq=y;return 0;}
int hive_load(fatfile*a,fatfile*b,void*out,u32 n,u32*seq){return hive_load_checked(a,b,out,n,seq,0);}
int hive_save(fatfile*a,fatfile*b,const void*data,u32 n,u32 seq){fatfile*f=seq&1?b:a;u8 h[512]={0};if(f->size<512||n>f->size-512||wr(f,0,h,512)||wr(f,512,data,n))return -1;put(h,0x31485652);put(h+4,seq);put(h+8,n);put(h+12,crc(data,n));return wr(f,0,h,512)?-1:0;}
