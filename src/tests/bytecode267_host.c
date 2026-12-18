#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "../userland/dbasec/parser.h"
#include "../userland/dbasec/preproc218.h"
static unsigned pp_drive218 = 'C', pp_media218;
#include "../userland/dbasec/files248.h"
static db_program compiler, runner;
static pp218 cpp, rpp;
static unsigned char store[2000000];
static unsigned stored;
static const char *value = "#define VALUE 1979";
static int offline;
#ifdef REDE_CACHE296_TEST
static int meta296;
static unsigned input_stamp296,cache_stamp296,source_reads296;
#endif
#ifdef REDE_DBASEW262
int db_break263(void)
{
    return 0;
}
#endif
uint32_t RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return 1;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return 1;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_MOUNT)
        return 0;
    const unsigned char *p;
    const char *ext = r->path + 8;
    int cache = !strcmp(ext, "PRO") || !strcmp(ext, "WFO");
#ifdef REDE_CACHE296_TEST
    if(r->op==R54_DATE193){
        if(!meta296||!stored)return 1;
        if(cache){r->size=stored;r->result=cache_stamp296;return 0;}
        db_header267 h;assert(db_header_ok267(store,stored,&h));
        for(unsigned i=0;i<h.inputs;i++){
            db_input267 v;char packed[256];memcpy(&v,store+h.dependencies+i*sizeof v,sizeof v);
            if(pp_pack218(v.path,packed,0)&&!strcmp(packed,r->path)){r->size=v.size;r->result=input_stamp296;return 0;}
        }return 1;
    }
    if(!cache&&r->op!=R54_OPEN)source_reads296++;
#endif
    if (cache)
    {
        if (r->op == R54_STORE250)
        {
            rede_store250 *d = (void *)(uintptr_t)r->buffer;
            assert(d->expectedPlusOne == (stored ? stored + 1 : 0) && r->length <= sizeof store);
            memcpy(store, (void *)(uintptr_t)d->data, r->length);
            stored = r->result = r->length;
            return 0;
        }
        if (!stored)
            return 1;
        p = store;
        r->size = stored;
    }
    else
    {
        if (offline)
            return 1;
        if (!strcmp(r->path, "ENV     INC"))
            p = (const unsigned char
                     *)"#include \"value.inc\"\n#ifdef WIN32\n#define PLATFORM \"GUI DBRUN\"\n#else\n#define PLATFORM \"DOS32 DBRUN\"\n#endif";
        else if (!strcmp(r->path, "VALUE   INC"))
            p = (const unsigned char *)value;
        else if (!strcmp(r->path, "FOO     PRG"))
            p = (const unsigned char *)"LOCAL a,b,c\n? a\n? b\n? c";
        else
            return 1;
        r->size = strlen((const char *)p);
    }
    if (r->op == R54_OPEN)
        return 0;
    assert((r->op == R54_FETCH250 || r->op == R54_READ) && r->offset + r->length <= r->size);
    memcpy((void *)(uintptr_t)r->buffer, p + r->offset, r->length);
    r->result = r->length;
    return 0;
}
static void clear267(db_program *p, pp218 *pp)
{
#ifdef REDE_DBASEW262
    db_dispose262(p);
    pp_dispose262(pp);
#else
    db_cancel(p);
    pp218_abort(pp);
#endif
    memset(p, 0, sizeof *p);
    memset(pp, 0, sizeof *pp);
}
static const char *path = "C:/PROGRAM1.PRG";
static void compile267(const char *text, int persist)
{
    clear267(&compiler, &cpp);
    unsigned n = strlen(text);
    assert(!probe267(path, (const unsigned char *)text, n, 0));
    cpp.read = pp_read218;
    cpp.release = pp_release218;
    strcpy(cpp.date, "2026-12-15");
    strcpy(cpp.time, "10:11:12");
    assert(pp218_run(&cpp, path, (const unsigned char *)text, n, 0) == PP218_OK);
#ifdef REDE_DBASEW262
    compiler.stream262 = &cpp;
#endif
    if (!db_parse(&compiler, (const unsigned char *)cpp.out, cpp.used))
    {
        fprintf(stderr, "%s: %u %s\n", text, compiler.error_line, compiler.error);
        abort();
    }
    assert(finish267(&compiler, &cpp, persist));
}
static int load267(const unsigned char *b, unsigned n)
{
    clear267(&runner, &rpp);
    return db_decode267(&runner, &rpp, b, n);
}
static int run267(void)
{
    assert(load267(image267.data, image267.size));
    connect_do248(&runner, &rpp);
    return db_execute(&runner);
}
static void check267(int v)
{
    assert(run267() == DB_DONE && runner.output_count == 4);
    assert(!strcmp(runner.output[0], DB_TARGET267 == 1 ? "DOS32 DBRUN" : "GUI DBRUN"));
    assert(!strcmp(runner.output[1], "42") && !strcmp(runner.output[2], "Bytecode"));
    assert(atoi(runner.output[3]) == v);
}
static char *read267(const char *file)
{
    static char s[4096];
    FILE *f = fopen(file, "rb");
    assert(f);
    size_t n = fread(s, 1, sizeof s - 1, f);
    assert(feof(f));
    fclose(f);
    s[n] = 0;
    return s;
}
int main(int argc, char **argv)
{
    char target[256];
    assert(name267("C:/MAIN.PRG", target) && !strcmp(target, "C:/MAIN.PRO"));
    assert(name267("C:/FORMS/Test.wfm", target) && !strcmp(target, "C:/FORMS/Test.WFO"));
    char *text = read267("PROGRAM1.PRG");
    if (argc == 4)
    {
        FILE *in = fopen(argv[1], "rb");
        if (in)
        {
            stored = fread(store, 1, sizeof store, in);
            assert(feof(in));
            fclose(in);
        }
        int expected = atoi(argv[2]);
        if (expected == 2026)
            value = "#define VALUE 2026";
        int form = !strcmp(argv[3], "form");
        if (form)
        {
            path = "C:/FORM1.WFM";
            text = read267("FORM1.WFM");
        }
        if (form || !strcmp(argv[3], "write"))
        {
            compile267(text, 1);
            assert(wire267.mode == DB_SAVED267);
            FILE *out = fopen(argv[1], "wb");
            assert(out && fwrite(store, 1, stored, out) == stored);
            fclose(out);
        }
        else
        {
            assert(probe267(path, (const unsigned char *)text, strlen(text), 0));
            assert(wire267.mode == DB_HIT267);
        }
        offline = 1;
        if (form)
            assert(run267() == DB_WAIT_MODAL);
        else
            check267(expected);
        return 0;
    }
    compile267(text, 1);
    db_header267 h;
    assert(db_header_ok267(store, stored, &h));
    assert(h.inputs == 4 && h.files == 3 && h.entry > h.code && store[h.entry] == OP_PRINT &&
           h.modules == 2);
    assert(wire267.mode == DB_SAVED267);
#ifdef REDE_CACHE296_TEST
    meta296=1;cache_stamp296=header_stamp296(&h);assert(cache_stamp296);
    input_stamp296=cache_stamp296-1;source_reads296=0;
    assert(probe267(path,0,0,0));assert(!source_reads296);
    assert(wire267.mode==DB_HIT267);check267(1979);
    input_stamp296=cache_stamp296+1;
    assert(!probe267(path,(const unsigned char *)text,strlen(text),0));
    input_stamp296=cache_stamp296;assert(!probe267(path,0,0,0));
    assert(probe267(path,(const unsigned char *)text,strlen(text),0));
    input_stamp296=cache_stamp296&0xffff0000u;assert(!probe267(path,0,0,0));
    meta296=0;
    assert(probe267(path,(const unsigned char *)text,strlen(text),0));
#endif
    check267(1979);
    assert(probe267(path, (const unsigned char *)text, strlen(text), 0));
    assert(wire267.mode == DB_HIT267);
    check267(1979);
    value = "#define VALUE 2026";
    compile267(text, 1);
    check267(2026);
    assert(!probe267(path, (const unsigned char *)"?", 1, 0));
    offline = 1;
    assert(probe267(path, 0, 0, 1));
    check267(2026);
    assert(!load267(store, stored - 1));
    store[0] ^= 1;
    assert(!load267(store, stored));
    store[0] ^= 1;
    store[h.entry] = 0;
    assert(!load267(store, stored));
    unsigned sum = db_hash267(store, 88) ^ db_hash267(store + 92, stored - 92);
    memcpy(store + 88, &sum, 4);
    assert(!load267(store, stored));
    offline = 0;
    stored = 0;
    compile267("? 'first'\nFUNCTION f()\nRETURN 5\n? f()", 0);
    assert(run267() == DB_DONE && runner.output_count == 2 && !strcmp(runner.output[1], "5"));
    compile267("TRY\n? 2/0\nCATCH (Exception e)\n? 'caught'\nFINALLY\n? 'end'\nENDTRY", 0);
    assert(run267() == DB_DONE && runner.output_count == 2);
    compile267("? __TIME__", 1);
    assert(!probe267(path, (const unsigned char *)"? __TIME__", 10, 0));
    path = "C:/FORM1.WFM";
    compile267(read267("FORM1.WFM"), 0);
    assert(run267() == DB_WAIT_MODAL);
    assert(db_click(&runner, 1));
    assert(db_resume_modal(&runner, 0) == DB_DONE && runner.output_count == 2);
    assert(!strcmp(runner.output[1], "Form closed"));
#ifdef REDE_DBASEW262
    /* Input over 32 MiB, many instruction pages and strings spanning banks. */
    path = "C:/BIG.PRG";
    unsigned bytes = 34u * 1024u * 1024u;
    char *big = malloc(bytes + 1);
    assert(big);
    memset(big, ' ', bytes);
    memcpy(big, "/*", 2);
    memcpy(big + bytes - 200000, "*/\n", 3);
    unsigned at = bytes - 199997;
    for (unsigned i = 0; i < 8000; i++)
    {
        const char *row = "x='123456789012345'\n";
        memcpy(big + at, row, strlen(row));
        at += strlen(row);
    }
    strcpy(big + at, "? x");
    compile267(big, 0);
    free(big);
    assert(compiler.banks262 > 1 && compiler.blocks262 > 1);
    assert(run267() == DB_DONE && runner.output_count == 1 &&
           !strcmp(runner.output[0], "123456789012345"));
#endif
#ifdef REDE_GMP285
    path = "C:/GMP.PRG";
    compile267("a=BigInteger('123456789012345678901234567890')\n"
               "b=a\na+=1\n? b\n? a\n? BigPow(BigInteger('2'),1000)\n"
               "? BigFloat('1',512)/8\n? BigPrecision(BigFloat('1',512))\n"
               "? a>b\nTRY\n? a/0\nCATCH (Exception e)\n? 'caught'\nENDTRY", 0);
    assert(run267()==DB_DONE && runner.output_count==8);
    assert(!strcmp(runner.output[0],"123456789012345678901234567890"));
    assert(!strcmp(runner.output[1],"123456789012345678901234567891"));
    const char *pow1000="10715086071862673209484250490600018105614048117055336074437503883703510511249361224931983788156958581275946729175531468251871452856923140435984577574698574803934567774824230985421074605062371141877954182153046474983581941267398767559165543946077062914571196477686542167660429831652624386837205668069376";
    assert(strlen(runner.output[2])==255 && !strncmp(runner.output[2],pow1000,255) && !strcmp(runner.output[3],pow1000+255));
    assert(!strcmp(runner.output[4],"0.125") && !strcmp(runner.output[5],"512"));
    assert(!strcmp(runner.output[6],"1") && !strcmp(runner.output[7],"caught"));
    db_cancel(&runner);assert(!runner.big285);
    puts("GMP bytecode: exact 1000-bit integer, 512-bit float, alias, compare and exception OK");
#endif
    clear267(&runner, &rpp);
    clear267(&compiler, &cpp);
    reset_image267();
    discard_previous267();
    puts("Bytecode 267: cache, nested inputs, DO offline, entry, corruption, exception, WFM OK");
    return 0;
}
