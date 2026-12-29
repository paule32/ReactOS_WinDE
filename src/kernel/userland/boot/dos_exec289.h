#ifndef REDE_DOS_EXEC289_H
#define REDE_DOS_EXEC289_H
/* Load unregistered standalone images as data only, then validate the exact
 * snapshot that will be mapped. Linked processes use a separate loader with
 * a source restricted to the validated EXE and the text KERNEL32. */
#include "../dos21_288.h"
#include "../invoke.h"
#include "launch160.h"
#define DOS_EXEC_MAX289 UL_MAX_IMAGE

typedef struct {
    void *ctx;
    fat32 *(*volume)(void *,const char *,int,ul32 *);
    iso_fs55 *iso;
    ul_backend *backend;
    fat32 *(*removable)(void *, char);
} dos_exec_source289;

static unsigned dos_image_read289(const dos_exec_source289 *s,const char *name,char drive,ul8 **out,ul32 *size)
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
    if(drive=='D'){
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
        fat32 *fs;
        if(drive=='E')fs=s->removable?s->removable(s->ctx,drive):0;
        else fs=s->volume?s->volume(s->ctx,path,0,&epoch):0;
        if(!fs||fat_open(fs,path,&f))return 2;
        n=f.size;
    }
    if(n<64||n>DOS_EXEC_MAX289)return 11;
    ul_backend *b=s->backend;
    ul8 *image=b->alloc(b->ctx,n);
    if(!image)return 8;
    if(drive=='D'?!iso_read55(s->iso,&node,0,image,n):(fat_read(&f,image,n,&got)||got!=n)){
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
        if(drive>='a'&&drive<='z')drive-='a'-'A';
        if(drive=='C'||drive=='D'||(drive=='E'&&s->removable))
            return dos_image_read289(s,name+2,drive,out,size);
        return 15;
    }
    if(*name=='/'||*name=='\\')return dos_image_read289(s,name,'D',out,size);
    char file[16],path[64];unsigned area=0;
    if(!launch_name160(name,file,&area))return 3;
    const char *dirs[]={"/","/WIN32/APPS/","/DBASE/","/DBASE/GUI/","/DBASE/TUI/","/"};
    unsigned order[]={0,gui?LAUNCH_WIN32:LAUNCH_DBASE_TUI,gui?LAUNCH_DBASE_GUI:LAUNCH_DBASE,
                       gui?LAUNCH_DBASE_TUI:LAUNCH_WIN32,gui?LAUNCH_DBASE:LAUNCH_DBASE_GUI,5};
    unsigned count=sizeof order/sizeof *order;
    if(area){order[0]=area;count=1;}
    for(unsigned i=0;i<count;i++){
        unsigned d=order[i],n=0;
        const char *p=dirs[d];while(*p)path[n++]=*p++;
        p=file;while(*p)path[n++]=*p++;path[n]=0;
        unsigned rc=dos_image_read289(s,path,d?'D':'C',out,size);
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
    if(ul_pe_packed120(pe,image))return 11;
    if(pe->dir[1][0]){
        if(subsystem!=3||pe->dir[1][1]<40)return 11;
    }else if(pe->dir[12][0])return 11;
    ul32 va=pe->base;
    if(va<UL_USER_LOW||va>=UL_VM_LOW||pe->size>UL_VM_LOW-va){
        if(!pe->dir[5][0]||(pe->flags&1u)||pe->size>UL_VM_LOW-UL_USER_LOW)return 11;
        va=UL_USER_LOW;
    }
    *sub=subsystem;*base=va;return 0;
}
/* A DOS32 process can import the build-verified text KERNEL32 only.
 * Parsing mapped bytes also supports the normal full-section PE packing. */
static inline int dos_imports386(const ul_pe *pe,const ul8 *mapped)
{
    ul32 r=pe->dir[1][0],size=pe->dir[1][1];
    static const char name[]="KERNEL32.DLL";
    if(!r)return 1;
    for(ul32 i=0;i+20<=size;i+=20){
        const ul8 *d=mapped+r+i;
        ul32 dll=ul_get32(d+12),iat=ul_get32(d+16);
        if(!dll&&!iat&&!ul_get32(d)&&!ul_get32(d+4)&&!ul_get32(d+8))
            return i!=0;
        if(!dll||!iat||ul_get32(d+4)||ul_get32(d+8)||!ul_pe_range(pe,dll,sizeof name))
            return 0;
        for(unsigned j=0;j<sizeof name;j++){
            unsigned c=mapped[dll+j];
            if(c>='a'&&c<='z')c-='a'-'A';
            if(c!=(unsigned char)name[j])return 0;
        }
    }
    return 0;
}

#define DOS_ROOT386 "DOS386  EXE"
#define DOS_K32_386 "DBASE      /KERNEL32DLL"
typedef struct {
    ul8 *image;
    ul32 size;
    ul_image_source50 trusted;
    void *ctx;
} dos_link_source386;

static int dos_link_image386(void *opaque,const char *path,const ul_backend *b,ul8 **out,ul32 *size)
{
    dos_link_source386 *s=opaque;
    *out=0;
    *size=0;
    if(launch_eq160(path,DOS_ROOT386)&&s->image){
        *out=s->image;
        *size=s->size;
        s->image=0; /* The loader now owns the already validated snapshot. */
        return 1;
    }
    return launch_eq160(path,DOS_K32_386)&&s->trusted&&s->trusted(s->ctx,path,b,out,size);
}

static inline ul_process *dos_link_spawn386(ul_loader50 *loader,ul_processes *ps,ul_platform43 *platform,
                                     ul_shared50 *shared,fat32 *fs,ul32 base,dos_link_source386 *source)
{
    ul_process *p=ul_spawn_source50(loader,ps,platform,shared,fs,DOS_ROOT386,base,"DBASE      ",
                                     0,0,dos_link_image386,source);
    if(source->image){
        ps->ops.release(ps->ops.ctx,source->image);
        source->image=0;
    }
    if(p){
        /* Static imports are resolved. No file source survives the call. */
        loader->source=0;
        loader->source_ctx=0;
        loader->fs=0;
    }
    return p;
}
#endif
