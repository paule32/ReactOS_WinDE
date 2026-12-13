#include "preproc218.h"
#include <stdint.h>
static unsigned len(const char *s){unsigned n=0;while(s[n])n++;return n;}
static int sp(char c){return c==' '||c=='\t';}
static int alpha(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int digit(char c){return c>='0'&&c<='9';}
static int ident(char c){return alpha(c)||digit(c);}
static char upper(char c){return c>='a'&&c<='z'?(char)(c-32):c;}
static int eq(const char *a,const char *b){while(*a&&upper(*a)==upper(*b)){a++;b++;}return !*a&&!*b;}
static void cp(char *d,const char *s,unsigned cap){unsigned i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static char *trim(char *s){while(sp(*s))s++;unsigned n=len(s);while(n&&sp(s[n-1]))s[--n]=0;return s;}
static int fail(pp218 *p,const char *s){cp(p->error,s,sizeof p->error);return 0;}
static int push(char *out,unsigned *n,unsigned cap,const char *s,unsigned k){if(k>=cap-*n)return 0;for(unsigned i=0;i<k;i++)out[(*n)++]=s[i];out[*n]=0;return 1;}
static unsigned numstr(char *s,unsigned v){char tmp[12];unsigned n=0,k=0;do{tmp[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)s[k++]=tmp[--n];s[k]=0;return k;}
static int lookup(pp218 *p,const char *s){for(unsigned i=0;i<p->macros;i++)if(eq(s,p->macro[i].name))return (int)i;return -1;}
static int builtin(const char *s){return eq(s,"__LINE__")||eq(s,"__DATE__")||eq(s,"__TIME__");}
static unsigned word(const char *s,char *name,unsigned cap){unsigned n=0;while(ident(s[n]))n++;if(n>=cap)return 0;for(unsigned i=0;i<n;i++)name[i]=s[i];name[n]=0;return n;}
/* Object-like macros; protect strings and comments; bounded recursion. */
static int expand(pp218 *p,const char *s,char *out,unsigned *n,unsigned depth,int condition,int *block)
{
    if(depth>PP218_DEPTH)return fail(p,"Recursive macro expansion or depth limit");
    while(*s){
        if(*block){const char *a=s;while(*s&&!(s[0]=='*'&&s[1]=='/'))s++;if(*s){s+=2;*block=0;}if(!push(out,n,PP218_LINE,a,(unsigned)(s-a)))goto large;continue;}
        if(s[0]=='/'&&s[1]=='*'){*block=1;if(!push(out,n,PP218_LINE,s,2))goto large;s+=2;continue;}
        if((s[0]=='/'&&s[1]=='/')||(!condition&&((s[0]=='&'&&s[1]=='&')||(s[0]=='*'&&s[1]=='*')))){
            if(!condition&&!push(out,n,PP218_LINE,s,len(s)))goto large;
            break;
        }
        if(*s=='\''||*s=='"'){const char *a=s;char quote=*s++;while(*s){if(*s++==quote){if(*s==quote){s++;continue;}break;}}if(!push(out,n,PP218_LINE,a,(unsigned)(s-a)))goto large;continue;}
        if(alpha(*s)){
            char name[64];unsigned k=word(s,name,sizeof name);if(!k){while(ident(*s)){if(!push(out,n,PP218_LINE,s++,1))goto large;}continue;}
            /* defined(NAME) in #if must examine the name before expansion. */
            if(condition&&eq(name,"defined")){
                s+=k;while(sp(*s))s++;int par=*s=='(';if(par){s++;while(sp(*s))s++;}
                k=word(s,name,sizeof name);if(!k||!alpha(*s))return fail(p,"Expected identifier after defined");s+=k;while(sp(*s))s++;
                if(par&&*s++!=')')return fail(p,"Expected ) after defined");
                if(!push(out,n,PP218_LINE,(lookup(p,name)>=0||builtin(name))?"1":"0",1))goto large;
                continue;
            }
            int m=lookup(p,name);char buf[32];const char *rep=0;
            if(eq(name,"__LINE__")){numstr(buf,p->where.line);rep=buf;}
            else if(eq(name,"__DATE__")||eq(name,"__TIME__")){unsigned j=0;buf[j++]='"';const char *v=eq(name,"__DATE__")?p->date:p->time;while(*v&&j<sizeof buf-2)buf[j++]=*v++;buf[j++]='"';buf[j]=0;rep=buf;}
            else if(m>=0)rep=p->macro[m].value;
            if(rep){int b=0;if(!expand(p,rep,out,n,depth+1,condition,&b))return 0;}
            else if(!push(out,n,PP218_LINE,s,k))goto large;
            s+=k;continue;
        }
        if(!push(out,n,PP218_LINE,s++,1))goto large;
    }
    return 1;
large:return fail(p,"Expanded line exceeds 32767 bytes");
}
/* ## concatenates simple identifier/number tokens or two quoted strings.
 * Do not interpret ## inside strings or comments. */
static int paste(pp218 *p,char *s,int condition,int began)
{
    unsigned joins=0;
    for(unsigned i=0,block=(unsigned)began;s[i];){
        if(block){if(s[i]=='*'&&s[i+1]=='/'){block=0;i+=2;}else i++;continue;}
        if(s[i]=='/'&&s[i+1]=='*'){block=1;i+=2;continue;}
        if(s[i]=='\''||s[i]=='"'){char q=s[i++];while(s[i]){if(s[i++]==q){if(s[i]==q){i++;continue;}break;}}continue;}
        if((s[i]=='/'&&s[i+1]=='/')||(!condition&&((s[i]=='&'&&s[i+1]=='&')||(s[i]=='*'&&s[i+1]=='*'))))break;
        if(s[i]!='#'){i++;continue;}
        if(s[i+1]!='#')return fail(p,"Single # is not token concatenation; use ##");
        unsigned l=i,r=i+2;while(l&&sp(s[l-1]))l--;while(sp(s[r]))r++;
        if(!l||!s[r])return fail(p,"Missing ## operand");
        if((s[l-1]=='"'||s[l-1]=='\'')&&s[r]==s[l-1]){l--;r++;}
        else if(!ident(s[l-1])||!ident(s[r]))return fail(p,"Incompatible ## operands");
        if(++joins>1024)return fail(p,"Token concatenation limit");
        unsigned k=l;while((s[k++]=s[r++])){} i=0;block=(unsigned)began;
    }return 1;
}
typedef struct {const char *s;int bad;unsigned depth;} expr;
typedef struct {int32_t n;int string;char text[256];} value;
static void ws(expr *e){while(sp(*e->s))e->s++;}
static int eat(expr *e,const char *op){ws(e);unsigned i=0;while(op[i]&&e->s[i]==op[i])i++;if(op[i])return 0;e->s+=i;return 1;}
static value expression(expr *,int,int);
static value atom(expr *e,int eval){value v={0};ws(e);if(eat(e,"(")){if(++e->depth>64){e->bad=1;return v;}v=expression(e,1,eval);e->depth--;if(!eat(e,")"))e->bad=1;return v;}
    if(eat(e,"!")||eat(e,"-")){char op=e->s[-1];if(++e->depth>64){e->bad=1;return v;}v=atom(e,eval);e->depth--;if(eval&&(v.string||(op=='-'&&v.n==INT32_MIN)))e->bad=1;else if(eval)v.n=op=='!'?!v.n:-v.n;return v;}
    if(eat(e,"+")){if(++e->depth>64){e->bad=1;return v;}v=atom(e,eval);e->depth--;return v;}
    if(*e->s=='"'||*e->s=='\''){char q=*e->s++;unsigned n=0;v.string=1;while(*e->s&&*e->s!=q){if(n==255){e->bad=1;return v;}v.text[n++]=*e->s++;}if(*e->s!=q)e->bad=1;else e->s++;return v;}
    if(digit(*e->s)){uint32_t n=0;while(digit(*e->s)){unsigned d=(unsigned)(*e->s++-'0');if(n>(2147483647u-d)/10){e->bad=1;return v;}n=n*10+d;}v.n=(int32_t)n;return v;}
    if(alpha(*e->s)){while(ident(*e->s))e->s++;return v;}e->bad=1;return v;
}
static int cmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
static value expression(expr *e,int min,int eval)
{
    static const char *ops[]={"||","&&","==","!=","<>","<=",">=","<",">","+","-","*","/","%","="};
    static const unsigned prec[]={1,2,3,3,3,4,4,4,4,5,5,6,6,6,3};
    value a=atom(e,eval);
    while(!e->bad){ws(e);int op=-1;for(unsigned k=0;k<sizeof prec/sizeof prec[0];k++){const char *s=e->s; if(eat(e,ops[k])){e->s=s;op=(int)k;break;}}
        if(op<0||(int)prec[op]<min)break;
        e->s+=len(ops[op]);int rhs=eval&&!(op==0&&a.n)&&!(op==1&&!a.n);value b=expression(e,(int)prec[op]+1,rhs);
        if(!eval)continue;
        if(op<=1){if(a.string||(rhs&&b.string))e->bad=1;a.n=op==0?(a.n||b.n):(a.n&&b.n);a.string=0;continue;}
        if(op<=8||op==14){if(a.string!=b.string){e->bad=1;continue;}int c=a.string?cmp(a.text,b.text):a.n>b.n?1:a.n<b.n?-1:0;a.n=op==2||op==14?c==0:op==3||op==4?c!=0:op==5?c<=0:op==6?c>=0:op==7?c<0:c>0;a.string=0;continue;}
        if(a.string||b.string){e->bad=1;continue;}
        int64_t n=0;if(op==9)n=(int64_t)a.n+b.n;else if(op==10)n=(int64_t)a.n-b.n;else if(op==11)n=(int64_t)a.n*b.n;else if(!b.n||(a.n==INT32_MIN&&b.n==-1)){e->bad=1;continue;}else n=op==12?a.n/b.n:a.n%b.n;
        if(n<INT32_MIN||n>INT32_MAX)e->bad=1;else a.n=(int32_t)n;
    }return a;
}
static int condition(pp218 *p,const char *s,int *result){char out[PP218_LINE]={0};unsigned n=0;int b=0;if(!expand(p,s,out,&n,0,1,&b)||!paste(p,out,1,0))return 0;expr e={out,0,0};value v=expression(&e,1,1);ws(&e);if(e.bad||*e.s||v.string)return fail(p,"Invalid #if expression");*result=v.n!=0;return 1;}
static unsigned file_id(pp218 *p,const char *s){for(unsigned i=0;i<p->files;i++)if(eq(p->names[i],s))return i;if(p->files==PP218_FILES)return PP218_FILES;unsigned i=p->files++;cp(p->names[i],s,256);return i;}
static void comment_tail(char *s){for(unsigned i=0;s[i];i++){if(s[i]=='\''||s[i]=='"'){char q=s[i++];while(s[i]&&s[i]!=q)i++;if(!s[i])break;}else if(s[i]=='/'&&s[i+1]=='/'){s[i]=0;break;}}}
static int push_file(pp218 *p,const char *path,const unsigned char *src,unsigned size,int owned)
{
    if(p->depth==PP218_DEPTH)return fail(p,"Include depth exceeded (missing include guard?)");
    unsigned f=file_id(p,path);if(f==PP218_FILES)return fail(p,"Too many source files");
    pp218_frame *v=&p->frame[p->depth++];*v=(pp218_frame){.src=src,.file=f,.size=size,.physical=1,.active=1,.owned=owned};
    if(size>=3&&src[0]==0xef&&src[1]==0xbb&&src[2]==0xbf)v->at=3;
    return 1;
}
static void pop_file(pp218 *p){pp218_frame *v=&p->frame[--p->depth];if(v->owned&&p->release)p->release(p->ctx,(unsigned char*)v->src);}
void pp218_abort(pp218 *p){while(p->depth)pop_file(p);}
static void skipped_comment(const char *s,int *block){while(*s){if(*block){if(s[0]=='*'&&s[1]=='/'){*block=0;s+=2;}else s++;continue;}
    if(s[0]=='/'&&s[1]=='*'){*block=1;s+=2;continue;}
    if((s[0]=='/'&&s[1]=='/')||(s[0]=='&'&&s[1]=='&')||(s[0]=='*'&&s[1]=='*'))break;
    if(*s=='\''||*s=='"'){char q=*s++;while(*s){if(*s++==q){if(*s==q){s++;continue;}break;}}}else s++;}}
static int process(pp218 *p)
{
    char line[PP218_LINE],expanded[PP218_LINE];
    while(p->depth){
        pp218_frame *v=&p->frame[p->depth-1];const unsigned char *src=v->src;unsigned size=v->size;
        if(v->at>=size){p->where=(pp218_pos){v->file,v->physical};if(v->level)return fail(p,"Missing #endif");if(v->block)return fail(p,"Unterminated block comment");pop_file(p);continue;}
        if(++p->steps>500000u)return fail(p,"Preprocessor step limit exceeded");
        unsigned n=0,start=v->physical;p->where=(pp218_pos){v->file,start};expanded[0]=0;
        for(;;){while(v->at<size&&src[v->at]!='\r'&&src[v->at]!='\n'){if(!src[v->at])return fail(p,"NUL in source");if(n+1>=sizeof line)return fail(p,"Source line too long");line[n++]=(char)src[v->at++];}
            if(v->at<size){unsigned c=src[v->at++];if(c=='\r'&&v->at<size&&src[v->at]=='\n')v->at++;v->physical++;}
            unsigned end=n;while(end&&sp(line[end-1]))end--;if(end&&line[end-1]=='\\'&&v->at<size){n=end-1;continue;}break;}
        line[n]=0;char *s=line;while(sp(*s))s++;
        if(*s=='#'&&!v->block){s++;while(sp(*s))s++;char cmd[64];unsigned k=word(s,cmd,sizeof cmd);if(!k)return fail(p,"Invalid directive");s=trim(s+k);comment_tail(s);s=trim(s);
            if(eq(cmd,"if")||eq(cmd,"ifdef")||eq(cmd,"ifndef")){
                if(v->level==PP218_DEPTH)return fail(p,"Conditional nesting limit");int yes=0;
                if(v->active){if(eq(cmd,"if")){if(!condition(p,s,&yes))return 0;}else{char name[64];k=word(s,name,sizeof name);if(!k||!alpha(*s)||*trim(s+k))return fail(p,"Expected macro identifier");yes=lookup(p,name)>=0||builtin(name);if(eq(cmd,"ifndef"))yes=!yes;}}
                v->cond[v->level++]=(pp218_cond){v->active,yes,0};v->active=v->active&&yes;continue;}
            if(eq(cmd,"else")){if(!v->level||v->cond[v->level-1].seen_else||*s)return fail(p,"Unexpected #else");v->cond[v->level-1].seen_else=1;v->active=v->cond[v->level-1].parent&&!v->cond[v->level-1].active;continue;}
            if(eq(cmd,"endif")){if(!v->level||*s)return fail(p,"Unexpected #endif");v->active=v->cond[--v->level].parent;continue;}
            if(!v->active)continue;
            if(eq(cmd,"define")||eq(cmd,"undef")){char name[64];k=word(s,name,sizeof name);if(!k||!alpha(*s)||builtin(name))return fail(p,"Invalid or reserved macro name");int m=lookup(p,name);char *rep=trim(s+k);
                if(eq(cmd,"undef")){if(*rep)return fail(p,"Unexpected #undef operand");if(m>=0)p->macro[m]=p->macro[--p->macros];continue;}
                if(s[k]=='(')return fail(p,"Function-like macros not supported");if(len(rep)>=sizeof p->macro[0].value)return fail(p,"Macro replacement too long");
                if(m<0){if(p->macros==PP218_MACROS)return fail(p,"Macro table full");m=(int)p->macros++;}cp(p->macro[m].name,name,64);cp(p->macro[m].value,rep,1024);continue;}
            if(eq(cmd,"include")){unsigned z=0;int b=0;if(!expand(p,s,expanded,&z,0,0,&b)||!paste(p,expanded,0,0))return 0;char *q=trim(expanded);z=len(q);if(z<3||q[0]!='"'||q[z-1]!='"')return fail(p,"Expected quoted include filename");q[z-1]=0;char resolved[256];unsigned char *data=0;unsigned bytes=0;
                if(!p->read||!p->read(p->ctx,p->names[v->file],q+1,resolved,&data,&bytes)){
                    unsigned k=0;p->error[0]=0;push(p->error,&k,sizeof p->error,"Cannot read include: ",21);
                    unsigned count=len(q+1);if(count>=sizeof p->error-k)count=sizeof p->error-k-1;push(p->error,&k,sizeof p->error,q+1,count);return 0;}
                if(!push_file(p,resolved,data,bytes,1)){if(p->release)p->release(p->ctx,data);return 0;}continue;}
            if(eq(cmd,"break")){if(*s)return fail(p,"Unexpected #break operand");if(++p->breaks>p->skip_breaks)return PP218_PAUSED;continue;}
            if(eq(cmd,"info")||eq(cmd,"warn")||eq(cmd,"error")){unsigned z=0;int b=0;if(!expand(p,s,expanded,&z,0,0,&b))return 0;if(p->messages==PP218_MESSAGES)return fail(p,"Diagnostic limit exceeded");pp218_message *m=&p->message[p->messages++];m->pos=p->where;m->level=eq(cmd,"info")?0:eq(cmd,"warn")?1:2;cp(m->text,expanded,256);if(m->level==2)return fail(p,expanded);continue;}
            return fail(p,"Unknown preprocessor directive");
        }
        if(!v->active){skipped_comment(line,&v->block);continue;}
        unsigned z=0;int began=v->block;if(!expand(p,line,expanded,&z,0,0,&v->block))return 0;
        if(!paste(p,expanded,0,began))return 0;z=len(expanded);
        if(p->lines==PP218_LINES||z+1>=PP218_CAP-p->used)return fail(p,"Preprocessed source capacity exceeded");
        p->map[p->lines++]=p->where;push(p->out,&p->used,PP218_CAP,expanded,z);push(p->out,&p->used,PP218_CAP,"\n",1);
    }
    return PP218_OK;
}
int pp218_resume(pp218 *p){int rc=process(p);if(rc!=PP218_PAUSED)pp218_abort(p);return rc;}
int pp218_run(pp218 *p,const char *path,const unsigned char *src,unsigned n,unsigned skip){pp218_abort(p);p->used=p->lines=p->files=p->macros=p->messages=p->breaks=0;p->skip_breaks=skip;p->steps=0;p->error[0]=p->out[0]=0;p->where=(pp218_pos){0,1};if(!push_file(p,path,src,n,0))return PP218_ERROR;return pp218_resume(p);}
pp218_pos pp218_location(const pp218 *p,unsigned line){if(line&&line<=p->lines)return p->map[line-1];return p->where;}
