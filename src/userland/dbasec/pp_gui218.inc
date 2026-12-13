/* The preprocessor lives in the interpreter process, not in the kernel. */
#include "preproc218.h"
#include "../../common/clock152.h"
static pp218 preprocessor218;
static int pp_state218, pp_debug_button218=-1, pp_help218;
static unsigned pp_media218, pp_drive218, pp_clock218;
static char pp_root218[256];
static unsigned pp_len218(const char *s){unsigned n=0;while(s[n])n++;return n;}
static char pp_upper218(char c){return c>='a'&&c<='z'?(char)(c-32):c;}
static int pp_sep218(char c){return c=='/'||c=='\\';}
static int pp_cat218(char *s,unsigned *n,const char *t,unsigned k){if(k>=256-*n)return 0;for(unsigned i=0;i<k;i++)s[(*n)++]=t[i];s[*n]=0;return 1;}
static int pp_fat_display218(char *out,unsigned *n,const char *s){
    while(*s){unsigned base=8,ext=3;if(pp_len218(s)<11)return 0;while(base&&s[base-1]==' ')base--;while(ext&&s[8+ext-1]==' ')ext--;
        if(!pp_cat218(out,n,s,base)||(ext&&(!pp_cat218(out,n,".",1)||!pp_cat218(out,n,s+8,ext))))return 0;
        s+=11;if(*s){if(*s++!='/')return 0;if(!pp_cat218(out,n,"/",1))return 0;}}
    return 1;
}
static void pp_source218(const rede_gui *r){
    unsigned n=0;pp_root218[0]=0;pp_drive218=r->cwd_drive?r->cwd_drive:'C';pp_media218=r->cwd_media;pp_clock218=r->scan;
    if(pp_drive218=='D'&&r->cwd_c[0]){pp_cat218(pp_root218,&n,r->cwd_c,pp_len218(r->cwd_c));return;}
    char drive[4]={(char)pp_drive218,':','/',0};pp_cat218(pp_root218,&n,drive,3);
    if(r->cwd_c[0]&&pp_drive218!='D'&&pp_fat_display218(pp_root218,&n,r->cwd_c))return;
    n=3;pp_root218[n]=0;
    if(pp_drive218=='D'&&r->cwd_d[0]){n=0;pp_cat218(pp_root218,&n,r->cwd_d,pp_len218(r->cwd_d));}
    else if(r->cwd_d[0])pp_fat_display218(pp_root218,&n,r->cwd_d);
    if(n&&pp_root218[n-1]!='/')pp_cat218(pp_root218,&n,"/",1);
    if(!pp_cat218(pp_root218,&n,"<editor>",8)){pp_root218[3]=0;n=3;pp_cat218(pp_root218,&n,"<editor>",8);}
}
static int pp_resolve218(const char *parent,const char *name,char out[256]){
    unsigned n=0;char drive=pp_upper218(parent[0]);out[0]=0;
    if(name[0]&&name[1]==':'){drive=pp_upper218(name[0]);name+=2;if(!pp_sep218(*name))return 0;}
    char prefix[4]={drive,':','/',0};if(drive<'C'||drive>'Z'||!pp_cat218(out,&n,prefix,3))return 0;
    if(pp_sep218(*name)){while(pp_sep218(*name))name++;}
    else {unsigned k=pp_len218(parent);while(k>3&&!pp_sep218(parent[k-1]))k--;if(k>3&&!pp_cat218(out,&n,parent+3,k-3))return 0;}
    while(*name){const char *a=name;while(*name&&!pp_sep218(*name)){if(*name==':'||*name=='*'||*name=='?')return 0;name++;}unsigned k=(unsigned)(name-a);
        if(k==1&&a[0]=='.'){}else if(k==2&&a[0]=='.'&&a[1]=='.'){if(n<=3)return 0;if(out[n-1]=='/')n--;while(n>3&&out[n-1]!='/')n--;out[n]=0;}
        else if(k){if(n>3&&out[n-1]!='/'&&!pp_cat218(out,&n,"/",1))return 0;if(!pp_cat218(out,&n,a,k))return 0;}
        while(pp_sep218(*name))name++;
    }return n>3&&out[n-1]!='/';
}
static int pp_pack218(const char *s,char out[256],int usb){unsigned n=0;out[0]=0;if(usb){if(!pp_cat218(out,&n,s,2))return 0;}s+=3;
    while(*s){char f[12];for(unsigned j=0;j<11;j++)f[j]=' ';f[11]=0;unsigned k=0,ext=0,base=0;
        while(*s&&*s!='/'){char c=pp_upper218(*s++);if(c=='.'&&!ext&&k){base=k;ext=1;k=0;continue;}if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')||k>=(ext?3u:8u))return 0;f[(ext?8:0)+k++]=c;}
        if(!k||(ext&&!base)||!pp_cat218(out,&n,f,11))return 0;
        if(*s){s++;if(!pp_cat218(out,&n,"/",1))return 0;}}
    return n!=0;
}
static void pp_release218(void *ctx,unsigned char *p){(void)ctx;HeapFree(GetProcessHeap(),0,p);}
static int pp_read218(void *ctx,const char *parent,const char *name,char resolved[256],unsigned char **data,unsigned *bytes){
    (void)ctx;if(!pp_resolve218(parent,name,resolved))return 0;
    unsigned char *p=0;unsigned size=0;unsigned drive=(unsigned char)resolved[0];
    if(drive=='D'){
        rede_cd56 r={0};for(unsigned i=0;i<=pp_len218(resolved);i++)r.path[i]=resolved[i];
        if(RedeCdStat(&r)||(r.attr&16)||r.size>PP218_CAP)return 0;size=r.size;
        p=HeapAlloc(GetProcessHeap(),0,size?size:1);if(!p)return 0;
        for(unsigned off=0;off<size;){unsigned chunk=size-off>REDE54_IO?REDE54_IO:size-off;r.offset=off;r.length=chunk;r.buffer=(uint32_t)(uintptr_t)(p+off);if(RedeCdRead(&r)||r.result!=chunk)goto bad;off+=chunk;}
    }else{
        rede_request54 r={0},m={0};r.version=m.version=REDE54_ABI;m.op=R54_MOUNT;
        if(drive!='C'){m.path[0]=(char)drive;m.path[1]=':';}
        if(RedeFsCall(&m))return 0;
        if(drive!='C'){r.flags=m.flags&REDE69_GENERATION_MASK;if(!r.flags||(drive==pp_drive218&&pp_media218&&r.flags>>16!=pp_media218))return 0;}
        if(!pp_pack218(resolved,r.path,drive!='C'))return 0;r.op=R54_OPEN;
        if(RedeFsCall(&r)||r.size>PP218_CAP)return 0;size=r.size;
        p=HeapAlloc(GetProcessHeap(),0,size?size:1);if(!p)return 0;
        for(unsigned off=0;off<size;){unsigned chunk=size-off>REDE54_IO?REDE54_IO:size-off;r.op=R54_READ;r.offset=off;r.length=chunk;r.buffer=(uint32_t)(uintptr_t)(p+off);if(RedeFsCall(&r)||r.result!=chunk)goto bad;off+=chunk;}
    }
    *data=p;*bytes=size;return 1;
bad:HeapFree(GetProcessHeap(),0,p);return 0;
}
static void pp_digits218(char *s,unsigned v,unsigned n){while(n){s[--n]=(char)('0'+v%10);v/=10;}}
static void pp_date218(void){unsigned date=RedeGetDate();char *s=preprocessor218.date;
    if(!date){append(s,"0000-00-00");}else{pp_digits218(s,1980+(date>>9),4);s[4]='-';pp_digits218(s+5,(date>>5)&15,2);s[7]='-';pp_digits218(s+8,date&31,2);s[10]=0;}
    clock_format152(pp_clock218,preprocessor218.time);
}
/* A synchronous script call has a separate interpreter and macro namespace.
 * It returns the child's code, not a Win32 thread error. Forms/debug pauses
 * are not supported by this synchronous helper. */
#define PP218_SCRIPT_DEPTH 4u
typedef struct {pp218 *pp; unsigned depth;} pp218_script_context;
static pp218_script_context pp_root_context218;
static void pp_log_child218(db_program *parent,const char *prefix,const char *file,unsigned line,const char *message){
    if(parent->output_count>=DB_LOG_LIMIT)return;
    char *b=parent->output[parent->output_count++];char *q=append(b,prefix);unsigned n=(unsigned)(q-b);
    while(*file&&n<110){*q++=*file++;n++;}*q=0;
    q=decimal(append(q,":"),line);q=append(q,": ");n=(unsigned)(q-b);
    while(*message&&n+1<DB_TEXT_CAP){*q++=*message++;n++;}*q=0;
}
static int pp_child218(db_program *parent,void *opaque,const char *name,unsigned line,unsigned *code,unsigned *error){
    pp218_script_context *ctx=opaque;if(!ctx||ctx->depth>=PP218_SCRIPT_DEPTH){*error=1001;return 0;}
    pp218_pos at=pp218_location(ctx->pp,line);char path[256];unsigned char *src=0;unsigned size=0;
    const char *from=ctx->pp->names[at.file];
    if(!pp_read218(0,from,name,path,&src,&size)){*error=2;return 0;}
    pp218 *pp=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *pp);
    db_program *child=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *child);
    int ok=0;
    if(!pp||!child){*error=8;goto done;}
    pp->read=pp_read218;pp->release=pp_release218;append(pp->date,ctx->pp->date);append(pp->time,ctx->pp->time);
    int state=pp218_run(pp,path,src,size,0);
    if(state!=PP218_OK){*error=state==PP218_PAUSED?1223:13;pp_log_child218(parent,"RunScript: ",pp->names[pp->where.file],pp->where.line,state==PP218_PAUSED?"#break requires an interactive F2 session":pp->error);goto done;}
    if(!db_parse(child,(const unsigned char*)pp->out,pp->used)){pp218_pos loc=pp218_location(pp,child->error_line);pp_log_child218(parent,"RunScript: ",pp->names[loc.file],loc.line,child->error);*error=13;goto done;}
    pp218_script_context child_ctx={pp,ctx->depth+1};child->script_context=&child_ctx;child->script_runner=pp_child218;
    int result=db_execute(child);
    for(unsigned i=0;i<child->output_count&&parent->output_count<DB_LOG_LIMIT;i++)append(parent->output[parent->output_count++],child->output[i]);
    if(result==DB_WAIT_MODAL){*error=50;goto done;}
    for(unsigned i=0;i<child->object_count;i++)if(child->objects[i].open){*error=50;goto done;}
    if(result!=DB_DONE){pp218_pos loc=pp218_location(pp,child->runtime_line);pp_log_child218(parent,"RunScript: ",pp->names[loc.file],loc.line,child->runtime_message);*error=1;goto done;}
    *code=child->exited?child->exit_code:0;*error=0;ok=1;
done:
    if(pp){pp218_abort(pp);HeapFree(GetProcessHeap(),0,pp);}
    if(child){db_cancel(child);HeapFree(GetProcessHeap(),0,child);}
    pp_release218(0,src);return ok;
}
static void pp_run218(void){
    if(pp_state218==PP218_PAUSED)pp_state218=pp218_resume(&preprocessor218);
    else{pp_date218();preprocessor218.read=pp_read218;preprocessor218.release=pp_release218;
        pp_state218=pp218_run(&preprocessor218,pp_root218[0]?pp_root218:"C:/<editor>",source,used,0);}
    if(pp_state218==PP218_PAUSED){pp_debug_button218=-1;return;}
    if(pp_state218==PP218_OK&&db_parse(&program,(const unsigned char *)preprocessor218.out,preprocessor218.used)){
        pp_root_context218=(pp218_script_context){&preprocessor218,0};program.script_context=&pp_root_context218;program.script_runner=pp_child218;
        db_execute(&program);sync_forms();}
    free_source();
}
static void pp_next218(int action){
    if(action==0){pp_run218();}
    else if(action==1){pp218_abort(&preprocessor218);pp_state218=PP218_ERROR;append(preprocessor218.error,"Preprocessing cancelled by user.");free_source();}
    else if(action==2)pp_help218=1;
}
static tv_rect pp_rect218(void){return (tv_rect){(screen_cols-52)/2,(screen_rows-9)/2,52,9};}
static int pp_hit218(int x,int y){tv_rect b=pp_rect218();if(y!=b.y+6)return -1;for(int i=0;i<3;i++){int left=b.x+5+i*15;if(x>=left&&x<left+11)return i;}return -1;}
static void pp_mouse218(const rede_gui *r){
    if(r->pressed)pp_debug_button218=pp_hit218(r->x,r->y);
    if(!r->held&&pp_debug_button218>=0){int i=pp_debug_button218;pp_debug_button218=-1;if(i==pp_hit218(r->x,r->y))pp_next218(i);}
}
static void pp_draw218(tv_surface *f){
    tv_rect b=pp_rect218();TWindow w={.bounds=b,.attr=0x70};TWindowDrawEx(f,&w,"Preprocessor break");
    TTextSurface(f,b.x+2,b.y+2,"Paused at #break. Continue preprocessing?",0x70,b.x+b.w-1);
    char line[32];append(decimal(append(line,"Line "),preprocessor218.where.line),":");TTextSurface(f,b.x+2,b.y+3,line,0x70,b.x+b.w-1);
    TTextSurface(f,b.x+2,b.y+4,preprocessor218.names[preprocessor218.where.file],0x70,b.x+b.w-1);
    static const char *names[]={"Next","Cancel","Help"};for(int i=0;i<3;i++)TButtonSurface(f,b.x+5+i*15,b.y+6,10,names[i],pp_debug_button218==i,0x2f,0x70);
}
static void pp_pos218(char *b,const char *prefix,pp218_pos loc){
    char *p=append(b,prefix);p=decimal(p,loc.line);p=append(p,": ");
    const char *name=loc.file<preprocessor218.files?preprocessor218.names[loc.file]:"<editor>";
    unsigned n=(unsigned)(p-b);while(*name&&n+1<DB_TEXT_CAP){*p++=*name++;n++;}*p=0;
}
