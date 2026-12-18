#include "../userland/amiga/adf.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct{unsigned blocks,high;unsigned char *b;} mem;
static int rd(void *c,unsigned n,unsigned char *b){mem *m=c;assert(n<m->blocks);memcpy(b,m->b+(size_t)n*512,512);return 1;}
static int wr(void *c,unsigned n,const unsigned char *b){mem *m=c;assert(n<m->blocks);if(n>m->high)m->high=n;memcpy(m->b+(size_t)n*512,b,512);return 1;}
static int produce(void *c,unsigned char *b,unsigned n){unsigned *at=c;for(unsigned i=0;i<n;i++)b[i]=(unsigned char)((*at+i)%251);*at+=n;return 1;}
static int check(void *c,const unsigned char *b,unsigned n){unsigned *at=c;for(unsigned i=0;i<n;i++)assert(b[i]==(unsigned char)((*at+i)%251));*at+=n;return 1;}
static unsigned be(const unsigned char *b){return (unsigned)b[0]<<24|(unsigned)b[1]<<16|(unsigned)b[2]<<8|b[3];}
int main(void){
 mem a={ADF_MAX_BLOCKS297,0,calloc(ADF_MAX_BLOCKS297,512)},b={ADF_MAX_BLOCKS297,0,calloc(ADF_MAX_BLOCKS297,512)};assert(a.b&&b.b);
 adf174 x={&a,rd,wr,a.blocks},y={&b,rd,wr,b.blocks};
 assert(adf_format_empty297(&x,"OFS256",0)&&adf_format_empty297(&y,"FFS256",1));
 assert(adf_probe(&x)&&adf_probe(&y));
 unsigned before,total,after,at=0,n=34u*1024*1024;assert(adf_space(&y,&before,&total)&&total>524000);
 unsigned ext=be(b.b+((size_t)b.blocks/2)*512+104*4);assert(ext>65535&&ext<b.blocks);
 assert(adf_mkdir(&x,"Tools")&&adf_write_file297(&x,"Tools/Payload",n,produce,&at)&&at==n);
 assert(adf_clone_begin298(&x,"Tools",&y,""));adf_transfer298 info;
 for(unsigned i=0;i<5;i++)assert(adf_clone_step298(&info)==2);
 assert(info.bytes>0&&info.bytes<n);adf_clone_cancel298();assert(adf_probe(&y)&&adf_space(&y,&after,&total)&&after==before&&!adf_isdir(&y,"Tools"));
 assert(adf_clone_begin298(&x,"Tools",&y,""));unsigned steps=0;int rc;do{rc=adf_clone_step298(&info);assert(++steps<10000);}while(rc==2);assert(rc==1&&info.bytes==n&&info.files==1&&info.dirs==1);
 at=0;assert(adf_read_file(&y,"Tools/Payload",check,&at)&&at==n);assert(adf_probe(&y));
 assert(adf_remove(&y,"Tools")&&adf_space(&y,&after,&total)&&after==before);
 unsigned char *e=b.b+(size_t)ext*512;unsigned char saved[4];memcpy(saved,e,4);memcpy(e,e+4,4);assert(!adf_probe(&y));memcpy(e,saved,4);assert(adf_probe(&y));
 free(a.b);free(b.b);printf("ADF298 256 MiB OFS/FFS, bitmap extension, 34 MiB file and cooperative copy/cancel (%u steps) OK\n",steps);return 0;
}
