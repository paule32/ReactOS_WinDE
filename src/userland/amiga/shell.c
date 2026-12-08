#include "amiga174.h"
static char image[13]="DF0.ADF", cwd[128]="", pending[128];
static int pending_kind;
static unsigned len(const char*s){unsigned n=0;while(s[n])n++;return n;}
static void cp(char*d,unsigned n,const char*s){unsigned i=0;while(i+1<n&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static int upper(int c){return c>='a'&&c<='z'?c-32:c;}
static int eq(const char*a,const char*b){while(*a&&upper(*a)==upper(*b)){a++;b++;}return !*a&&!*b;}
static void append(amiga174*r,const char*s){do{if(r->count==A174_ROWS){for(int i=1;i<A174_ROWS;i++)cp(r->lines[i-1],A174_COLS+1,r->lines[i]);r->count--;}
 char*d=r->lines[r->count++];unsigned i=0;while(*s&&*s!='\n'&&i<A174_COLS)d[i++]=*s++;d[i]=0;if(*s=='\n')s++;}while(*s);}
static int cat(char*d,unsigned n,const char*s){unsigned a=len(d),b=len(s);if(a+b>=n)return 0;cp(d+a,n-a,s);return 1;}
static int path(char*d,const char*s){d[0]=0;if(*s=='/')s++;else cp(d,128,cwd);if(*s&&*d&&!cat(d,128,"/"))return 0;return cat(d,128,s);}
int amiga_entry(amiga174*r){
 if(r->op==A174_GEOMETRY){AmigaGeometry174(r);return 0;}
 if(r->op==A174_WM_INIT||r->op==A174_MOUSE){AmigaWindowEvent174(r);if(r->wm.shell_opened)pending_kind=0;r->program[0]=0;return 0;}
 r->program[0]=0;r->close=0;
 if(r->op==A174_INIT){r->count=r->len=0;r->input[0]=0;pending_kind=0;return 0;}
 if(r->op==A174_RESULT){if(r->output[0])append(r,r->output);if(r->success==1){if(pending_kind==1){cp(image,sizeof image,pending);cwd[0]=0;}else if(pending_kind==2)cp(cwd,sizeof cwd,pending);}if(r->success!=2)pending_kind=0;AmigaWindowEvent174(r);return 0;}
 if(r->op!=A174_KEY)return 0;
 unsigned a=r->ascii;if((r->flags&1))return 0;
 if(a==8||r->scan==14){if(r->len)r->input[--r->len]=0;AmigaWindowEvent174(r);return 0;}
 if(a!=13&&r->scan!=0x1c){if(a>=32&&a<=255&&r->len<A174_INPUT){r->input[r->len++]=(char)a;r->input[r->len]=0;}AmigaWindowEvent174(r);return 0;}
 char line[A174_INPUT+9]="1.SYS:> ";cat(line,sizeof line,r->input);append(r,line);
 char *s=r->input;while(*s==' ')s++;char *arg=s;while(*arg&&*arg!=' ')arg++;if(*arg)*arg++=0;while(*arg==' ')arg++;
 unsigned cmdlen=len(s);if(cmdlen>4&&eq(s+cmdlen-4,".EXE"))s[cmdlen-4]=0;
 if(eq(s,"CLEAR")||eq(s,"CLS"))r->count=0;
 else if(eq(s,"ECHO"))append(r,arg);
 else if(eq(s,"HELP"))append(r,"FORMAT [name.ADF], MOUNT name.ADF, CD path, MKDIR path, DIR [path], ECHO, CLEAR, VERSION, EXIT");
 else if(eq(s,"VERSION"))append(r,"ReactOS DE AmigaShell PE32 174");
 else if(eq(s,"EXIT"))r->close=1;
 else if(eq(s,"FORMAT")||eq(s,"MOUNT")){const char*f=*arg?arg:"DF0.ADF";if(len(f)>=sizeof image)append(r,"Invalid ADF filename (8.3)");else{cp(pending,sizeof pending,f);pending_kind=1;cp(r->program,sizeof r->program,eq(s,"FORMAT")?"FORMAT.EXE":"DIR.EXE");cp(r->argument,sizeof r->argument,f);cat(r->argument,sizeof r->argument,"|");}}
 else if(eq(s,"DIR")||eq(s,"MKDIR")||eq(s,"CD")){char p[128];if(eq(s,"CD")&&eq(arg,"..")){cp(p,sizeof p,cwd);unsigned n=len(p);while(n&&p[n-1]!='/')n--;if(n)n--;p[n]=0;}else if(!path(p,arg)){append(r,"Path too long");goto end;}
 if(eq(s,"MKDIR")&&!*arg){append(r,"Usage: MKDIR path");goto end;}cp(r->program,sizeof r->program,eq(s,"MKDIR")?"MKDIR.EXE":"DIR.EXE");cp(r->argument,sizeof r->argument,image);cat(r->argument,sizeof r->argument,"|");cat(r->argument,sizeof r->argument,p);if(eq(s,"CD")){cp(pending,sizeof pending,p);pending_kind=2;}}
 else if(*s)append(r,"Unknown command. Type HELP.");
 end:r->len=0;r->input[0]=0;AmigaWindowEvent174(r);return 0;
}
