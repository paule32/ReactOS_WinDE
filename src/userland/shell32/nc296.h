#ifndef REDE_NC296_H
#define REDE_NC296_H
/* Shared Commander model. Only checked filesystem calls cross
 * Ring 3. C: paths are packed 8.3, D: paths are absolute ISO names. */
#include "abi.h"
#if defined(_WIN32) || defined(REDE_ASYNC300)
#define NC_ASYNC300 1
#include "transfer_client300.h"
#endif
#define NC_PAGE296 64u
#define NC_VIEW296 1024u
typedef struct { char name[256]; unsigned size,attr; } nc_item296;
typedef struct {
    char path[256];
    unsigned drive,base,count,sel,top,more,error,generation,writable;
    nc_item296 item[NC_PAGE296];
} nc_pane296;
typedef struct {
    nc_pane296 p[2];
    unsigned active,side,viewer,offset,file_size,view_drive,view_at,view_n,view_valid;
    char file[256],label[256];
    unsigned view_generation,operation;
    unsigned queue300,queue_index300,last_job300;
    char notice[96],rename[13];
    unsigned char data[NC_VIEW296];
} nc_state296;
typedef void (*nc_put296)(void *,unsigned,unsigned,char,unsigned);
static unsigned nc_len296(const char *s){unsigned n=0;while(s[n])n++;return n;}
static void nc_copy296(char *d,const char *s,unsigned cap){unsigned i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static char nc_upper296(char c){return c>='a'&&c<='z'?c-32:c;}
static int nc_eq296(const char *a,const char *b){while(*a&&nc_upper296(*a)==nc_upper296(*b)){a++;b++;}return nc_upper296(*a)==nc_upper296(*b);}
static int nc_command296(const char *s,unsigned drive){
    char name[64];unsigned n=0;
    while(*s&&n+1<sizeof name){char c=*s++;name[n++]=c=='\\'?'/':nc_upper296(c);}name[n]=0;
    if(*s)return 0;
    const char *p=name;if(p[0]=='D'&&p[1]==':')p+=2;
    if(nc_eq296(p,"NC32")||nc_eq296(p,"NC32.EXE"))return 1;
    return nc_eq296(p,drive==3?"/DBASE/APPS/NC32.EXE":"/WIN32/APPS/NC32.EXE")||
           nc_eq296(p,drive==3?"/DBASE/APPS/NC32":"/WIN32/APPS/NC32");
}
static void nc_short296(char *d,const char *s){unsigned n=0;for(unsigned i=0;i<8&&s[i]!=' ';i++)d[n++]=s[i];if(s[8]!=' '){d[n++]='.';for(unsigned i=8;i<11&&s[i]!=' ';i++)d[n++]=s[i];}d[n]=0;}
static int nc_join296(const nc_pane296 *p,const char *leaf,char *out){
    unsigned n=nc_len296(p->path),k=nc_len296(leaf),sep=n&&p->path[n-1]!='/';
    if(n+sep+k>=256)return 0;
    nc_copy296(out,p->path,256);if(sep)out[n++]='/';nc_copy296(out+n,leaf,256-n);return 1;
}
/* USB paths include the pinned media generation; never retry a stale volume. */
static int nc_fat297(unsigned drive){return drive=='C'||(drive>='E'&&drive<='Z');}
static int nc_fs297(unsigned drive,unsigned generation,rede_request54 *r){
    if(drive=='C')return !RedeFsCall(r);
    if(!nc_fat297(drive))return 0;
    unsigned n=nc_len296(r->path);
    if(n>=254||(r->op!=R54_MOUNT&&!generation))return 0;
    do{r->path[n+2]=r->path[n];}while(n--);
    r->path[0]=(char)drive;r->path[1]=':';
    if(r->op!=R54_MOUNT)r->flags|=generation<<REDE69_GENERATION_SHIFT;
    return !RedeFsCall(r);
}
static int nc_mount297(nc_pane296 *p){
    rede_request54 r={.version=REDE54_ABI,.op=R54_MOUNT,.flags=p->drive=='C'?REDE290_MOUNT_REUSE:0};
    if(!nc_fs297(p->drive,0,&r))return 0;
    p->generation=r.flags>>REDE69_GENERATION_SHIFT;p->writable=r.writable;
    return p->drive=='C'||p->generation;
}
static int nc_pack297(char *out,const char *s){
    unsigned n=0,e=0;int ext=0;for(unsigned i=0;i<11;i++)out[i]=' ';out[11]=0;
    while(*s){char c=nc_upper296(*s++);if(c=='.'&&!ext&&n){ext=1;continue;}
        if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;
        if(ext){if(e==3)return 0;out[8+e++]=c;}else{if(n==8)return 0;out[n++]=c;}}
    return n&&(!ext||e);
}
static int nc_req297(const nc_pane296 *p,unsigned op,const char *path,unsigned off,void *buf,unsigned n,rede_request54 *r){
    *r=(rede_request54){.version=REDE54_ABI,.op=op,.offset=off,.length=n,.buffer=(uint32_t)(uintptr_t)buf};
    nc_copy296(r->path,path,256);return nc_fs297(p->drive,p->generation,r);
}
static int nc_readfile297(const nc_pane296 *p,const char *path,unsigned off,void *buf,unsigned n){
    if(nc_fat297(p->drive)){rede_request54 r;return nc_req297(p,R54_READ,path,off,buf,n,&r)&&r.result==n;}
    rede_cd56 r={.version=REDE54_ABI,.op=R56_READ,.offset=off,.length=n,.buffer=(uint32_t)(uintptr_t)buf};
    nc_copy296(r.path,path,256);return !RedeCdRead(&r)&&r.result==n;
}
static int nc_size297(const nc_pane296 *p,const char *path,unsigned size){
    if(nc_fat297(p->drive)){rede_request54 r;return nc_req297(p,R54_OPEN,path,0,0,0,&r)&&r.size==size;}
    rede_cd56 r={.version=REDE54_ABI,.op=R56_STAT};nc_copy296(r.path,path,256);
    return !RedeCdStat(&r)&&!(r.attr&16)&&r.size==size;
}
static int nc_rename297(const nc_pane296 *p,const char *from,const char *to,int dir){
    rede_request54 r;return nc_req297(p,dir?R54_RENAME_DIR130:R54_RENAME117,from,0,(void *)to,nc_len296(to)+1,&r);
}
#include "fat_transfer298.h"
static tm_job298 nc_job298;
static void nc_load296(nc_pane296 *p,unsigned base){
    p->count=p->sel=p->top=p->more=p->error=0;p->base=base;
    if(nc_fat297(p->drive)){
        if((p->drive=='C'||!p->generation)&&!nc_mount297(p)){p->error=1;return;}
        rede_request54 r;
        static rede_dirent54 e[NC_PAGE296];r=(rede_request54){.version=REDE54_ABI,.op=R54_LIST,.offset=base,.length=NC_PAGE296,.buffer=(uint32_t)(uintptr_t)e};
        nc_copy296(r.path,p->path,sizeof r.path);
        if(!nc_fs297(p->drive,p->generation,&r)||r.result>NC_PAGE296){p->error=1;return;}
        p->writable=r.writable;p->count=r.result;p->more=p->count==NC_PAGE296;
        for(unsigned i=0;i<p->count;i++){nc_copy296(p->item[i].name,e[i].name,12);p->item[i].attr=e[i].attr;p->item[i].size=e[i].size;}
    }else{
        rede_cd56 r={.version=REDE54_ABI,.op=R56_NEXT};nc_copy296(r.path,p->path,256);
        unsigned seen=0;
        while(p->count<NC_PAGE296){unsigned before=r.offset;
            if(RedeCdNext(&r)){p->error=1;break;}
            if(!r.result)break;
            if(r.offset==before){p->error=1;break;}
            r.name[255]=0;
            if(nc_eq296(r.name,".")||nc_eq296(r.name,".."))continue;
            if(seen++<base)continue;
            nc_item296 *v=&p->item[p->count++];nc_copy296(v->name,r.name,256);v->attr=r.attr;v->size=r.size;
        }
        p->more=p->count==NC_PAGE296;
    }
}
static void nc_start296(nc_state296 *s,const char *c,const char *d,unsigned drive){
    nc_job298.active=0;s->queue300=s->queue_index300=s->last_job300=0;
    s->viewer=s->offset=s->file_size=s->view_valid=s->operation=0;s->notice[0]=0;s->active=1;s->side=drive=='D';
    s->p[0].drive='C';s->p[1].drive='D';s->p[0].generation=s->p[1].generation=0;nc_copy296(s->p[0].path,c,256);nc_copy296(s->p[1].path,*d?d:"D:/",256);
    nc_load296(&s->p[0],0);nc_load296(&s->p[1],0);
}
static void nc_parent296(nc_pane296 *p){
    unsigned n=nc_len296(p->path);
    if(nc_fat297(p->drive)){if(n)n=n>=12?n-12:0;}
    else{while(n>3&&p->path[n-1]!='/')n--;if(n>3)n--;}
    p->path[n]=0;nc_load296(p,0);
}
static void nc_drive296(nc_pane296 *p,unsigned drive){p->drive=drive;p->generation=p->writable=0;nc_copy296(p->path,nc_fat297(drive)?"":"D:/",256);nc_load296(p,0);}
static void nc_next296(nc_pane296 *p){if(!p->more||p->base>0xffffffffu-NC_PAGE296)return;unsigned old=p->base;nc_load296(p,old+NC_PAGE296);if(!p->count&&!p->error){nc_load296(p,old);p->more=0;p->sel=p->count?p->count-1:0;}}
static void nc_prev296(nc_pane296 *p){if(p->base>=NC_PAGE296){nc_load296(p,p->base-NC_PAGE296);p->sel=p->count?p->count-1:0;}}
static unsigned nc_bytes296(unsigned width){return width>=78?16:width>=46?8:width>=30?4:width>=18?2:1;}
static unsigned nc_viewrows296(unsigned rows){return rows>3?rows-3:1;}
static void nc_action297(nc_state296 *s){
    nc_pane296 *p=&s->p[s->side],*dst=&s->p[s->side^1];
    unsigned op=s->operation;s->operation=0;
    if(p->error||!p->count||p->sel>=p->count)return;
    nc_item296 *v=&p->item[p->sel];char from[256],to[256],leaf[12];
#ifndef NC_ASYNC300
    rede_request54 r;
#endif
    static char rename_to[256];
    int dir=!!(v->attr&16),rc=0;
    if(!nc_join296(p,v->name,from)||v->name[0]=='.'||(v->attr&8))goto finish;
    if(op==4){
        if(nc_fat297(p->drive)&&p->writable&&nc_pack297(leaf,s->rename)&&nc_join296(p,leaf,rename_to)&&!nc_eq296(from,rename_to))
            rc=nc_rename297(p,from,rename_to,dir);
    }else if(op==8){
#ifdef NC_ASYNC300
        unsigned id=tc_submit300(TM300_DELETE,p->drive,p->generation,0,0,from,"",v->size,dir);
        if(id)s->last_job300=id;
        tc_queued300(s->notice,96,id);return;
#else
        if(nc_fat297(p->drive)&&p->writable){if(dir){if(tm_delete_start298(&nc_job298,p,from))return;}else rc=nc_req297(p,R54_DELETE,from,0,0,0,&r);}
#endif
    }else if((op==5||op==6)&&!dst->error){
        if(nc_fat297(p->drive))nc_copy296(leaf,v->name,12);else if(!nc_pack297(leaf,v->name))goto finish;
#ifdef NC_ASYNC300
        if(nc_join296(dst,leaf,to)){
            unsigned id=tc_submit300(op==6?TM300_MOVE:TM300_COPY,p->drive,p->generation,dst->drive,dst->generation,from,to,v->size,dir);
            if(id)s->last_job300=id;
        tc_queued300(s->notice,96,id);return;
        }
#else
        if(nc_join296(dst,leaf,to)&&tm_start298(&nc_job298,p,dst,from,to,v->size,dir,op==6))return;
#endif
    }
finish:
    nc_copy296(s->notice,rc==1?"Operation completed":rc==2?"Copied; source retained (delete failed)":rc==3?"Failed; temporary file retained":"Failed (collision, read-only, directory or I/O error)",96);
    nc_load296(p,0);if(op==5||op==6)nc_load296(dst,0);
}
static inline void nc_tick298(nc_state296 *s){
#ifdef NC_ASYNC300
    if(!s->active||!s->last_job300)return;
    rede_transfer300 w;
    if(!tc_get300(&w,s->last_job300,TM300_QUERY)){s->last_job300=0;return;}
    if(!tc_live300(w.state)){s->last_job300=0;tc_summary300(s->notice,96,&w);nc_load296(&s->p[0],0);nc_load296(&s->p[1],0);}
    return;
#endif
    if(!nc_job298.active)return;
    tm_step298(&nc_job298);
    if(!nc_job298.active){nc_copy296(s->notice,tm_result298(nc_job298.result),96);nc_load296(&s->p[s->side],0);nc_load296(&s->p[s->side^1],0);}
}
static void nc_cancel298(nc_state296 *s){
    tm_cancel298(&nc_job298);
    if(!nc_job298.active){nc_copy296(s->notice,tm_result298(nc_job298.result),96);nc_load296(&s->p[s->side],0);nc_load296(&s->p[s->side^1],0);}
}
static void nc_key296(nc_state296 *s,unsigned scan,unsigned ch,unsigned cols,unsigned rows){
    if(!s->active)return;
#ifdef NC_ASYNC300
    if(!s->viewer&&!s->operation&&scan==0x43){s->queue300^=1;return;}
    if(s->queue300){
        if(ch==27||scan==1){s->queue300=0;return;}
        if(scan==0x48&&s->queue_index300)s->queue_index300--;
        if(scan==0x50&&s->queue_index300+1<TM300_SLOTS)s->queue_index300++;
        if(scan==0x47)s->queue_index300=0;
        if(scan==0x4f)s->queue_index300=TM300_SLOTS-1;
        unsigned cmd=nc_upper296((char)ch)=='P'?TM300_PAUSE:nc_upper296((char)ch)=='R'?TM300_RESUME:nc_upper296((char)ch)=='C'?TM300_CANCEL:0;
        if(cmd){rede_transfer300 w;if(tc_list300(&w,s->queue_index300)&&w.id)(void)tc_get300(&w,w.id,cmd);}
        return;
    }
#endif
    if(nc_job298.active){if(scan==1||ch==27||ch==13)nc_cancel298(s);return;}
    if(s->operation){
        if(scan==1||ch==27){s->operation=0;return;}
        if(ch==13){nc_action297(s);return;}
        if(s->operation==4){unsigned n=nc_len296(s->rename);if(ch==8&&n)s->rename[n-1]=0;else if(ch>=32&&ch<127&&n<12){s->rename[n]=(char)ch;s->rename[n+1]=0;}}
        return;
    }
    s->notice[0]=0;
    if(s->viewer){
        if(scan==0x3d||scan==1||ch==27){s->viewer=0;s->view_valid=0;return;}
        unsigned step=nc_bytes296(cols),page=step*nc_viewrows296(rows),off=s->offset;
        if(scan==0x48||scan==0x49){unsigned n=scan==0x48?step:page;off=off>n?off-n:0;}
        else if(scan==0x50||scan==0x51){unsigned n=scan==0x50?step:page;off=n<=0xffffffffu-off?off+n:0xffffffffu;}
        else if(scan==0x47)off=0;
        else if(scan==0x4f)off=s->file_size>page?s->file_size-page:0;
        if(s->file_size&&off>=s->file_size)off=(s->file_size-1)/step*step;
        s->offset=off;return;
    }
    if(scan==0x44||scan==1||ch==27){s->active=0;s->last_job300=s->queue300=0;return;}
    if(ch==9||scan==0x4b||scan==0x4d){s->side^=1;return;}
    nc_pane296 *p=&s->p[s->side];
    if(nc_upper296((char)ch)>='C'&&nc_upper296((char)ch)<='Z'){nc_drive296(p,nc_upper296((char)ch));return;}
    if(scan==0x3c){nc_load296(p,p->base);return;}
    if(ch==8){nc_parent296(p);return;}
    if(scan==0x48){if(p->sel)p->sel--;else nc_prev296(p);return;}
    if(scan==0x50){if(p->sel+1<p->count)p->sel++;else nc_next296(p);return;}
    if(scan==0x49){nc_prev296(p);return;}if(scan==0x51){nc_next296(p);return;}
    if(scan==0x47){nc_load296(p,0);return;}if(scan==0x4f){p->sel=p->count?p->count-1:0;return;}
    if(!p->count||p->sel>=p->count)return;
    nc_item296 *v=&p->item[p->sel];char full[256];if(!nc_join296(p,v->name,full))return;
    if(ch==13&&(v->attr&16)){
        if(nc_fat297(p->drive)&&v->name[0]=='.'){if(v->name[1]=='.')nc_parent296(p);return;}
        nc_copy296(p->path,full,256);nc_load296(p,0);return;
    }
    if(scan==0x3e||scan==0x3f||scan==0x40||scan==0x42){
        s->operation=scan==0x3e?4:scan==0x3f?5:scan==0x40?6:8;s->rename[0]=0;return;
    }
    if(scan==0x3d&&!(v->attr&16)){
        nc_copy296(s->file,full,256);if(nc_fat297(p->drive))nc_short296(s->label,v->name);else nc_copy296(s->label,v->name,256);
        s->view_drive=p->drive;s->view_generation=p->generation;s->file_size=v->size;s->offset=0;s->viewer=1;s->view_valid=0;
    }
}
static int nc_read296(nc_state296 *s,unsigned n){
    if(s->view_valid&&s->view_at==s->offset&&s->view_n==n)return 1;
    s->view_valid=0;s->view_n=0;
    if(!n){s->view_valid=1;s->view_at=s->offset;return 1;}
    if(nc_fat297(s->view_drive)){
        rede_request54 r={.version=REDE54_ABI,.op=R54_READ,.offset=s->offset,.length=n,.buffer=(uint32_t)(uintptr_t)s->data};nc_copy296(r.path,s->file,256);
        if(!nc_fs297(s->view_drive,s->view_generation,&r)||r.result!=n)return 0;
    }else{
        rede_cd56 r={.version=REDE54_ABI,.op=R56_READ,.offset=s->offset,.length=n,.buffer=(uint32_t)(uintptr_t)s->data};nc_copy296(r.path,s->file,256);
        if(RedeCdRead(&r)||r.result!=n)return 0;
    }
    s->view_at=s->offset;s->view_n=n;s->view_valid=1;return 1;
}
static void nc_text296(nc_put296 put,void *ctx,unsigned x,unsigned y,unsigned w,const char *t,unsigned a){for(unsigned i=0;i<w&&t[i];i++)put(ctx,x+i,y,t[i],a);}
static void nc_hex296(char *p,unsigned v,unsigned n){static const char h[]="0123456789ABCDEF";p[n]=0;while(n){p[--n]=h[v&15];v>>=4;}}
static void nc_path296(nc_pane296 *p,char *out){
    if(p->drive=='D'){nc_copy296(out,p->path,256);return;}
    unsigned n=3;nc_copy296(out,"C:/",256);out[0]=(char)p->drive;
    for(const char *q=p->path;*q;q+=12){char leaf[13];nc_short296(leaf,q);unsigned k=nc_len296(leaf);if(n+k+1>=256)break;nc_copy296(out+n,leaf,256-n);n+=k;if(!q[11])break;out[n++]='/';out[n]=0;}
}
static void nc_draw296(nc_state296 *s,unsigned cols,unsigned rows,nc_put296 put,void *ctx){
    if(!cols||!rows)return;
    for(unsigned y=0;y<rows;y++)for(unsigned x=0;x<cols;x++)put(ctx,x,y,' ',0x1f);
    if(cols<16||rows<4){nc_text296(put,ctx,0,0,cols,"NC32: resize",0x1f);return;}
#ifdef NC_ASYNC300
    if(s->queue300){
        nc_text296(put,ctx,0,0,cols,"Global Transfer Queue | 16 jobs",0x70);
        unsigned visible=rows>4?rows-4:1,top=s->queue_index300>=visible?s->queue_index300-visible+1:0;
        rede_transfer300 w;char status[96];
        for(unsigned i=0;i<visible&&top+i<TM300_SLOTS;i++){
            unsigned index=top+i;if(!tc_list300(&w,index)||!w.id)tc_cp300(status,"-- Empty --",96);else tc_summary300(status,96,&w);
            nc_text296(put,ctx,0,i+1,cols,status,index==s->queue_index300?0x30:0x1f);
        }
        if(rows>=5&&tc_list300(&w,s->queue_index300)&&w.id){
            char detail[256];tc_cp300(detail,w.from,256);for(unsigned i=0;detail[i];i++)if((unsigned char)detail[i]<32)detail[i]=' ';
            nc_text296(put,ctx,0,rows-3,cols,detail,0x1f);
            tc_cp300(detail,"File: ",256);tc_num300(detail,256,w.file_offset);tc_add300(detail,256," / ");tc_num300(detail,256,w.file_size);
            nc_text296(put,ctx,0,rows-2,cols,detail,0x1f);
        }
        nc_text296(put,ctx,0,rows-1,cols,"P Pause R Resume C Cancel F9/Esc Back",0x70);return;
    }
#endif
    if(s->viewer){
        nc_text296(put,ctx,0,0,cols,s->label,0x70);
        unsigned step=nc_bytes296(cols),lines=nc_viewrows296(rows),want=step*lines;
        if(want>NC_VIEW296)want=NC_VIEW296;
        if(s->offset>s->file_size)s->offset=s->file_size;
        if(want>s->file_size-s->offset)want=s->file_size-s->offset;
        if(!nc_read296(s,want))nc_text296(put,ctx,0,1,cols,"Read error",0x1f);
        else for(unsigned i=0;i<want;i+=step){
            char hex[9];nc_hex296(hex,s->offset+i,8);unsigned y=1+i/step;
            nc_text296(put,ctx,0,y,cols,hex,0x1f);
            for(unsigned k=0;k<step&&i+k<want;k++){
                unsigned b=s->data[i+k];nc_hex296(hex,b,2);
                if(10+k*3+1<cols)nc_text296(put,ctx,10+k*3,y,2,hex,0x1f);
                unsigned x=11+step*3+k;if(x<cols)put(ctx,x,y,(char)(b>=32&&b<127?b:'.'),0x1f);
            }
        }
        if(!s->file_size)nc_text296(put,ctx,0,1,cols,"Empty file",0x1f);
        nc_text296(put,ctx,0,rows-1,cols,"F3/Esc Back  PgUp/PgDn  Home/End",0x70);return;
    }
    unsigned left=cols/2,visible=rows-3;
    for(unsigned side=0;side<2;side++){
        nc_pane296 *p=&s->p[side];unsigned x=side?left:0,w=side?cols-left:left;
        char title[256];nc_path296(p,title);
        nc_text296(put,ctx,x+1,0,w-2,title,side==s->side?0x70:0x1f);
        for(unsigned y=1;y<rows-1;y++){put(ctx,x,y,'|',0x1b);put(ctx,x+w-1,y,'|',0x1b);}
        for(unsigned i=1;i+1<w;i++)put(ctx,x+i,1,'-',0x1b);
        if(p->sel<p->top)p->top=p->sel;
        if(p->sel>=p->top+visible)p->top=p->sel-visible+1;
        if(p->error)nc_text296(put,ctx,x+1,2,w-2,"Unavailable",0x1f);
        else if(!p->count)nc_text296(put,ctx,x+1,2,w-2,"Empty",0x1f);
        else for(unsigned j=0;j<visible&&p->top+j<p->count;j++){
            unsigned i=p->top+j,a=side==s->side&&i==p->sel?0x30:0x1f;char label[256];
            if(nc_fat297(p->drive))nc_short296(label,p->item[i].name);else nc_copy296(label,p->item[i].name,256);
            for(unsigned k=1;k+1<w;k++)put(ctx,x+k,2+j,' ',a);
            put(ctx,x+1,2+j,side==s->side&&i==p->sel?'>':' ',a);
            nc_text296(put,ctx,x+2,2+j,w-3,label,a);
            if(p->item[i].attr&16&&w>=20)nc_text296(put,ctx,x+w-6,2+j,5,"<DIR>",a);
        }
    }
    if(nc_job298.active){
        char status[96];tm_status298(&nc_job298,status,sizeof status);
        nc_text296(put,ctx,0,rows-1,cols,status,0x70);
        if(rows>=8&&cols>=30){unsigned w=cols>62?62:cols-2,x=(cols-w)/2,y=rows/2-2;
            for(unsigned k=0;k<5;k++)for(unsigned i=0;i<w;i++)put(ctx,x+i,y+k,' ',0x70);
            nc_text296(put,ctx,x+1,y,w-2,"File Transfer Manager",0x70);
            nc_text296(put,ctx,x+1,y+1,w-2,nc_job298.file_src,0x70);
            nc_text296(put,ctx,x+1,y+2,w-2,status,0x70);
            if(nc_job298.phase==TM298_COPY&&nc_job298.file_active&&nc_job298.size){unsigned unit=nc_job298.size/(w-2)+1,done=nc_job298.offset/unit;for(unsigned i=0;i<w-2;i++)put(ctx,x+1+i,y+3,i<done?'#':'-',0x70);}
            nc_text296(put,ctx,x+w/2-7,y+4,15,"[ Cancel (Esc) ]",0x30);
        }
    }else if(s->operation){
        const char *msg=s->operation==4?"New name: ":s->operation==5?"Copy to other panel? Enter/Esc":s->operation==6?"Move to other panel? Enter/Esc":"Delete selected entry? Enter/Esc";
        nc_text296(put,ctx,0,rows-1,cols,msg,0x70);
        if(s->operation==4&&cols>10)nc_text296(put,ctx,10,rows-1,cols-10,s->rename,0x70);
    }else if(s->notice[0])nc_text296(put,ctx,0,rows-1,cols,s->notice,0x70);
    else nc_text296(put,ctx,0,rows-1,cols,"F3 View F4 Rename F5 Copy F6 Move F8 Del F9 Queue F10 Exit",0x70);
}
#endif
