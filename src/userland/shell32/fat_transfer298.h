#ifndef REDE_FAT_TRANSFER298_H
#define REDE_FAT_TRANSFER298_H
/* Included after the packed FAT/ISO adapter in nc296.h. A job owns only its
 * temporary destination; source removal starts strictly after publication. */
#include "transfer298.h"
#define TM298_DEPTH 24u
#define TM298_RUNNING 0u
#define TM298_OK 1u
#define TM298_RETAINED 2u
#define TM298_FAILED 3u
#define TM298_TEMP 4u
#define TM298_CANCELLED 5u
#define TM298_COPY 1u
#define TM298_CLEANUP 2u
#define TM298_REMOVE 3u
#define TM298_DELETE 4u
typedef struct {
    unsigned offset,sl,dl;
} tm_level298;
typedef struct {
    const nc_pane296 *src,*dst;
    unsigned active,phase,result,move,dir,depth,file_active,size,offset,cancelled;
    tm_progress298 progress;
    char from[256],to[256],temp[256],sp[256],dp[256],file_src[256],file_dst[256];
    tm_level298 levels[TM298_DEPTH];
    unsigned char data[TM298_CHUNK],check[TM298_CHUNK];
} tm_job298;
static unsigned tm_clock298(void){rede_request54 r={.version=REDE54_ABI,.op=R54_CLOCK298};return RedeFsCall(&r)?0:r.result;}
static void tm_time298(tm_job298 *j){unsigned now=tm_clock298();if(now&&j->progress.started)j->progress.seconds=(now+86400u-j->progress.started)%86400u;}
static int tm_join298(char *out,const char *base,const char *leaf){unsigned n=nc_len296(base),m=nc_len296(leaf),sep=n&&base[n-1]!='/';if(n+sep+m>=256)return 0;nc_copy296(out,base,256);if(sep)out[n++]='/';nc_copy296(out+n,leaf,256-n);return 1;}
static int tm_inside298(const char *base,const char *path){while(*base&&nc_upper296(*base)==nc_upper296(*path)){base++;path++;}return !*base&&(!*path||*path=='/');}
static int tm_exists298(const nc_pane296 *p,const char *path){rede_request54 r;return nc_req297(p,R54_OPEN,path,0,0,0,&r)||nc_req297(p,R54_DIR,path,0,0,0,&r);}
static int tm_op298(const nc_pane296 *p,unsigned op,const char *path){rede_request54 r;return nc_req297(p,op,path,0,0,0,&r);}
static void tm_end298(tm_job298 *j,unsigned result){j->active=0;j->result=result;tm_time298(j);}
/* Return 1 entry, 0 end, -1 error. FAT listing omits . / .. and volume IDs. */
static int tm_next298(const nc_pane296 *p,const char *path,unsigned *off,nc_item296 *v){
    if(nc_fat297(p->drive)){
        static rede_dirent54 e;rede_request54 r;
        if(!nc_req297(p,R54_LIST,path,*off,&e,1,&r)||r.result>1)return -1;
        if(!r.result)return 0;
        (*off)++;nc_copy296(v->name,e.name,256);v->attr=e.attr;v->size=e.size;return 1;
    }
    rede_cd56 r={.version=REDE54_ABI,.op=R56_NEXT,.offset=*off};nc_copy296(r.path,path,256);
    for(;;){unsigned old=r.offset;if(RedeCdNext(&r))return -1;if(!r.result)return 0;if(r.offset<=old)return -1;
        *off=r.offset;r.name[255]=0;if(nc_eq296(r.name,".")||nc_eq296(r.name,".."))continue;
        nc_copy296(v->name,r.name,256);v->attr=r.attr;v->size=r.size;return 1;}
}
static int tm_leaf298(const nc_pane296 *p,const char *name,char *leaf){
    if(nc_fat297(p->drive)){if(nc_len296(name)!=11||name[0]=='.')return 0;nc_copy296(leaf,name,12);return 1;}return nc_pack297(leaf,name);
}
static void tm_root298(tm_job298 *j,const char *sp,const char *dp){
    nc_copy296(j->sp,sp,256);nc_copy296(j->dp,dp,256);j->depth=1;
    j->levels[0]=(tm_level298){0,nc_len296(sp),nc_len296(dp)};
}
static int tm_create298(tm_job298 *j,const char *from,const char *to,unsigned size,int made){
    if(!nc_size297(j->src,from,size)||(!made&&!tm_op298(j->dst,R54_CREATE,to)))return 0;
    nc_copy296(j->file_src,from,256);nc_copy296(j->file_dst,to,256);
    j->file_active=1;j->offset=0;j->size=size;return 1;
}
static void tm_fail298(tm_job298 *j,int cancel){
    j->cancelled=cancel;j->file_active=0;
    if(j->phase!=TM298_COPY){tm_end298(j,j->phase==TM298_CLEANUP?TM298_TEMP:j->phase==TM298_REMOVE?TM298_RETAINED:TM298_FAILED);return;}
    if(!j->dir){tm_end298(j,tm_op298(j->dst,R54_DELETE,j->temp)?(cancel?TM298_CANCELLED:TM298_FAILED):TM298_TEMP);return;}
    j->phase=TM298_CLEANUP;tm_root298(j,j->temp,"");
}
static inline int tm_start298(tm_job298 *j,const nc_pane296 *src,const nc_pane296 *dst,const char *from,const char *to,unsigned size,int dir,int move){
    if(j->active||!nc_fat297(dst->drive)||!dst->writable||(move&&(!nc_fat297(src->drive)||!src->writable))||
       (src->drive==dst->drive&&(nc_eq296(from,to)||(dir&&tm_inside298(from,to))))||tm_exists298(dst,to))return 0;
    if(dir){if(nc_fat297(src->drive)){if(!tm_op298(src,R54_DIR,from))return 0;}else{rede_cd56 r={.version=REDE54_ABI,.op=R56_STAT};nc_copy296(r.path,from,256);if(RedeCdStat(&r)||!(r.attr&16))return 0;}}
    else if(!nc_size297(src,from,size))return 0;
    j->src=src;j->dst=dst;j->move=move;j->dir=dir;j->cancelled=j->file_active=0;j->result=0;
    nc_copy296(j->from,from,256);nc_copy296(j->to,to,256);j->progress=(tm_progress298){0,0,0,tm_clock298(),0};
    unsigned start=0;for(unsigned i=0;to[i];i++)if(to[i]=='/')start=i+1;
    if(start+11>=256)return 0;
    unsigned made=0;
    for(unsigned i=0;i<256;i++){
        char leaf[12]="NC000000TMP";static const char hex[]="0123456789ABCDEF";leaf[6]=hex[i>>4];leaf[7]=hex[i&15];
        nc_copy296(j->temp,to,256);nc_copy296(j->temp+start,leaf,256-start);
        if(nc_eq296(j->temp,to)||(src->drive==dst->drive&&nc_eq296(j->temp,from)))continue;
        if(tm_op298(dst,dir?R54_MKDIR:R54_CREATE,j->temp)){made=1;break;}
    }
    if(!made)return 0;
    j->phase=TM298_COPY;j->active=1;tm_root298(j,from,j->temp);
    if(!dir&&!tm_create298(j,from,j->temp,size,1))tm_fail298(j,0);
    return j->active;
}
static inline int tm_delete_start298(tm_job298 *j,const nc_pane296 *p,const char *path){
    if(j->active||!nc_fat297(p->drive)||!p->writable||!*path||!tm_op298(p,R54_DIR,path))return 0;
    j->src=p;j->dst=p;j->phase=TM298_DELETE;j->active=1;j->file_active=0;j->cancelled=0;j->result=0;
    j->progress=(tm_progress298){0,0,0,tm_clock298(),0};tm_root298(j,path,"");return 1;
}
static void tm_publish298(tm_job298 *j){
    if(!nc_rename297(j->dst,j->temp,j->to,j->dir)){tm_fail298(j,0);return;}
    if(!j->move){tm_end298(j,TM298_OK);return;}
    j->phase=TM298_REMOVE;tm_root298(j,j->from,j->to);
    if(!j->dir){nc_copy296(j->file_src,j->from,256);nc_copy296(j->file_dst,j->to,256);j->offset=0;j->file_active=1;}
}
typedef struct{const nc_pane296 *p;const char *path;} tm_file298;
static int tm_read298(void *c,unsigned at,void *b,unsigned n){tm_file298 *f=c;return nc_readfile297(f->p,f->path,at,b,n);}
static int tm_write298(void *c,unsigned at,const void *b,unsigned n){tm_file298 *f=c;rede_request54 r;return nc_req297(f->p,R54_EXTEND,f->path,at,(void *)b,n,&r)&&r.result==n;}
static void tm_step298(tm_job298 *j){
    if(!j->active)return;
    tm_time298(j);
    if(j->phase==TM298_REMOVE&&j->file_active){
        /* Source may have changed since copy. Do not delete unmatched data. */
        unsigned n=j->size-j->offset;if(n>TM298_CHUNK)n=TM298_CHUNK;
        if(!nc_size297(j->src,j->file_src,j->size)||!nc_size297(j->dst,j->file_dst,j->size)||
           (n&&(!nc_readfile297(j->src,j->file_src,j->offset,j->data,n)||!nc_readfile297(j->dst,j->file_dst,j->offset,j->check,n)))){tm_fail298(j,0);return;}
        for(unsigned i=0;i<n;i++)if(j->data[i]!=j->check[i]){tm_fail298(j,0);return;}
        j->offset+=n;
        if(j->offset==j->size){
            if(!tm_op298(j->src,R54_DELETE,j->file_src)){tm_fail298(j,0);return;}
            j->file_active=0;if(!j->dir)tm_end298(j,TM298_OK);
        }
        return;
    }
    if(j->phase!=TM298_COPY){
        const nc_pane296 *p=j->phase==TM298_CLEANUP?j->dst:j->src;
        unsigned off=0;nc_item296 item;int rc=tm_next298(p,j->sp,&off,&item);
        if(rc<0){tm_fail298(j,0);return;}
        if(!rc){
            if(!tm_op298(p,R54_RMDIR,j->sp)){tm_fail298(j,0);return;}
            if(j->phase==TM298_DELETE)j->progress.dirs++;
            if(!--j->depth){tm_end298(j,j->phase==TM298_CLEANUP?(j->cancelled?TM298_CANCELLED:TM298_FAILED):TM298_OK);return;}
            j->sp[j->levels[j->depth-1].sl]=0;j->dp[j->levels[j->depth-1].dl]=0;return;
        }
        char path[256];if(!tm_join298(path,j->sp,item.name)){tm_fail298(j,0);return;}
        char dest[256];
        if(j->phase==TM298_REMOVE&&!tm_join298(dest,j->dp,item.name)){tm_fail298(j,0);return;}
        if(item.attr&16){
            if(j->depth>=TM298_DEPTH||(j->phase==TM298_REMOVE&&!tm_op298(j->dst,R54_DIR,dest))){tm_fail298(j,0);return;}
            nc_copy296(j->sp,path,256);if(j->phase==TM298_REMOVE)nc_copy296(j->dp,dest,256);
            j->levels[j->depth++]=(tm_level298){0,nc_len296(path),nc_len296(j->dp)};
        }else if(j->phase==TM298_REMOVE){
            nc_copy296(j->file_src,path,256);nc_copy296(j->file_dst,dest,256);j->size=item.size;j->offset=0;j->file_active=1;
        }else if(!tm_op298(p,R54_DELETE,path))tm_fail298(j,0);
        else if(j->phase==TM298_DELETE)j->progress.files++;
        return;
    }
    if(j->file_active){
        unsigned n=j->size-j->offset;if(n>TM298_CHUNK)n=TM298_CHUNK;
        tm_file298 a={j->src,j->file_src},b={j->dst,j->file_dst};
        if(n&&!tm_pump298(&a,&b,tm_read298,tm_write298,tm_read298,j->offset,n,j->data,j->check,&j->progress)){tm_fail298(j,0);return;}
        j->offset+=n;
        if(j->offset==j->size){
            if(!nc_size297(j->src,j->file_src,j->size)||!nc_size297(j->dst,j->file_dst,j->size)){tm_fail298(j,0);return;}
            j->progress.files++;j->file_active=0;
            if(!j->dir)tm_publish298(j);
        }
        return;
    }
    tm_level298 *l=&j->levels[j->depth-1];nc_item296 item;int rc=tm_next298(j->src,j->sp,&l->offset,&item);
    if(rc<0){tm_fail298(j,0);return;}
    if(!rc){j->progress.dirs++;if(!--j->depth){tm_publish298(j);return;}l=&j->levels[j->depth-1];j->sp[l->sl]=j->dp[l->dl]=0;return;}
    char sp[256],dp[256],leaf[12];
    if(!tm_leaf298(j->src,item.name,leaf)||!tm_join298(sp,j->sp,item.name)||!tm_join298(dp,j->dp,leaf)){tm_fail298(j,0);return;}
    if(item.attr&16){
        if(j->depth>=TM298_DEPTH||!tm_op298(j->dst,R54_MKDIR,dp)){tm_fail298(j,0);return;}
        nc_copy296(j->sp,sp,256);nc_copy296(j->dp,dp,256);j->levels[j->depth++]=(tm_level298){0,nc_len296(sp),nc_len296(dp)};
    }else if(!tm_create298(j,sp,dp,item.size,0))tm_fail298(j,0);
}
static void tm_cancel298(tm_job298 *j){if(!j->active||j->phase==TM298_CLEANUP)return;if(j->phase==TM298_COPY)tm_fail298(j,1);else tm_end298(j,j->phase==TM298_REMOVE?TM298_RETAINED:TM298_CANCELLED);}
static inline const char *tm_result298(unsigned n){return n==TM298_OK?"Operation completed":n==TM298_RETAINED?"Copied; source partly or fully retained":n==TM298_TEMP?"Failed; temporary file retained":n==TM298_CANCELLED?"Cancelled (deletion may be partial)":"Failed (collision, read-only or I/O error)";}
static void tm_num298(char *s,unsigned n){char b[11];unsigned k=0;do{b[k++]=(char)('0'+n%10);n/=10;}while(n);while(k)*s++=b[--k];*s=0;}
static void tm_append298(char *s,const char *v,unsigned cap){unsigned n=nc_len296(s);if(n<cap)nc_copy296(s+n,v,cap-n);}
static inline void tm_status298(const tm_job298 *j,char *s,unsigned cap){char b[12];nc_copy296(s,j->phase==TM298_CLEANUP?"Cleaning: ":j->phase==TM298_REMOVE?"Removing source: ":j->phase==TM298_DELETE?"Deleting: ":"Transfer: ",cap);tm_num298(b,tm_kib298(&j->progress));tm_append298(s,b,cap);tm_append298(s," KiB | ",cap);tm_num298(b,j->progress.files);tm_append298(s,b,cap);tm_append298(s," files | ",cap);tm_num298(b,tm_rate298(&j->progress));tm_append298(s,b,cap);tm_append298(s," KiB/s | Esc Cancel",cap);}
#endif
