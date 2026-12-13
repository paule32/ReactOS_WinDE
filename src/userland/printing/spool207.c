/* Local durable staging. Only complete documents are published as TXT/PRN. */
#include "spool207.h"
#include "../netapps/files.h"
static struct {unsigned used,id,offset,raw,page,failed;} jobs[16];
static int handle(void *h){uintptr_t i=(uintptr_t)h;return i>=1&&i<=16&&jobs[i-1].used?(int)i-1:-1;}
static void path(unsigned id,const char *ext,char b[24]){
    const char *prefix="SPOOL      /P"; unsigned i=0;while(prefix[i]){b[i]=prefix[i];i++;}
    for(int k=6;k>=0;k--){b[i+(unsigned)k]=(char)('0'+id%10);id/=10;} i+=7;
    for(unsigned k=0;k<3;k++)b[i++]=ext[k];b[i]=0;
}
static int op(unsigned id,const char *ext,unsigned action,unsigned off,void *p,unsigned n,rede_request54 *q){char b[24];path(id,ext,b);return fs72(action,b,off,p,n,q);}
PS_API int PS_CALL OpenPrinterA(char *name,void **out,void *defaults){
    if(!out)return 0;*out=0;if(defaults|| (name&&*name&&!eq70(name,"SPOOL")))return 0;
    for(unsigned i=0;i<16;i++)if(!jobs[i].used){jobs[i].used=1;*out=(void*)(uintptr_t)(i+1);return 1;}return 0;
}
PS_API int PS_CALL AbortPrinter(void *h){int k=handle(h);rede_request54 q;if(k<0||!jobs[k].id)return 0;
    int rc=op(jobs[k].id,"TMP",R54_DELETE,0,0,0,&q);jobs[k].id=jobs[k].offset=jobs[k].page=jobs[k].failed=0;return !rc;}
PS_API int PS_CALL ClosePrinter(void *h){int k=handle(h);if(k<0)return 0;int ok=!jobs[k].id||AbortPrinter(h);wipe70(&jobs[k],sizeof jobs[k]);return ok;}
PS_API uint32_t PS_CALL StartDocPrinterA(void *h,uint32_t level,unsigned char *info){
    int k=handle(h);if(k<0||jobs[k].id||level!=1||!info)return 0;REDE_DOC_INFO_1A *d=(void*)info;
    if(d->pOutputFile||!d->pDatatype||(!eq70(d->pDatatype,"TEXT")&&!eq70(d->pDatatype,"RAW")&&!eq70(d->pDatatype,"RICH")))return 0;
    rede_request54 q;if(fs72(R54_MOUNT,"",0,0,0,&q))return 0;
    (void)fs72(R54_MKDIR,"SPOOL      ",0,0,0,&q);
    for(unsigned id=1;id<=2048;id++){
        if(!op(id,"TXT",R54_OPEN,0,0,0,&q)||!op(id,"PRN",R54_OPEN,0,0,0,&q)||!op(id,"RPT",R54_OPEN,0,0,0,&q)||!op(id,"TMP",R54_OPEN,0,0,0,&q))continue;
        if(op(id,"TMP",R54_CREATE,0,0,0,&q))return 0;
        jobs[k].id=id;jobs[k].offset=jobs[k].page=jobs[k].failed=0;jobs[k].raw=eq70(d->pDatatype,"RAW")?1: eq70(d->pDatatype,"RICH")?2:0;return id;
    }return 0;
}
PS_API int PS_CALL StartPagePrinter(void *h){int k=handle(h);if(k<0||!jobs[k].id||jobs[k].page||jobs[k].failed)return 0;jobs[k].page=1;return 1;}
PS_API int PS_CALL EndPagePrinter(void *h){int k=handle(h);if(k<0||!jobs[k].page||jobs[k].failed)return 0;jobs[k].page=0;return 1;}
PS_API int PS_CALL WritePrinter(void *h,void *p,uint32_t n,uint32_t *written){int k=handle(h);if(written)*written=0;
    if(k<0||!jobs[k].id||jobs[k].failed||!written||(!p&&n)||n>PRINT207_MAX-jobs[k].offset)return 0;
    while(n){unsigned z=n>512?512:n;rede_request54 q;if(op(jobs[k].id,"TMP",R54_EXTEND,jobs[k].offset,(char*)p+*written,z,&q)||q.result!=z){jobs[k].failed=1;return 0;}jobs[k].offset+=z;*written+=z;n-=z;}return 1;
}
PS_API int PS_CALL EndDocPrinter(void *h){int k=handle(h);if(k<0||!jobs[k].id||jobs[k].page||jobs[k].failed||!jobs[k].offset)return 0;
    char dst[24];path(jobs[k].id,jobs[k].raw==1?"PRN":jobs[k].raw==2?"RPT":"TXT",dst);rede_request54 q;
    if(op(jobs[k].id,"TMP",R54_RENAME117,0,dst,len70(dst)+1,&q)){jobs[k].failed=1;return 0;}
    jobs[k].id=jobs[k].offset=0;return 1;
}
