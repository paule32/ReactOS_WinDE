#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "parser.h"
static db_program p;
static char source[262144];
static void run(const char *s,int expected,const char *out)
{
    if(!db_parse(&p,(const unsigned char*)s,strlen(s))){fprintf(stderr,"PARSE %u: %s\n%.300s\n",p.error_line,p.error,s);abort();}
    int r=db_execute(&p); if(r!=expected){fprintf(stderr,"EXEC %u: %s\n%.300s\n",p.runtime_line,p.runtime_message,s);abort();}
    char result[8192]={0}; for(unsigned i=0;i<p.output_count;i++){strcat(result,p.output[i]);strcat(result,"|");}
    if(strcmp(result,out)){fprintf(stderr,"OUTPUT: %s expected %s\n%.300s\n",result,out,s);abort();}
}
static void fail_parse(const char *s){assert(!db_parse(&p,(const unsigned char*)s,strlen(s)));}
int main(void)
{
    assert(DB_PARAM_LIMIT==128 && DB_CALL_LIMIT==256 && DB_LOCAL_LIMIT==512 && DB_GLOBAL_LIMIT==2048 && DB_SCOPE_LIMIT==4096 && DB_STEP_LIMIT==500000u);
    run("FUNCTION foo(a) RETURN (a+2) b=foo(42) ? b",DB_DONE,"44|");
    run("?? 'hello' ?? ' ' ?? 'world' ? 42 ?? '!'",DB_DONE,"hello world|42!|");
    run("FOR i=1 TO 10 IF i==3 BREAK ENDIF ? i ENDFOR ? i",DB_DONE,"1|2|3|");
    run("i=0 WHILE i<10 i++ FOR j=1 TO 4 IF j==2 BREAK ENDIF ? j ENDFOR IF i==2 BREAK ENDIF ENDWHILE ? i",DB_DONE,"1|1|2|");
    run("FOR i=1 TO 10 TRY TRY BREAK FINALLY ? 'inner' ENDTRY FINALLY ? 'outer' ENDTRY ENDFOR ? i",DB_DONE,"inner|outer|1|");
    run("TRY FOR i=1 TO 10 BREAK ENDFOR ? 'after' FINALLY ? 'finally' ENDTRY",DB_DONE,"after|finally|");
    run("? f() FUNCTION f TRY RETURN 9 FINALLY FOR i=1 TO 3 BREAK ENDFOR ? 'finally' ENDTRY RETURN 0",DB_DONE,"finally|9|");
    run("? f() FUNCTION f TRY RETURN 9 FINALLY FOR i=1 TO 3 TRY BREAK FINALLY ? 'inner' ENDTRY ENDFOR ? 'outer' ENDTRY RETURN 0",DB_DONE,"inner|outer|9|");
    fail_parse("BREAK");
    run("? f() ? f(3) ? f(3,4) p() p(5) FUNCTION f RETURN 1 FUNCTION f(a) RETURN a FUNCTION f(a,b) RETURN a+b PROCEDURE p ? 'p' RETURN PROCEDURE p(a) ? a RETURN",DB_DONE,"1|3|7|p|5|");
    fail_parse("FUNCTION f(a) RETURN a FUNCTION f(b) RETURN b");
    run("o=NEW Child() ? o.f(2) ? o.f(2,3) ? o.f() o.p(4) ? o.n CLASS Base OF TObject PROTECTED n=1 PROTECTED FUNCTION f(a) RETURN a+THIS.n PUBLIC FUNCTION f(a,b) RETURN a+b PUBLIC PROCEDURE p(a) THIS.n+=a RETURN ENDCLASS CLASS Child OF Base PUBLIC n=10 PUBLIC FUNCTION f(a) RETURN super().f(a)+super().n PUBLIC FUNCTION f RETURN THIS.n PUBLIC PROCEDURE p(a) super().n=3 super().p(a) RETURN ENDCLASS",DB_DONE,"13|5|10|14|");
    run("o=NEW Child() TRY ? o.secret CATCH(Exception E) ? 'blocked' ENDTRY TRY ? o.Hidden() CATCH(Exception E) ? 'blocked' ENDTRY TRY ? o.Prot CATCH(Exception E) ? 'blocked' ENDTRY TRY ? o.Test() CATCH(Exception E) ? 'blocked' ENDTRY CLASS Base OF TObject PRIVATE Secret=1 PRIVATE FUNCTION Hidden RETURN 5 PROTECTED PROPERTY Prot=2 ENDCLASS CLASS Child OF Base PUBLIC FUNCTION Test RETURN super().secret ENDCLASS",DB_DONE,"blocked|blocked|blocked|blocked|");
    run("o=NEW C() ? o.Value o.Value=7 ? o.Value ? o.Stored o.Stored=11 ? o.Stored TRY o.RO=4 CATCH(Exception E) ? E.Message ENDTRY CLASS C OF TObject PRIVATE n=3 PRIVATE FUNCTION GetN RETURN THIS.n*2 PRIVATE PROCEDURE SetN(a) THIS.n=a RETURN PUBLIC PROPERTY Value READ GetN WRITE SetN PUBLIC PROPERTY Stored=9 PUBLIC PROPERTY RO READ n ENDCLASS",DB_DONE,"6|14|9|11|Property is read-only|");
    run("o=NEW C() ? 3+o.Value+o.Value o.Value=7 ? o.Value ? o.Test() CLASS C OF TObject PRIVATE n=2 PUBLIC PROPERTY Value READ n WRITE n PUBLIC FUNCTION Test Value=8 RETURN Value ENDCLASS",DB_DONE,"7|7|8|");
    run("s=NEW STRING('Hello') s.Append(' World') ? s ? s.Value ? s.Length ? s.Length() ? s.Upper() ? s.Lower() ? s.SubString(7,5) s.Clear() ? s.Length s.Value='new' ? s.ToString() s.Free()",DB_DONE,"Hello World|Hello World|11|11|HELLO WORLD|hello world|World|0|new|");
    run("s=NEW S('abc') ? s.Upper() CLASS S OF STRING ENDCLASS",DB_DONE,"ABC|");
    run("? f(255) FUNCTION f(n) IF n==0 RETURN 0 ENDIF RETURN 1+f(n-1)",DB_DONE,"255|");
    run("TRY ? f(256) CATCH(Exception E) ? E.Message ENDTRY FUNCTION f(n) IF n==0 RETURN 0 ENDIF RETURN f(n-1)",DB_DONE,"Procedure or method recursion limit reached|");
    char *a=source; a+=sprintf(a,"? many("); for(int i=0;i<128;i++)a+=sprintf(a,"%s%d",i?",":"",i); a+=sprintf(a,") FUNCTION many("); for(int i=0;i<128;i++)a+=sprintf(a,"%sp%d",i?",":"",i); a+=sprintf(a,") RETURN p0+p127"); run(source,DB_DONE,"127|");
    a=source; a+=sprintf(a,"? many("); for(int i=0;i<129;i++)a+=sprintf(a,"%s%d",i?",":"",i); a+=sprintf(a,") FUNCTION many RETURN 0");fail_parse(source);
    a=source; a+=sprintf(a,"LOCAL "); for(int i=0;i<512;i++)a+=sprintf(a,"%sv%d",i?",":"",i); a+=sprintf(a," v511=9 ? v511");run(source,DB_DONE,"9|");
    a=source; a+=sprintf(a,"LOCAL "); for(int i=0;i<513;i++)a+=sprintf(a,"%sv%d",i?",":"",i);run(source,DB_FAILED,"");assert(strstr(p.runtime_message,"Local variable limit"));
    a=source; for(int i=0;i<2048;i++)a+=sprintf(a,"v%d=%d;",i,i); a+=sprintf(a,"? v2047");run(source,DB_DONE,"2047|");assert(p.exec.var_count==2048);strcat(source," v2048=1");run(source,DB_FAILED,"2047|");assert(strstr(p.runtime_message,"Variable limit"));
    a=source; for(int i=0;i<4095;i++)a+=sprintf(a,"IF 0 ENDIF;");a+=sprintf(a,"? 1");run(source,DB_DONE,"1|");assert(p.lex_count==4096);strcat(source," IF 0 ENDIF");fail_parse(source);
    run("i=0 WHILE i<120000 i++ ENDWHILE ? i",DB_DONE,"120000|");
    run("i=0 WHILE i==0 i+=0 ENDWHILE",DB_FAILED,"");assert(p.exec.steps==500001u);
    printf("Stage201 tests OK; sizeof(db_program)=%zu\n",sizeof(p));
}
