#ifndef REDE_DOS_EXEC289_H
#define REDE_DOS_EXEC289_H
/* Load unregistered standalone images as data only, then validate the exact
 * snapshot that will be mapped. Never enter the trusted cooperative loader. */
#include "../dos21_288.h"
#include "../invoke.h"
#include "launch160.h"
#define DOS_EXEC_MAX289 UL_MAX_IMAGE

typedef struct {
    void *ctx;
    fat32 *(*volume)(void *,const char *,int,ul32 *);
    iso_fs55 *iso;
    ul_backend *backend;
} dos_exec_source289;

static unsigned dos_image_read289(const dos_exec_source289 *s,const char *name,int iso,ul8 **out,ul32 *size)
{
    char path[256],local[256];unsigned k=0;
    *out=0;*size=0;
    /* launch_fat_path160 enforces bounded 8.3 components and EXE extension. */
    if(name[0]!='/'&&name[0]!='\\')return 3;
    local[k++]='C';local[k++]=':';
    while(*name&&k<sizeof local-1)local[k++]=*name++;
    if(*name)return 3;
    local[k]=0;
    if(!launch_fat_path160(local,path))return 3;
    ul32 n,got=0,epoch;fatfile f;iso_node55 node;
    if(iso){
        if(!s->iso||!s->iso->mounted)return 2;
        k=0;
        for(const char *p=path;*p;p+=12){
            if(k+13>=sizeof local)return 3;
            local[k++]='/';
            for(unsigned j=0;j<8&&p[j]!=' ';j++)local[k++]=p[j];
            if(p[8]!=' '){local[k++]='.';for(unsigned j=8;j<11&&p[j]!=' ';j++)local[k++]=p[j];}
            if(!p[11])break;
        }
        local[k]=0;
        if(!iso_lookup55(s->iso,local,&node)||(node.flags&2))return 2;
        n=node.size;
    }else{
        fat32 *fs=s->volume?s->volume(s->ctx,path,0,&epoch):0;
        if(!fs||fat_open(fs,path,&f))return 2;
        n=f.size;
    }
    if(n<64||n>DOS_EXEC_MAX289)return 11;
    ul_backend *b=s->backend;
    ul8 *image=b->alloc(b->ctx,n);
    if(!image)return 8;
    if(iso?!iso_read55(s->iso,&node,0,image,n):(fat_read(&f,image,n,&got)||got!=n)){
        b->release(b->ctx,image);return 30;
    }
    *out=image;*size=n;return 0;
}
static unsigned dos_image_load289(const dos_exec_source289 *s,const char *name,int gui,ul8 **out,ul32 *size)
{
    *out=0;*size=0;
    if(!name||!*name)return 3;
    /* Explicit paths are exact: no fallback to another disk or directory. */
    if(name[1]==':'){
        char drive=name[0];
        if(drive=='c'||drive=='C')return dos_image_read289(s,name+2,0,out,size);
        if(drive=='d'||drive=='D')return dos_image_read289(s,name+2,1,out,size);
        return 15;
    }
    if(*name=='/'||*name=='\\')return dos_image_read289(s,name,1,out,size);
    char file[16],path[64];unsigned area=0;
    if(!launch_name160(name,file,&area))return 3;
    /* Relative ISO paths retain the existing /DBASE and /WIN32/APPS convention. */
    const char *dirs[4]={"/","/WIN32/APPS/","/DBASE/","/"};
    unsigned order[4]={0,gui?1u:2u,gui?2u:1u,3};
    unsigned count=4;
    if(area){order[0]=area;count=1;}
    for(unsigned i=0;i<count;i++){
        unsigned d=order[i],n=0;
        const char *p=dirs[d];while(*p)path[n++]=*p++;
        p=file;while(*p)path[n++]=*p++;path[n]=0;
        unsigned rc=dos_image_read289(s,path,d!=0,out,size);
        if(rc!=2)return rc;
    }
    return 2;
}
/* The original PE parser is authoritative; subsystem and image policy are
 * inspected only after parse success. Reserve VM heap and call-gate space. */
static unsigned dos_image_validate289(const ul8 *image,ul32 n,ul_pe *pe,ul32 *base,unsigned *sub)
{
    *sub=0;*base=0;
    if(!ul_pe_parse(image,n,pe)||(pe->flags&UL_DLL))return 11;
    unsigned subsystem=launch_pe160(image,image+launch_u32_160(image+60));
    if(subsystem!=2&&subsystem!=3)return 11;
    *sub=subsystem; /* also report mismatch for otherwise unsupported PE images */
    if(pe->dir[1][0]||pe->dir[12][0]||ul_pe_packed120(pe,image))return 11;
    ul32 va=pe->base;
    if(va<UL_USER_LOW||va>=UL_VM_LOW||pe->size>UL_VM_LOW-va){
        if(!pe->dir[5][0]||(pe->flags&1u)||pe->size>UL_VM_LOW-UL_USER_LOW)return 11;
        va=UL_USER_LOW;
    }
    *sub=subsystem;*base=va;return 0;
}
#endif
