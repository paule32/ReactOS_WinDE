#include "../userland/dbasec/preproc218.h"
#include "../userland/dbasec/parser.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static pp218 p;
static db_program db;
static unsigned reads,releases;
static const char *inc="#ifndef FOO32\n#define FOO32\n#include \"foo.inc\"\n#break\n? __LINE__\n#endif\n";
static int readfile(void *ctx,const char *parent,const char *name,char path[256],unsigned char **data,unsigned *n){
    (void)ctx;(void)parent;const char *s=0;
    if(!strcmp(name,"foo.inc")){strcpy(path,"C:/foo.inc");s=inc;}
    else if(!strcmp(name,"cycle.inc")){strcpy(path,"C:/cycle.inc");s="#include \"cycle.inc\"\n";}
    else if(!strcmp(name,"broken.inc")){strcpy(path,"C:/broken.inc");s="? 1\n? missing_variable\n";}
    if(!s)return 0;*n=(unsigned)strlen(s);*data=malloc(*n?*n:1);assert(*data);memcpy(*data,s,*n);reads++;return 1;
}
static void release(void *ctx,unsigned char *s){(void)ctx;releases++;free(s);}
static int run(const char *s){return pp218_run(&p,"C:/root.prg",(const unsigned char*)s,(unsigned)strlen(s),0);}
static void parse_execute(void){assert(db_parse(&db,(const unsigned char*)p.out,p.used));assert(db_execute(&db)==DB_DONE);}
static void out(unsigned n,const char *s){assert(n<db.output_count);assert(!strcmp(db.output[n],s));}
int main(void){
    p.read=readfile;p.release=release;strcpy(p.date,"2026-12-12");strcpy(p.time,"16:24:00");
    const char *src="#define WIN32\n#ifdef WIN32\n? 1\n#else\n? 0\n#endif\n#include \"foo.inc\"\n#include \"foo.inc\"\n#define WIN32 1 ## 2\n? WIN32\n#define WIN32 \"1\" ## \"2\" ## \"3\"\n? WIN32\n#define WIN32 2 + 3 * 4\n? WIN32\n#define WIN32 (2 + 3) * 4\n? WIN32\n#if WIN32 == 20 && WIN32 > 1\n? __LINE__\n#endif\n#define WIN32 \\\n \"foo\"\n#define WIND \"foo\"\n#if WIN32 == WIND\n? WIN32\n#endif\n#undef WIN32\n#ifndef WIN32\n? __DATE__\n? __TIME__\n#endif\n#info test\n#warn check\n#break\nSetLastError(7)\n? GetLastError()\nExitProcess(2)\n? 99\n";
    assert(run(src)==PP218_PAUSED);assert(p.where.line==4&&!strcmp(p.names[p.where.file],"C:/foo.inc"));
    unsigned before=reads;assert(pp218_resume(&p)==PP218_PAUSED);assert(reads==before+1);assert(p.messages==2&&p.message[0].level==0&&p.message[1].level==1);assert(pp218_resume(&p)==PP218_OK);assert(reads==releases);
    parse_execute();assert(db.exited&&db.exit_code==2&&db.last_error==7);assert(db.output_count==11);
    out(0,"1");out(1,"5");out(2,"12");out(3,"123");out(4,"14");out(5,"20");out(6,"18");out(7,"foo");out(8,"2026-12-12"); out(9,"16:24:00");out(10,"7");
    assert(run("#if 0 && 1/0\n? 99\n#else\n? 3\n#endif\n#if 1 || 1/0\n? 4\n#endif\n#if 2 <= 2 && 2 >= 4\n? 99\n#else\n? 5\n#endif\n")==PP218_OK);parse_execute();assert(db.output_count==3);out(0,"3");out(1,"4");out(2,"5");
    assert(run("#define X 3\n? \"X\" // #ignored\n? X && #ignored\n/*\n#define X 99\n*/\n? X\n")==PP218_OK);parse_execute();out(0,"X");out(1,"3");out(2,"3");
    assert(run("#include \"broken.inc\"\n? 99\n")==PP218_OK);assert(db_parse(&db,(const unsigned char*)p.out,p.used));assert(db_execute(&db)==DB_FAILED);pp218_pos loc=pp218_location(&p,db.runtime_line);assert(loc.line==2&&!strcmp(p.names[loc.file],"C:/broken.inc"));
    assert(run("#include \"broken.inc\"\nIF\n")==PP218_OK);assert(!db_parse(&db,(const unsigned char*)p.out,p.used));loc=pp218_location(&p,db.error_line);assert(!strcmp(p.names[loc.file],"C:/root.prg"));
    assert(run("? 'would not run'\n#error abort\n")==PP218_ERROR&&p.messages==1&&p.message[0].level==2);
    assert(run("#include \"cycle.inc\"\n")==PP218_ERROR&&strstr(p.error,"depth"));assert(reads==releases);
    assert(run("#include \"missing.inc\"\n")==PP218_ERROR&&strstr(p.error,"missing.inc"));
    assert(run("#define X 1 # 2\n? X\n")==PP218_ERROR);
    assert(run("#define X Y\n#define Y X\n? X\n")==PP218_ERROR);
    assert(run("#if 1\n? 1\n")==PP218_ERROR);
    assert(run("#else\n")==PP218_ERROR);
    assert(run("#include \"foo.inc\"\n")==PP218_PAUSED);pp218_abort(&p);assert(reads==releases);
    const char *nested="? 1\nfoo()\n? 9\nPROCEDURE foo\n TRY\n ExitProcess(3)\n FINALLY\n ? 100\n ENDTRY\nRETURN\n";
    assert(run(nested)==PP218_OK);parse_execute();assert(db.exited&&db.exit_code==3&&db.output_count==1);
    puts("Stage218 preprocessor/parser OK");return 0;
}
