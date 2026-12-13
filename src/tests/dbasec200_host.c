#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "parser.h"
static db_program p;
static void run(const char *s, int expected, const char *outs)
{
 if(!db_parse(&p,(const unsigned char*)s,strlen(s))){fprintf(stderr,"PARSE %u: %s\n%s\n",p.error_line,p.error,s);assert(0);}
 int r=db_execute(&p); if(r!=expected){fprintf(stderr,"EXEC %u: %s\n%s\n",p.runtime_line,p.runtime_message,s);assert(0);}
 char result[8192]={0}; for(unsigned i=0;i<p.output_count;i++){strcat(result,p.output[i]);strcat(result,"|");}
 if(strcmp(result,outs)){fprintf(stderr,"OUTPUT: %s expected %s\n",result,outs);assert(0);}
}
int main(void){
 run("a=3 IF a == 2 ? 'nein' ELSE ? 'ja' ENDIF",DB_DONE,"ja|");
 run("i=2 WHILE i = 2 ? 'test' i=i+1 ENDWHILE i++ i+=4 i-- i-=4 ? i",DB_DONE,"test|3|");
 run("foo() bar(2,3) ? ret() ? val() PROCEDURE foo ? 'foo' RETURN PROCEDURE bar(p1,p2) ? p1+p2 RETURN FUNCTION ret a=2 RETURN 2 FUNCTION val a=2 RETURN a",DB_DONE,"foo|5|2|2|");
 run("FOR i=1 TO 10 ? i ENDFOR ? i",DB_DONE,"1|2|3|4|5|6|7|8|9|10|11|");
 run("? fact(5) FUNCTION fact(n) IF n==0 RETURN 1 ENDIF RETURN n*fact(n-1)",DB_DONE,"120|");
 run("? add(2,add(3,4)) FUNCTION add(a,b) RETURN a+b",DB_DONE,"9|");
 run("TRY THROW NEW Exception('Error') CATCH(Exception E) ? E.Message ENDTRY",DB_DONE,"Error|");
 run("? f() FUNCTION f TRY RETURN 9 FINALLY ? 'finally' ENDTRY RETURN 0",DB_DONE,"finally|9|");
 run("o=NEW C() o.foo(2,3) ? o.val(2,3) CLASS C OF TObject PUBLIC n=0 PROCEDURE foo(a,b) FOR i=1 TO a THIS.n+=b ENDFOR RETURN FUNCTION val(a,b) LOCAL x x=a+b+THIS.n RETURN x ENDCLASS",DB_DONE,"11|");
 run("FOR i=1 TO 2 FOR j=1 TO 2 LOCAL x x=i+j ? x ENDFOR ENDFOR",DB_DONE,"2|3|3|4|");
 run("i=0 WHILE i==0 i+=0 ENDWHILE",DB_FAILED,""); assert(strstr(p.runtime_message,"step limit"));
 run("a=3 ? add(2,3) ? a FUNCTION add(a,b) RETURN a+b",DB_DONE,"5|3|");
 run("FOR i=1 TO bound() ? i ENDFOR FUNCTION bound ? 'bound' RETURN 3",DB_DONE,"bound|1|2|3|");
 run("n=0 FOR i=3 TO 1 n++ ENDFOR WHILE n==1 ? 'wrong' ENDWHILE ? n",DB_DONE,"0|");
 run("FOR i=1 TO 3 LOCAL x x=i ENDFOR x=7",DB_FAILED,""); assert(strstr(p.runtime_message,"outside its scope"));
 run("LOCAL i i=0 WHILE i<1000 LOCAL t t=i i++ ENDWHILE ? i",DB_DONE,"1000|");
 run("? f() FUNCTION f TRY RETURN 9 FINALLY TRY THROW NEW Exception('inner') CATCH(Exception E) ? E.Message ENDTRY ? 'after' ENDTRY RETURN 0",DB_DONE,"inner|after|9|");
 run("TRY ? f() CATCH(Exception E) ? E.Message ENDTRY FUNCTION f TRY RETURN 9 FINALLY THROW NEW Exception('override') ENDTRY RETURN 0",DB_DONE,"override|");
 run("? f() FUNCTION f TRY TRY RETURN 9 FINALLY ? 'inner' ENDTRY FINALLY ? 'outer' ENDTRY RETURN 0",DB_DONE,"inner|outer|9|");
 run("o=NEW Derived() ? o.Sum(4,5) CLASS Base OF TObject FUNCTION Sum(a,b) RETURN a+b ENDCLASS CLASS Derived OF Base ENDCLASS",DB_DONE,"9|");
 run("o=NEW C() ? o.F(5) CLASS C OF TObject FUNCTION F(n) IF n==0 RETURN 1 ENDIF RETURN n*F(n-1) ENDCLASS",DB_DONE,"120|");
 run("o=NEW C() ? o.M(2,3) CLASS C OF TObject FUNCTION M(a,b) LOCAL i,n n=0 FOR i=1 TO a n+=b ENDFOR WHILE n==6 n-- ENDWHILE RETURN n ENDCLASS",DB_DONE,"5|");
 run("TRY ? p() CATCH(Exception E) ? E.Message ENDTRY PROCEDURE p RETURN",DB_DONE,"Procedure has no return value|");
 run("TRY foo(1) CATCH(Exception E) ? E.Message ENDTRY PROCEDURE foo(a,b) RETURN",DB_DONE,"Procedure or function parameter mismatch|");
 run("TRY i=2147483647 i++ CATCH(OverflowException E) ? E.Message ENDTRY",DB_DONE,"Integer overflow|");
 run("? str('hello',' world') FUNCTION str(a,b) RETURN a+b",DB_DONE,"hello world|");
 run("? f(1,2,3,4,5,6,7,8) FUNCTION f(a,b,c,d,e,g,h,i) RETURN a+b+c+d+e+g+h+i",DB_DONE,"36|");
 run("? fact(11) FUNCTION fact(n) IF n==0 RETURN 1 ENDIF RETURN fact(n-1)",DB_DONE,"1|");
 run("TRY ? f(256) CATCH(Exception E) ? E.Message ENDTRY FUNCTION f(n) IF n==0 RETURN 0 ENDIF RETURN f(n-1)",DB_DONE,"Procedure or method recursion limit reached|");
 puts("Stage200: 29 interpreter scenarios OK");
}
