#include "../userland/amiga/adf.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct{unsigned blocks;unsigned char *b;} mem297;
static int rd(void *c,unsigned n,unsigned char *b){mem297 *m=c;assert(n<m->blocks);memcpy(b,m->b+n*512,512);return 1;}
static int wr(void *c,unsigned n,const unsigned char *b){mem297 *m=c;assert(n<m->blocks);memcpy(m->b+n*512,b,512);return 1;}
static int produce(void *c,unsigned char *b,unsigned n){unsigned *at=c;for(unsigned i=0;i<n;i++)b[i]=(unsigned char)((*at+i)%251);*at+=n;return 1;}
static int check(void *c,const unsigned char *b,unsigned n){unsigned *at=c;for(unsigned i=0;i<n;i++)assert(b[i]==(unsigned char)((*at+i)%251));*at+=n;return 1;}
int main(void){
 mem297 a={8192,calloc(8192,512)},b={8192,calloc(8192,512)},large={65536,calloc(65536,512)};assert(a.b&&b.b&&large.b);
 adf174 x={&a,rd,wr,a.blocks},y={&b,rd,wr,b.blocks},z={&large,rd,wr,large.blocks};
 assert(adf_format_empty297(&x,"OFS",0)&&adf_format_empty297(&y,"FFS",1)&&adf_format_empty297(&z,"Large",1));
 assert(adf_probe(&x)&&adf_probe(&y)&&adf_probe(&z)&&adf_kind297(&x)==0&&adf_kind297(&y)==1);
 unsigned before,total,after,at=0,n=2200000;assert(adf_space(&x,&before,&total)&&total>4064);
 assert(adf_mkdir(&x,"Tools")&&adf_write_file297(&x,"Tools/Payload",n,produce,&at)&&at==n);
 at=0;assert(adf_read_file(&x,"Tools/Payload",check,&at)&&at==n);
 assert(adf_clone(&x,"Tools",&y,""));at=0;assert(adf_read_file(&y,"Tools/Payload",check,&at)&&at==n);
 assert(adf_remove(&x,"Tools")&&adf_space(&x,&after,&total)&&before==after);
 assert(adf_clone(&y,"Tools",&x,""));at=0;assert(adf_read_file(&x,"Tools/Payload",check,&at)&&at==n);
 assert(adf_remove(&y,"Tools")&&adf_probe(&y));
 large.b[3]=3;assert(!adf_probe(&z));free(a.b);free(b.b);free(large.b);
 puts("ADF297 OFS/FFS, multi-bitmap, extension headers, 2.2MB round trip and 32MiB geometry OK");return 0;
}
