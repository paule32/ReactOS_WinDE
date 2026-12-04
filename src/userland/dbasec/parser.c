#include "parser.h"
typedef struct {const unsigned char *p; unsigned n,i,line; const char *error;} lexer;
typedef struct {char name[DB_NAME_CAP]; unsigned line; int kind;} token;
static int alpha(unsigned c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int alnum(unsigned c){return alpha(c)||(c>='0'&&c<='9');}
static unsigned upper(unsigned c){return c>='a'&&c<='z'?c-32:c;}
static int equal(const char*a,const char*b){while(*a&&upper((unsigned char)*a)==upper((unsigned char)*b)){a++;b++;}return !*a&&!*b;}
static unsigned peek(lexer*l,unsigned ahead){return ahead<l->n-l->i?l->p[l->i+ahead]:0;}
static void advance(lexer*l){if(l->i<l->n){unsigned c=l->p[l->i++];if(c=='\n'||(c=='\r'&&peek(l,0)!='\n'))l->line++;}}
static token next(lexer*l){token t={{0},l->line,0};
 for(;;){unsigned c=peek(l,0),d=peek(l,1);if(l->i==l->n)break;
  if(c==' '||c=='\t'||c=='\r'||c=='\n'){advance(l);continue;}
  if((c=='/'&&d=='/')||(c=='&'&&d=='&')||(c=='*'&&d=='*')){while(l->i<l->n&&peek(l,0)!='\n'&&peek(l,0)!='\r')advance(l);continue;}
  if(c=='/'&&d=='*'){unsigned line=l->line;advance(l);advance(l);while(l->i<l->n&&!(peek(l,0)=='*'&&peek(l,1)=='/'))advance(l);if(l->i==l->n){t.line=line;l->error="Unterminated block comment";t.kind=-1;return t;}advance(l);advance(l);continue;}break;
 }
 t.line=l->line;if(l->i==l->n)return t;
 if(!alpha(peek(l,0))){l->error="Unexpected character";t.kind=-1;return t;}
 unsigned n=0;while(alnum(peek(l,0))){if(n==DB_NAME_CAP-1){l->error="Identifier too long";t.kind=-1;return t;}t.name[n++]=(char)peek(l,0);advance(l);}t.kind=1;return t;
}
static int fail(db_program*p,lexer*l,token t,const char*e){p->error_line=t.line;p->error=l->error?l->error:e;return 0;}
static int keyword(token t,const char*s){return t.kind==1&&equal(t.name,s);}
int db_parse(db_program*p,const unsigned char*src,unsigned n){lexer l={src,n,0,1,0};p->count=0;p->line=1;p->error=0;p->error_line=0;
 if(n>=3&&src[0]==0xef&&src[1]==0xbb&&src[2]==0xbf)l.i=3;
 for(;;){token start=next(&l);if(!start.kind)break;if(!keyword(start,"CLASS"))return fail(p,&l,start,"Expected CLASS");
  token name=next(&l);if(name.kind!=1||keyword(name,"CLASS")||keyword(name,"OF")||keyword(name,"ENDCLASS")||keyword(name,"FORM")||keyword(name,"TWINDOW")||keyword(name,"TOBJECT"))return fail(p,&l,name,"Expected new class name");
  if(p->count==DB_CLASS_LIMIT)return fail(p,&l,name,"Class limit reached");
  for(unsigned i=0;i<p->count;i++)if(equal(name.name,p->classes[i].name))return fail(p,&l,name,"Duplicate class name");
  token of=next(&l);if(!keyword(of,"OF"))return fail(p,&l,of,"Expected OF");
  token parent=next(&l);int base=-1,form=0;
  if(keyword(parent,"FORM")||keyword(parent,"TWINDOW")){base=-2;form=1;}else if(keyword(parent,"TOBJECT"))base=-3;else{for(unsigned i=0;i<p->count;i++)if(equal(parent.name,p->classes[i].name)){base=(int)i;form=p->classes[i].form;break;}}
  if(parent.kind!=1||base==-1)return fail(p,&l,parent,"Unknown parent class");
  token end=next(&l);if(!keyword(end,"ENDCLASS"))return fail(p,&l,end,"Expected ENDCLASS (class members not supported yet)");
  db_class*c=&p->classes[p->count++];for(unsigned i=0;i<DB_NAME_CAP;i++)c->name[i]=name.name[i];c->parent=base;c->form=form;c->line=start.line;
 }
 p->line=l.line;return 1;
}
