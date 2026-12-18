/* One supervisor-owned FIFO. Only idle callbacks enter the worker. All user
 * strings and media identities are copied at enqueue; no caller VM survives
 * as part of a job. This is asynchronous to applications, not IRQ DMA. */
#include "../../userland/shell32/transfer300.h"
typedef struct { char name[256]; unsigned size,attr; } nc_item296;
typedef struct { unsigned drive,generation,writable; } nc_pane296;
static unsigned nc_len296(const char *s){unsigned n=0;while(s[n])n++;return n;}
static void nc_copy296(char *d,const char *s,unsigned cap){unsigned i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static char nc_upper296(char c){return c>='a'&&c<='z'?c-32:c;}
static int nc_eq296(const char *a,const char *b){while(*a&&nc_upper296(*a)==nc_upper296(*b)){a++;b++;}return nc_upper296(*a)==nc_upper296(*b);}
static int nc_fat297(unsigned d){return d=='C'||(d>='E'&&d<='Z');}
static int nc_pack297(char *out,const char *s){
    unsigned n=0,e=0;int ext=0;for(unsigned i=0;i<11;i++)out[i]=' ';out[11]=0;
    while(*s){char c=nc_upper296(*s++);if(c=='.'&&!ext&&n){ext=1;continue;}
        if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;
        if(ext){if(e==3)return 0;out[8+e++]=c;}else{if(n==8)return 0;out[n++]=c;}}
    return n&&(!ext||e);
}
static ul_shell54 *tm_service300;
static ul_platform43 *tm_platform300;
static int nc_req297(const nc_pane296 *v,unsigned op,const char *path,unsigned off,void *buf,unsigned n,rede_request54 *r){
    *r=(rede_request54){.version=REDE54_ABI,.op=op,.offset=off,.length=n};
    if(v->drive=='C'){
        if(v->generation!=tm_service300->dos_epoch288)return 0;
        nc_copy296(r->path,path,256);return !fileop(tm_service300,tm_platform300,0,r,buf);
    }
    if(!nc_fat297(v->drive)||!v->generation||v->generation>65535u||nc_len296(path)>=254)return 0;
    r->path[0]=(char)v->drive;r->path[1]=':';nc_copy296(r->path+2,path,254);r->flags=v->generation<<16;
    return !usb_request69(tm_service300,tm_platform300,0,r,buf);
}
static int cd_stat300(rede_cd56 *r){
    iso_node55 n;if(!tm_service300->cd||!cd_path56(r->path)||!iso_lookup55(tm_service300->cd,r->path+2,&n))return 1;
    r->size=n.size;r->attr=1u|((n.flags&2)?16u:0u);r->result=0;return 0;
}
static int cd_next300(rede_cd56 *r){
    iso_node55 n,entry;if(!tm_service300->cd||!cd_path56(r->path)||!iso_lookup55(tm_service300->cd,r->path+2,&n))return 1;
    int rc=iso_next55(tm_service300->cd,&n,&r->offset,&entry,r->name);if(rc<0)return 1;
    r->result=(unsigned)rc;if(rc){r->size=entry.size;r->attr=1u|((entry.flags&2)?16u:0u);}return 0;
}
static int nc_size297(const nc_pane296 *v,const char *path,unsigned size){
    if(nc_fat297(v->drive)){rede_request54 r;return nc_req297(v,R54_OPEN,path,0,0,0,&r)&&r.size==size;}
    rede_cd56 r={0};nc_copy296(r.path,path,256);return !cd_stat300(&r)&&!(r.attr&16)&&r.size==size;
}
static int nc_readfile297(const nc_pane296 *v,const char *path,unsigned off,void *buf,unsigned n){
    if(nc_fat297(v->drive)){rede_request54 r;return nc_req297(v,R54_READ,path,off,buf,n,&r)&&r.result==n;}
    iso_node55 f;rede_cd56 r={0};nc_copy296(r.path,path,256);
    return tm_service300->cd&&cd_path56(r.path)&&iso_lookup55(tm_service300->cd,r.path+2,&f)&&!(f.flags&2)&&off<=f.size&&n<=f.size-off&&iso_read55(tm_service300->cd,&f,off,buf,n);
}
static int nc_rename297(const nc_pane296 *v,const char *from,const char *to,int dir){
    rede_request54 r;return nc_req297(v,dir?R54_RENAME_DIR130:R54_RENAME117,from,0,(void *)to,nc_len296(to)+1,&r);
}
static unsigned clock_call300(rede_request54 *r){return fileop(tm_service300,tm_platform300,0,r,0)?1u:0u;}
#define RedeFsCall clock_call300
#define RedeCdStat cd_stat300
#define RedeCdNext cd_next300
#include "../../userland/shell32/fat_transfer298.h"
#undef RedeFsCall
#undef RedeCdStat
#undef RedeCdNext

typedef struct {rede_transfer300 wire;unsigned epoch,paused,started;} tm_slot300;
struct ul_transfer_queue300 {
    unsigned next,active; /* active = slot+1 */
    tm_slot300 slot[TM300_SLOTS];
    nc_pane296 src,dst;
    tm_job298 job;
};
static int live300(unsigned state){return state>=TM300_QUEUED&&state<=TM300_CLEANING;}
int ul_transfer_busy300(const ul_shell54 *s){
    if(s&&s->transfer300)for(unsigned i=0;i<TM300_SLOTS;i++)if(live300(s->transfer300->slot[i].wire.state))return 1;
    return 0;
}
int ul_transfer_amiga_active300(const ul_shell54 *s){
    const struct ul_transfer_queue300 *q=s?s->transfer300:0;
    return q&&q->active&&q->slot[q->active-1].wire.operation==TM300_AMIGA;
}
static int overlaps300(const char *a,const char *b){return tm_inside298(a,b)||tm_inside298(b,a);}
int ul_transfer_protect300(const ul_shell54 *s,unsigned drive,const char *path,ul32 space){
    const struct ul_transfer_queue300 *q=s?s->transfer300:0;
    if(!q||!q->active||!*path)return 0;
    const tm_slot300 *a=&q->slot[q->active-1];const rede_transfer300 *w=&a->wire;
    if(w->operation==TM300_AMIGA)return drive=='C'&&(!space||space!=s->transfer_amiga_space300)&&overlaps300(path,"AMIGA      /ADF        ");
    return (drive==w->source_drive&&overlaps300(path,w->from))||
        (w->operation!=TM300_DELETE&&drive==w->target_drive&&(overlaps300(path,w->to)||(a->started&&overlaps300(path,q->job.temp))));
}
static struct ul_transfer_queue300 *queue300(ul_shell54 *s,ul_platform43 *p){
    if(!s->transfer300&&p->alloc&&p->release){s->transfer300=p->alloc(p->ctx,sizeof *s->transfer300);if(s->transfer300){ul8 *b=(ul8 *)s->transfer300;for(unsigned i=0;i<sizeof *s->transfer300;i++)b[i]=0;}}
    return s->transfer300;
}
static unsigned submit300(ul_shell54 *s,ul_platform43 *p,rede_transfer300 *w){
    if(s->format_pending||s->format_space197)return 0;
    struct ul_transfer_queue300 *q=queue300(s,p);if(!q||q->next==0xffffffffu)return 0;
    unsigned slot=TM300_SLOTS,old=0xffffffffu;
    for(unsigned i=0;i<TM300_SLOTS;i++){rede_transfer300 *v=&q->slot[i].wire;
        if(!v->id){slot=i;break;}if(!live300(v->state)&&v->id<old){slot=i;old=v->id;}}
    if(slot==TM300_SLOTS)return 0;
    w->id=++q->next;w->index=slot;w->state=TM300_QUEUED;
    q->slot[slot]=(tm_slot300){.wire=*w,.epoch=s->dos_epoch288};return w->id;
}
static int path300(unsigned drive,char *path){
    if(drive=='D')return cd_path56(path)&&path[3]!=0;
    return nc_fat297(drive)&&validpath(path,0)&&(drive=='C'||nc_len296(path)<254);
}
static int media300(ul_shell54 *s,unsigned drive,unsigned gen,int wr){
    if(drive=='D')return !wr&&s->cd!=0;
    if(drive=='C')return s->mounted&&(!wr||s->fs.write);
    if(!nc_fat297(drive)||!s->usb_fs||!gen||gen>65535u)return 0;
    ul32 g=0;fat32 *f=s->usb_fs(s->usb_ctx,(char)drive,0,&g);return f&&g==gen&&(!wr||f->write);
}
static int submit_user300(ul_shell54 *s,ul_platform43 *p,rede_transfer300 *r){
    if(r->operation<TM300_COPY||r->operation>TM300_DELETE||r->directory>1||!path300(r->source_drive,r->from))return 0;
    if(!media300(s,r->source_drive,r->source_generation,r->operation!=TM300_COPY))return 0;
    if(r->operation!=TM300_DELETE&&(!path300(r->target_drive,r->to)||!media300(s,r->target_drive,r->target_generation,1)))return 0;
    if(r->source_drive=='C'&&(ul_swap_path144(r->from)||regpath160(r->from)||regdir160(r->from)))return 0;
    if(r->operation!=TM300_DELETE&&r->target_drive=='C'&&(ul_swap_path144(r->to)||regpath160(r->to)||regdir160(r->to)))return 0;
    rede_transfer300 w={.version=TM300_ABI,.command=TM300_SUBMIT,.operation=r->operation,.source_drive=r->source_drive,.target_drive=r->target_drive,
        .source_generation=r->source_generation,.target_generation=r->target_generation,.directory=r->directory,.size=r->size};
    nc_copy296(w.from,r->from,256);if(r->operation!=TM300_DELETE)nc_copy296(w.to,r->to,256);
    if(!submit300(s,p,&w))return 0;
    *r=w;return 1;
}
unsigned ul_transfer_amiga_enqueue300(ul_shell54 *s,ul_platform43 *p,const char *arg){
    if(!s->transfer_amiga300||!arg||!arg[0]||nc_len296(arg)>=256)return 0;
    if(!s->mounted){rede_request54 r={.flags=REDE290_MOUNT_REUSE};if(mount(s,&r))return 0;}
    rede_transfer300 w={.version=TM300_ABI,.operation=TM300_AMIGA,.source_drive='C',.target_drive='C'};
    nc_copy296(w.from,arg,256);return submit300(s,p,&w);
}
static void finish300(struct ul_transfer_queue300 *q,rede_transfer300 *w,unsigned result){
    w->result=result;w->state=result==TM298_OK?TM300_DONE:result==TM298_CANCELLED?TM300_CANCELLED:TM300_ERROR;
    q->active=0;
}
static void snapshot300(tm_job298 *j,rede_transfer300 *w){
    w->bytes_lo=(unsigned)j->progress.bytes;w->bytes_hi=(unsigned)(j->progress.bytes>>32);w->files=j->progress.files;w->dirs=j->progress.dirs;
    w->rate=tm_rate298(&j->progress);w->file_offset=j->offset;w->file_size=j->size;nc_copy296(w->current,j->file_src,256);
}
static void transfer_step300(ul_shell54 *s,struct ul_transfer_queue300 *q){
    if(!q->active){unsigned slot=TM300_SLOTS,old=0xffffffffu;
        for(unsigned i=0;i<TM300_SLOTS;i++)if(q->slot[i].wire.state==TM300_QUEUED&&q->slot[i].wire.id<old){old=q->slot[i].wire.id;slot=i;}
        if(slot==TM300_SLOTS)return;
        q->active=slot+1;
    }
    tm_slot300 *a=&q->slot[q->active-1];rede_transfer300 *w=&a->wire;
    if(w->state==TM300_PAUSED)return;
    if(w->state==TM300_QUEUED){
        if((w->source_drive=='C'||w->target_drive=='C')&&a->epoch!=s->dos_epoch288){finish300(q,w,TM298_FAILED);return;}
        w->state=TM300_RUNNING;
        if(w->operation==TM300_AMIGA){
            int rc=s->transfer_amiga300?s->transfer_amiga300(s->transfer_ctx300,1,w->from,w):-1;
            a->started=rc==0;
            if(rc)finish300(q,w,rc>0?TM298_OK:TM298_FAILED);
            return;
        }
        if(!media300(s,w->source_drive,w->source_generation,w->operation!=TM300_COPY)||(w->operation!=TM300_DELETE&&!media300(s,w->target_drive,w->target_generation,1))){finish300(q,w,TM298_FAILED);return;}
        q->src=(nc_pane296){w->source_drive,w->source_drive=='C'?a->epoch:w->source_generation,w->operation!=TM300_COPY};
        q->dst=(nc_pane296){w->target_drive,w->target_drive=='C'?a->epoch:w->target_generation,1};
        tm_job298 *j=&q->job;j->active=0;j->result=0;j->offset=j->size=j->file_active=0;j->file_src[0]=0;j->progress=(tm_progress298){0};
        if(w->operation==TM300_DELETE&&!w->directory){
            int ok=nc_size297(&q->src,w->from,w->size)&&tm_op298(&q->src,R54_DELETE,w->from);w->files=ok;finish300(q,w,ok?TM298_OK:TM298_FAILED);return;
        }
        int ok=w->operation==TM300_DELETE?tm_delete_start298(j,&q->src,w->from):tm_start298(j,&q->src,&q->dst,w->from,w->to,w->size,w->directory,w->operation==TM300_MOVE);
        if(!ok){finish300(q,w,j->result?j->result:TM298_FAILED);return;}
        a->started=1;snapshot300(j,w);return;
    }
    if(w->operation==TM300_AMIGA){
        int rc=s->transfer_amiga300?s->transfer_amiga300(s->transfer_ctx300,w->state==TM300_CLEANING?3:2,0,w):-1;
        if(rc)finish300(q,w,w->state==TM300_CLEANING&&rc>0?TM298_CANCELLED:rc>0?TM298_OK:TM298_FAILED);
        return;
    }
    tm_job298 *j=&q->job;
    if(w->state==TM300_CLEANING&&j->phase!=TM298_CLEANUP)tm_cancel298(j);
    if(j->active)tm_step298(j);
    snapshot300(j,w);
    if(!j->active)finish300(q,w,j->result);
    else if(j->phase==TM298_CLEANUP)w->state=TM300_CLEANING;
}
void ul_transfer_tick300(ul_shell54 *s,ul_platform43 *p){
    if(!s||!s->transfer300||s->format_pending||tm_service300)return;
    tm_service300=s;tm_platform300=p;transfer_step300(s,s->transfer300);tm_platform300=0;tm_service300=0;
}
void ul_transfer_drop300(ul_shell54 *s,ul_platform43 *p){
    if(!s||!s->transfer300)return;
    /* Emergency teardown cannot perform unbounded I/O. Normal shutdown is
     * refused while jobs exist. Staged FAT copies may remain after a fault. */
    if(ul_transfer_amiga_active300(s)&&s->transfer_amiga300){
        rede_transfer300 *w=&s->transfer300->slot[s->transfer300->active-1].wire;
        (void)s->transfer_amiga300(s->transfer_ctx300,4,0,w);
    }
    p->release(p->ctx,s->transfer300);s->transfer300=0;
}
static int control300(struct ul_transfer_queue300 *q,rede_transfer300 *r){
    if(r->command==TM300_LIST){if(r->index>=TM300_SLOTS)return 0;unsigned i=r->index;*r=q?q->slot[i].wire:(rede_transfer300){0};r->version=TM300_ABI;r->index=i;return 1;}
    if(!q||!r->id)return 0;
    for(unsigned i=0;i<TM300_SLOTS;i++)if(q->slot[i].wire.id==r->id){tm_slot300 *a=&q->slot[i];rede_transfer300 *w=&a->wire;
        if(r->command==TM300_PAUSE){if(w->state!=TM300_RUNNING&&w->state!=TM300_QUEUED)return 0;a->paused=w->state;w->state=TM300_PAUSED;}
        else if(r->command==TM300_RESUME){if(w->state!=TM300_PAUSED)return 0;w->state=a->paused;}
        else if(r->command==TM300_CANCEL){if(!live300(w->state)||w->state==TM300_CLEANING)return 0;
            if(q->active==i+1&&a->started)w->state=TM300_CLEANING;
            else {w->state=TM300_CANCELLED;w->result=TM298_CANCELLED;if(q->active==i+1)q->active=0;}}
        else if(r->command!=TM300_QUERY)return 0;
        *r=*w;return 1;
    }
    return 0;
}
static ul32 transfer_service300(ul_shell54 *s,ul_platform43 *p,ul32 space,rede_request54 *r){
    rede_transfer300 w;
    if(r->path[0]||r->flags||r->offset||r->length!=sizeof w||!ul_user_range(p,space,r->buffer,sizeof w,1)||
       !ul_copy46(p,space,r->buffer,&w,sizeof w,0)||w.version!=TM300_ABI)return REDE54_ERR;
    if(w.from[255]||w.to[255])return REDE54_ERR;
    int ok=w.command==TM300_SUBMIT?submit_user300(s,p,&w):control300(s->transfer300,&w);
    return ok&&ul_copy46(p,space,r->buffer,&w,sizeof w,1)?0:REDE54_ERR;
}
