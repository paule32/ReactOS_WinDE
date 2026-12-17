/* Use real interpreter entry points, with the same 32-bit wire as PE32.
   Generate test sources at runtime instead of shipping huge input files. */
#include <assert.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#define APP160_ROLE 18
#include "../userland/win32/mdi240.h"
#include "../userland/win32/project240.h"
#include "../userland/win32/dbasew240.h"

static const char *names[] = {"MAIN    PRG", "FORM    WFM", "CHILD   PRG", "BIG     INC"};
static const char *files262[4];
static int shortRead;
uint32_t RedeCdStat(rede_cd56 *r) { (void)r; return REDE54_ERR; }
uint32_t RedeCdRead(rede_cd56 *r) { (void)r; return REDE54_ERR; }
uint32_t RedeGetDate(void) { return 46 << 9; }
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_MOUNT) return 0;
    for (int i = 0; i < 4; ++i)
    {
        if (!files262[i] || strcmp(names[i], r->path)) continue;
        r->size = strlen(files262[i]);
        if (r->op == R54_OPEN) return 0;
        assert(r->op == R54_FETCH250 && r->length == r->size);
        memcpy((void *)(uintptr_t)r->buffer, files262[i], r->size);
        r->result = r->size - shortRead;
        return 0;
    }
    return REDE54_ERR;
}
static run240 call;
static void start(int form, int expectFailure)
{
    call = (run240){.action=RUN_OPEN, .file=!form};
    strcpy(call.path, names[form]);
    interpret(&call);
    if (!!call.failed != expectFailure) fprintf(stderr, "Unexpected result: %s\n", call.title);
    assert(!!call.failed == expectFailure && !project_pp248.depth && !vm.stream262);
}
int main(void)
{
    /* Non-PIE low heap for the ABI payload addresses on Linux x86-64. */
    mallopt(M_MMAP_MAX, 0);
    const unsigned size = 34 * 1024 * 1024;
    char *big = malloc(size + 4096);
    assert(big);
    char literal[241];
    memset(literal, 't', 240);
    literal[240] = 0;
    char *s = big;
    for (unsigned i = 0; i < 140000; ++i)
        s += sprintf(s, "data = '%s'\r\n", literal);
    assert(s-big > 32*1024*1024 && s-big < size);
    strcpy(s, "? __LINE__\n? data\n? 12345\n");
    files262[0] = big;
    start(0, 0);
    assert(vm.code_count > 280000 && vm.pool_used > 32u*1024*1024);
    assert(call.lines == 3 && !strcmp(call.output[0],"140001") &&
           !strncmp(call.output[1], literal, 79) && !strcmp(call.output[2],"12345"));
    /* Exercise jumps, scope pages and non-consecutive physical locations. */
    s = big;
    for (int i = 0; i < 8500; ++i)
        s += sprintf(s, "IF 0\n// skip\n? 42\nENDIF\n");
    strcpy(s, "? __LINE__\n");
    start(0, 0);
    assert(vm.lex_count > 8192 && !strcmp(call.output[0], "34001"));
    memset(big, ' ', size);
    for (unsigned i=0; i<size; i+=32) big[i]='\n';
    strcpy(big+size, "f=NEW FORM()\nf.ReadModal()\n? __LINE__\n");
    files262[1]=big;
    start(1, 0);
    assert(call.form >= 0);
    call.action = RUN_RESUME;
    call.target = call.form;
    interpret(&call);
    assert(!call.failed && !strcmp(call.output[0], "1114115"));
    memset(big, 'x', size);
    big[0] = '/'; big[1] = '*';
    strcpy(big+size, "*/\r\n#define ANSWER 42\n");
    files262[3] = big;
    files262[0] = "#include \"big.inc\"\n? ANSWER\n? __LINE__\n";
    start(0, 0);
    assert(!strcmp(call.output[0], "42") && !strcmp(call.output[1], "3"));
    files262[0] = "DO child WITH 9\n? 'returned'\n";
    files262[2] = big;
    big[1] = '/';
    strcpy(big+size, "\nLOCAL x\n? x*2\n");
    start(0, 0);
    assert(!strcmp(call.output[0],"18") && !strcmp(call.output[1],"returned"));
    files262[0] = big;
    strcpy(big+size, "\n#define V 10\n? V\n? 1/0\n");
    start(0, 1);
    assert(strstr(call.title,"Line 4 "));
    strcpy(big+size, "\n? 1\n#error bad_tail\n");
    start(0, 1);
    assert(strstr(call.title,"bad_tail") && !call.lines);
    files262[0] = "? 1";
    shortRead = 1;
    start(0, 1);
    shortRead = 0;
    start(0, 0);
    assert(!strcmp(call.output[0],"1"));
    files262[0] = "? 'Hallo Welt'\n? 'zweite Zeile'\n? 'dritte Zeile'\n? 'vierte Zeile'";
    start(0,0);
    assert(call.position.log_total==4);
    call=(run240){.action=RUN_LOG285,.file=1,.target=0};interpret(&call);
    assert(!call.failed && call.lines==3 && !strcmp((char *)call.output,"Hallo Welt"));
    assert(!strcmp((char *)call.output+2*COMMAND_LINE285,"dritte Zeile"));
    call=(run240){.action=RUN_LOG285,.file=1,.target=3};interpret(&call);
    assert(call.lines==1 && !strcmp((char *)call.output,"vierte Zeile"));
    db_dispose262(&vm);
    pp_dispose262(&project_pp248);
    free(big);
    puts("DBASEW 262: PRG, WFM, DO, include, locations, large code/pool, short read and retry OK");
    return 0;
}
