/* Direct DBASEW service calls through the same ABI and FAT reader as Ring 3. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define APP160_ROLE 18
#include "../userland/win32/mdi240.h"
#include "../userland/win32/project240.h"
#include "../userland/win32/dbasew240.h"

static struct
{
    const char *name, *source;
} disk[32];
static int fileCount;
static void add(const char *file, const char *src)
{
    disk[fileCount].name = file;
    disk[fileCount++].source = src;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeGetDate(void)
{
    return (46 << 9) | 513;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_MOUNT)
        return 0;
    for (int k = 0; k < fileCount; k++)
    {
        if (strcmp(r->path, disk[k].name))
            continue;
        r->size = strlen(disk[k].source);
        if (r->op == R54_OPEN)
            return 0;
        if (r->op == R54_FETCH250)
            assert(r->offset == 0 && r->length == r->size);
        else
            assert(r->op == R54_READ && r->offset + r->length <= r->size);
        memcpy((void *)(uintptr_t)r->buffer, disk[k].source + r->offset, r->length);
        r->result = r->length;
        return 0;
    }
    return REDE54_ERR;
}
static run240 call;
static void run(const char *src, const char *expected)
{
    disk[0].source = src;
    call = (run240){.action = RUN_OPEN, .file = 1, .path = "MAIN    PRG"};
    interpret(&call);
    char text[2048] = {0};
    for (int i = 0; i < call.lines; i++)
    {
        strcat(text, call.output[i]);
        strcat(text, "|");
    }
    if (call.failed || strcmp(text, expected))
    {
        fprintf(stderr, "%s\n%s: %s vs %s\n", src, call.title, text, expected);
        assert(0);
    }
}
int main(void)
{
    static char demo[3][2048];
    const char *names[] = {"MAIN.PRG", "FOO.PRG", "CHANGE.PRG"};
    for (int k = 0; k < 3; k++)
    {
        FILE *f = fopen(names[k], "rb");
        assert(f);
        assert(fread(demo[k], 1, 2047, f) > 0);
        fclose(f);
    }
    add("MAIN    PRG", demo[0]);
    add("FOO     PRG", demo[1]);
    add("CHANGE  PRG", demo[2]);
    run(demo[0], "42|Test|14|Hallo aus CHANGE.PRG|");
    add("BARE    PRG", "? 'global'\nFUNCTION unused()\n? 'wrong'\nRETURN 3\n? 'end'\n");
    run("DO bare.prg\nDO BARE\n? 'done'", "global|end|global|end|done|");
    assert(vm.module_count == 2);
    assert(db_execute(&vm) == DB_DONE && vm.output_count == 5);
    add("A       PRG", "LOCAL a,b\n? a\n? b\na=4\n? same()\nFUNCTION same()\nRETURN 'child'");
    run("LOCAL a\na=8\nDO a WITH a,'x,y'\n? a\n? same()\nFUNCTION same()\nRETURN 'root'",
        "8|x,y|child|8|root|");
    run("DO foo WITH .NOT. .F.,.T. .XOR. .T.,'a'='a' .AND. 1 < 3 .OR. .F.", "1|0|1|");
    run("n=0\nDO foo WITH next(),next(),next()\nFUNCTION next()\nn++\nRETURN n", "1|2|3|");
    add("SUB        /NEST    PRG", "#include \"expr.inc\"\nLOCAL x\nDO inner WITH x+BASE\n? x");
    add("SUB        /EXPR    INC", "#define BASE 100");
    add("SUB        /INNER   PRG", "LOCAL x\n? x\nRETURN\n? 'never'");
    run("DO \"sub/nest\" WITH -2", "98|-2|");
    add("BAD     PRG", "FUNCTION x()\nIF\n");
    add("ERROR   PRG", "TRY\n? 4/0\nFINALLY\n? 'child finally'\nENDTRY");
    run("IF 0\nDO missing\nENDIF\nTRY\nDO error\nCATCH(DivideByZeroException E)\n? 'caught'\nFINALLY\n? 'parent finally'\nENDTRY",
        "child finally|caught|parent finally|");
    run("TRY\nDO bad\nCATCH(Exception E)\n? 'syntax'\nENDTRY\nDO bare", "syntax|global|end|");
    run("TRY\nDO missing\nCATCH(Exception E)\n? 'missing'\nENDTRY", "missing|");
    run("TRY\nDO bare WITH 1\nCATCH(Exception E)\n? 'arity'\nENDTRY", "arity|");
    run("TRY\nDO foo WITH 1/0,2,3\nCATCH(Exception E)\n? 'eval'\nENDTRY", "eval|");
    add("LOOP    PRG", "DO loop");
    run("TRY\nDO loop\nCATCH(Exception E)\n? 'depth'\nENDTRY\nDO bare", "depth|global|end|");
    assert(!vm.do_depth && !vm.exec.call_depth && !vm.exec.local_count);
    add("POP     PRG", "LOCAL x\nf=NEW FORM()\nf.ReadModal()\n? x");
    run("DO pop WITH 77\n? 'resumed'", "");
    assert(vm.exec.status == DB_WAIT_MODAL && call.form >= 0);
    call.action = RUN_RESUME;
    call.target = call.form;
    interpret(&call);
    assert(!call.failed && call.lines == 2 && !strcmp(call.output[0], "77") &&
           !strcmp(call.output[1], "resumed"));
    run("DO foo WITH test(3),4,5\nFUNCTION test(n)\nDO a WITH n,n\nRETURN n*3", "3|3|child|9|4|5|");
    add("STOP    PRG", "ExitProcess(7)");
    run("DO stop\n? 'never'", "");
    assert(vm.exit_code == 7 && !vm.do_depth);
    const char *bad[] = {"DO", "DO foo WITH", "DO foo WITH 2,", "DO foo.txt", "DO ''"};
    for (unsigned k = 0; k < sizeof bad / sizeof *bad; k++)
        assert(!db_parse(&vm, (const unsigned char *)bad[k], strlen(bad[k])));
    puts(
        "DBASEW: DO, WITH, nested files, expressions, object identity, exceptions and modal resume OK");
}
