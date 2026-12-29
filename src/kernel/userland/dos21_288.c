#include "dos21_288.h"
#include "../../common/dos21_287.h"
#include "../../common/dos21_386.h"
#define E_BADFUNC 1u
#define E_NOFILE 2u
#define E_PATH 3u
#define E_HANDLES 4u
#define E_ACCESS 5u
#define E_HANDLE 6u
#define E_MEMORY 8u
#define E_BLOCK 9u
#define E_FORMAT 11u
#define E_DRIVE 15u
#define E_WRITE 29u
#define E_READ 30u
#define E_BUSY 32u
#define IO_LIMIT 65535u
#define FE_READ288 0xfedcu
#define FE_UNLOAD288 0xfeddu
#define FE_CATALOG288 0xfedeu
static int error(ul_trap46 *f, ul32 code){f->eax=code;f->flags|=1u;return 0;}
static int success(ul_trap46 *f, ul32 value){f->eax=value;f->flags&=~1u;return 0;}
static void clear(void *ptr, ul32 n){ul8 *p=ptr;while(n--)*p++=0;}
ul_dos_state288 *ul_dos_state_get288(ul_processes *ps, ul_process *p, int create)
{
    if(!ps||!p||p<ps->slots||p>=ps->slots+UL_PROCESS_LIMIT)return 0;
    struct ul_dos_state288 **q=&ps->dos288[p-ps->slots];
    if(!*q&&create&&ps->ops.alloc){*q=ps->ops.alloc(ps->ops.ctx,sizeof(**q));if(*q)clear(*q,sizeof(**q));}
    return *q;
}
void ul_dos_append288(ul_processes *ps, ul_process *p, const char *b, ul32 n)
{
    ul_dos_state288 *d=ul_dos_state_get288(ps,p,1);
    if(!d)return;
    while(n--){if(d->output_len<DOS288_OUTPUT)d->output[d->output_len++]=*b;else d->output_dropped=1;b++;}
}
/* NUL paths, or DOS '$' strings. Validate the entire input before effects. */
static int userstr(ul_service49 *t,ul_process *p,ul32 va,char *b,ul32 cap,char end,ul32 *n)
{
    for(ul32 i=0;i<cap;i++){
        if(va>0xffffffffu-i||!ul_copy46(t->platform,p->space,va+i,b+i,1,0))return 0;
        if(b[i]==end){b[i]=0;*n=i;return 1;}
    }
    return 0;
}
/* Accept only C: root-relative FAT 8.3 paths (or a root-relative bare name).
 * No traversal, devices, UNC, ambiguous packed names or other drives. */
int ul_dos_path288(const char *s,char packed[256])
{
    unsigned n=0;
    if(!s||!*s)return 0;
    if(s[1]==':'){if(s[0]!='C'&&s[0]!='c')return 0;s+=2;if(*s!='/'&&*s!='\\')return 0;}
    if(*s=='/'||*s=='\\')s++;
    while(*s){
        if(n>244)return 0;
        char part[11];for(unsigned j=0;j<11;j++)part[j]=' ';
        unsigned base=0,ext=0,dot=0;
        while(*s&&*s!='/'&&*s!='\\'){
            unsigned c=(ul8)*s++;
            if(c=='.'&&!dot){dot=1;continue;}
            if(c>='a'&&c<='z')c-=32;
            if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;
            if(dot){if(ext==3)return 0;part[8+ext++]=(char)c;}
            else {if(base==8)return 0;part[base++]=(char)c;}
        }
        if(!base||(dot&&!ext))return 0;
        /* Reserved DOS device names do not resolve as regular files. */
        if((base==3&&((part[0]=='C'&&part[1]=='O'&&part[2]=='N')||
                      (part[0]=='N'&&part[1]=='U'&&part[2]=='L')||
                      (part[0]=='P'&&part[1]=='R'&&part[2]=='N')||
                      (part[0]=='A'&&part[1]=='U'&&part[2]=='X'))) ||
           (base==4&&((part[0]=='C'&&part[1]=='O'&&part[2]=='M')||
                      (part[0]=='L'&&part[1]=='P'&&part[2]=='T'))&&part[3]>='1'&&part[3]<='9'))return 0;
        for(unsigned j=0;j<11;j++)packed[n++]=part[j];
        if(*s){s++;if(!*s)return 0;packed[n++]='/';}
    }
    packed[n]=0;return n!=0;
}
static int file_writable(fatfile *f)
{
    ul8 sector[512];
    return f->fs->write&&f->dir_off<=480&&!f->fs->read(f->fs->ctx,f->dir_lba,sector)&&!(sector[f->dir_off+11]&1);
}
static int path_equal(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int output(ul_service49 *t,ul_process *p,const char *b,ul32 n)
{
    if(t->dos_standalone288){
        if(!ul_dos_state_get288(t->processes,p,1))return 0;
        ul_dos_append288(t->processes,p,b,n);return 1;
    }
    return t->dos_output288&&t->dos_output288(t->dos21_ctx,b,n);
}
static int open_file(ul_service49 *t,ul_process *p,ul_trap46 *f,int create)
{
    char name[256],path[256];ul32 n,epoch;fatfile ff;
    unsigned mode=create?2:f->eax&255u;
    if(mode>2||(create&&(f->ecx&~32u)))return error(f,E_BADFUNC);
    if(!userstr(t,p,f->edx,name,sizeof name,0,&n)||!n)return error(f,E_PATH);
    unsigned iso=(name[0]=='D'||name[0]=='d')&&name[1]==':';
    if(iso)name[0]='C';
    if(!ul_dos_path288(name,path))return error(f,E_PATH);
    if(iso&&mode)return error(f,E_ACCESS);
    if(!iso&&!t->dos_volume288)return error(f,E_BADFUNC);
    ul_dos_state288 *d=ul_dos_state_get288(t->processes,p,1);
    if(!d)return error(f,E_MEMORY);
    unsigned k=0;while(k<DOS288_FILES&&d->file[k].used)k++;
    if(k==DOS288_FILES)return error(f,E_HANDLES);
    if(iso){
        char absolute[256];unsigned z=0;
        for(const char *a=path;*a;){
            absolute[z++]='/';for(unsigned j=0;j<8&&a[j]!=' ';j++)absolute[z++]=a[j];
            if(a[8]!=' '){absolute[z++]='.';for(unsigned j=8;j<11&&a[j]!=' ';j++)absolute[z++]=a[j];}
            if(!a[11])break;
            a+=12;
        }
        absolute[z]=0;
        ul_dos_file288 *h=&d->file[k];clear(h,sizeof *h);
        if(!t->dos_iso288||!iso_lookup55(t->dos_iso288,absolute,&h->node)||(h->node.flags&2))return error(f,E_NOFILE);
        h->used=1;h->iso=1;return success(f,k+5);
    }
    fat32 *fs=t->dos_volume288(t->dos21_ctx,path,mode!=0,&epoch);
    if(!fs)return error(f,E_ACCESS);
    /* DOS sharing rule: no conflicting writer in any DOS process. */
    for(unsigned i=0;i<UL_PROCESS_LIMIT;i++){
        ul_dos_state288 *other=t->processes->dos288[i];if(!other)continue;
        for(unsigned j=0;j<DOS288_FILES;j++){
            ul_dos_file288 *h=&other->file[j];
            if(h->used&&!h->iso&&h->epoch==epoch&&path_equal(h->path,path)&&(mode||h->mode))return error(f,E_BUSY);
        }
    }
    if(!fat_open(fs,path,&ff)){
        if(mode&&!file_writable(&ff))return error(f,E_ACCESS);
        if(create&&fat_truncate(&ff,0))return error(f,E_WRITE);
    }else if(!create)return error(f,E_NOFILE);
    else if(fat_create(fs,path,&ff))return error(f,E_ACCESS);
    ul_dos_file288 *h=&d->file[k];clear(h,sizeof *h);
    for(unsigned j=0;j<sizeof h->path;j++){h->path[j]=path[j];if(!path[j])break;}
    h->used=1;h->mode=mode;h->epoch=epoch;h->lba=ff.dir_lba;h->off=ff.dir_off;
    return success(f,k+5);
}
static int file_io(ul_service49 *t,ul_process *p,ul_trap46 *f,int write)
{
    ul32 handle=f->ebx,n=f->ecx,done=0,epoch;ul8 b[4096];fatfile ff;
    if(n>IO_LIMIT)return error(f,E_BADFUNC);
    if(write&&(handle==1||handle==2)){
        if(n&&!ul_user_range(t->platform,p->space,f->edx,n,0))return error(f,E_ACCESS);
        while(done<n){ul32 chunk=n-done;if(chunk>sizeof b)chunk=sizeof b;
            if(!ul_copy46(t->platform,p->space,f->edx+done,b,chunk,0)||!output(t,p,(char*)b,chunk))
                return done?success(f,done):error(f,E_WRITE);
            done+=chunk;
        }
        return success(f,done);
    }
    ul_dos_state288 *d=ul_dos_state_get288(t->processes,p,0);
    if(handle<5||handle-5>=DOS288_FILES||!d||!d->file[handle-5].used)return error(f,E_HANDLE);
    ul_dos_file288 *h=&d->file[handle-5];
    if((write&&h->mode==0)||(!write&&h->mode==1))return error(f,E_ACCESS);
    if(n&&!ul_user_range(t->platform,p->space,f->edx,n,!write))return error(f,E_ACCESS);
    if(h->iso){
        if(write)return error(f,E_ACCESS);
        if(!t->dos_iso288||!t->dos_iso288->mounted||h->pos>h->node.size)return error(f,E_HANDLE);
        if(n>h->node.size-h->pos)n=h->node.size-h->pos;
        while(done<n){ul32 chunk=n-done;if(chunk>sizeof b)chunk=sizeof b;
            if(!iso_read55(t->dos_iso288,&h->node,h->pos,b,chunk)||!ul_copy46(t->platform,p->space,f->edx+done,b,chunk,1))
                return done?success(f,done):error(f,E_READ);
            done+=chunk;h->pos+=chunk;
        }
        return success(f,done);
    }
    fat32 *fs=t->dos_volume288?t->dos_volume288(t->dos21_ctx,h->path,write,&epoch):0;
    if(!fs||epoch!=h->epoch||fat_open(fs,h->path,&ff)||ff.dir_lba!=h->lba||ff.dir_off!=h->off||
       h->pos>ff.size||fat_seek(&ff,h->pos))return error(f,E_HANDLE);
    if(write&&!file_writable(&ff))return error(f,E_ACCESS);
#ifdef REDE_FREESTANDING
    if(write&&fat_touch296(&ff))return error(f,E_WRITE);
#endif
    if(write&&!n){if(fat_truncate(&ff,h->pos))return error(f,E_WRITE);return success(f,0);}
    while(done<n){
        ul32 chunk=n-done,got=0;if(chunk>sizeof b)chunk=sizeof b;
        int rc;
        if(write){
            if(!ul_copy46(t->platform,p->space,f->edx+done,b,chunk,0))return done?success(f,done):error(f,E_ACCESS);
            rc=fat_write_extend(&ff,b,chunk,&got);
        }else{
            rc=fat_read(&ff,b,chunk,&got);
            if(got&&!ul_copy46(t->platform,p->space,f->edx+done,b,got,1))return done?success(f,done):error(f,E_ACCESS);
        }
        done+=got;h->pos+=got;
        if(rc)return done?success(f,done):error(f,write?E_WRITE:E_READ);
        if(got<chunk)break;
    }
    return success(f,done);
}
static ul_process *vector_owner(ul_service49 *t,ul_process *p,unsigned k,ul32 *addr)
{
    ul_dos_state288 *d=ul_dos_state_get288(t->processes,p,0);
    if(d&&d->vector[k]){*addr=d->vector[k];return p;}
    for(unsigned i=0;i<UL_PROCESS_LIMIT;i++){
        ul_process *q=&t->processes->slots[i];d=t->processes->dos288[i];
        if(q->state==UL_RESIDENT&&d&&d->vector[k]){*addr=d->vector[k];return q;}
    }
    *addr=0;return 0;
}
static int code_pointer(ul_service49 *t,ul_process *p,ul32 va)
{
    return va>=p->base&&va-p->base<p->size&&ul_user_range(t->platform,p->space,va,1,0)&&
           !ul_user_range(t->platform,p->space,va,1,1);
}
int ul_dos_vector288(ul_gate49 *g,ul_trap46 *f,unsigned k)
{
    ul_service49 *t=g->service;ul32 addr=0,value=0;
    ul_process *p=t->processes?ul_process_find(t->processes,t->pid):0;
    if(!p||p->state!=UL_RUNNING||!t->platform||!t->dos21||t->exit_requested||k>=DOS288_VECTORS)return error(f,E_BADFUNC);
    ul_process *owner=vector_owner(t,p,k,&addr);
    if(!owner||!code_pointer(t,owner,addr))return error(f,E_BADFUNC);
    /* stdcall handler(eax,ebx,ecx,edx,esi,edi,ebp): RET 28. */
    ul32 args[7]={f->eax,f->ebx,f->ecx,f->edx,f->esi,f->edi,f->ebp};
    if(owner==p){
        ul32 stack[8]={f->eip,args[0],args[1],args[2],args[3],args[4],args[5],args[6]};
        if(f->esp<sizeof stack||!ul_copy46(t->platform,p->space,f->esp-sizeof stack,stack,sizeof stack,1))return error(f,E_ACCESS);
        f->esp-=sizeof stack;f->eip=addr;f->flags&=~1u;return 0;
    }
    if(t->dos_resident_call288||!t->dos_callback288||!t->dos_callback288(t->dos21_ctx,owner,addr,args,&value))return error(f,E_ACCESS);
    return success(f,value);
}
int ul_dos_dispatch288(ul_gate49 *g,ul_trap46 *f)
{
    ul_service49 *t=g->service;ul_process *p=ul_process_find(t->processes,t->pid);
    ul32 ax=f->eax&65535u;
    if(ax==REDE_DOS21_EXEC)ax=0x4b00;
    ul32 ah=ax>>8,al=ax&255u;
    ul_dos_state288 *d;
    if(ax==FE_CATALOG288){char name[256];ul32 n;
        if(!t->dos_catalog288||!userstr(t,p,f->edx,name,sizeof name,0,&n)||!n)return error(f,E_BADFUNC);
        return success(f,t->dos_catalog288(t->dos21_ctx,name));}
    if(ax==FE_READ288){
        d=ul_dos_state_get288(t->processes,p,0);
        ul32 n=d?d->output_len:0;if(n>f->ecx)n=f->ecx;
        if(n&&!ul_copy46(t->platform,p->space,f->edx,d->output,n,1))return error(f,E_ACCESS);
        if(d){for(ul32 i=n;i<d->output_len;i++)d->output[i-n]=d->output[i];d->output_len-=n;
            f->ebx=d->output_dropped;if(!d->output_len)d->output_dropped=0;}
        else f->ebx=0;
        return success(f,n);
    }
    if(ax==FE_UNLOAD288){
        ul_process *q=ul_process_find(t->processes,f->ebx);
        d=q?ul_dos_state_get288(t->processes,q,0):0;
        if(!q||q->state!=UL_RESIDENT||!d||(d->parent!=p->pid&&(!t->dos_control288||!t->dos_control288(t->dos21_ctx,p))))return error(f,E_ACCESS);
        if(!ul_process_exit(t->processes,q->pid,0)||!ul_process_reap(t->processes,q->pid))return error(f,E_ACCESS);
        return success(f,0);
    }
    switch(ah){
    case 0x09:{char b[1024];ul32 n;
        if(!userstr(t,p,f->edx,b,sizeof b,'$',&n))return error(f,E_ACCESS);
        if(!output(t,p,b,n))return error(f,E_WRITE);
        return success(f,0x24);}
    case 0x25:case 0x35:{
        if(al<0x60||al>0x67)return error(f,E_ACCESS);
        unsigned k=al-0x60;ul32 addr=0;ul_process *owner=vector_owner(t,p,k,&addr);
        if(ah==0x35){f->ebx=addr;f->edx=owner?owner->pid:0;return success(f,0);}
        if((owner&&owner!=p)||(f->edx&&!code_pointer(t,p,f->edx)))return error(f,E_ACCESS);
        d=ul_dos_state_get288(t->processes,p,1);if(!d)return error(f,E_MEMORY);
        d->vector[k]=f->edx;return success(f,0);}
    case 0x31:{
        if(!g->call_mode||t->dos_standalone288!=DOS288_STANDALONE||t->dos_resident_call288)return error(f,E_BADFUNC);
        unsigned count=0;for(unsigned i=0;i<UL_PROCESS_LIMIT;i++)if(t->processes->slots[i].state==UL_RESIDENT)count++;
        if(count>=DOS288_RESIDENT_MAX)return error(f,E_MEMORY);
        d=ul_dos_state_get288(t->processes,p,1);if(!d)return error(f,E_MEMORY);
        /* Retain whole private address space; flat paragraph request is advisory. */
        if(f->edx>0x0fffffffu)return error(f,E_MEMORY);
        for(unsigned i=0;i<UL_PROCESS_LIMIT;i++){
            ul_dos_state288 *other=t->processes->dos288[i];
            if(t->processes->slots[i].state==UL_RESIDENT&&other)
                for(unsigned j=0;j<DOS288_VECTORS;j++)if(d->vector[j]&&other->vector[j])return error(f,E_BUSY);
        }
        d->retained_paragraphs=f->edx;for(unsigned i=0;i<DOS288_FILES;i++)d->file[i].used=0;
        f->flags&=~1u;g->cpu->result=al;g->completion=3;return 1;}
    case 0x3c:return open_file(t,p,f,1);
    case 0x3d:return open_file(t,p,f,0);
    case 0x3e:
        d=ul_dos_state_get288(t->processes,p,0);
        if(f->ebx<5||f->ebx-5>=DOS288_FILES||!d||!d->file[f->ebx-5].used)return error(f,E_HANDLE);
        d->file[f->ebx-5].used=0;return success(f,0);
    case 0x3f:return file_io(t,p,f,0);
    case 0x40:return file_io(t,p,f,1);
    case 0x48:{ul32 addr;
        if(!f->ebx||f->ebx>(UL_VM_HIGH-UL_VM_LOW)/16u)return error(f,E_MEMORY);
        addr=ul_vm_alloc(t->platform,p->space,f->ebx*16u);
        return addr?success(f,addr):error(f,E_MEMORY);}
    case 0x49:return ul_vm_free(t->platform,p->space,f->ebx)?success(f,0):error(f,E_BLOCK);
    case 0x4b:{char name[256];ul32 n,result=0,resident=0;
        if(al||f->ebx||!t->dos_exec288||t->dos_resident_call288)return error(f,E_BADFUNC);
        if(!userstr(t,p,f->edx,name,sizeof name,0,&n)||!n)return error(f,E_PATH);
        d=ul_dos_state_get288(t->processes,p,1);if(!d)return error(f,E_MEMORY);
        if(!t->dos_standalone288)d->output_len=d->output_dropped=0;
        unsigned rc=t->dos_exec288(t->dos21_ctx,p,name,&result,&resident);
        if(rc)return error(f,rc);
        f->ebx=resident;return success(f,result);}
    default:return error(f,E_BADFUNC);
    }
}
