#include "../userland/shell32/abi.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;
typedef uint32_t u32;
#define DOS_LINE 256
static int length(const char *s)
{
    return (int)strlen(s);
}
static int printable(u32 c)
{
    return (c >= 32 && c <= 126) || c == 0xe4 || c == 0xf6 || c == 0xfc || c == 0xc4 || c == 0xd6 ||
           c == 0xdc || c == 0xdf;
}
static int dos_upper(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int dos_eq(const char *a, const char *b)
{
    while (*a && dos_upper(*a) == dos_upper(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static char output[4096];
static unsigned pos;
static void dos_put(int c)
{
    assert(pos + 1 < sizeof output);
    output[pos++] = (char)c;
    output[pos] = 0;
}
static void dos_print(const char *s)
{
    while (*s)
        dos_put((u8)*s++);
}
static void dos_nl(void)
{
    dos_put('\n');
}
static void dos_line(const char *s)
{
    dos_print(s);
    dos_nl();
}
static void dos_attr_print(u8 a)
{
    assert(a & 1);
    dos_print("R ");
}
static void dos_bytes(uint64_t n)
{
    char b[32];
    snprintf(b, sizeof b, "%llu Bytes", (unsigned long long)n);
    dos_print(b);
}
static unsigned calls;
uint32_t RedeCdStat(rede_cd56 *r)
{
    calls++;
    if (!strcmp(r->path, "D:/") || !strcmp(r->path, "D:/DATA"))
    {
        r->attr = 17;
        r->size = 2048;
        return 0;
    }
    if (!strcmp(r->path, "D:/DATA/EMPTY.TXT"))
    {
        r->attr = 1;
        r->size = 0;
        return 0;
    }
    return REDE54_ERR;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    assert(!strcmp(r->path, "D:/DATA"));
    calls++;
    r->attr = 1;
    r->size = 5;
    r->result = r->offset < 2;
    if (r->result)
    {
        strcpy(r->name, r->offset ? "\xc3\xa4.TXT" : "ONE.EXE");
        r->offset++;
    }
    return 0;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    assert(0);
    return REDE54_ERR;
}
#include "../native/textui/cd.inc"
int main(void)
{
    char path[256], mask[256], display[256];
    assert(cd_command56("D:", "") && cd_active56);
    assert(cd_command56("CD", "DATA") && !strcmp(cd_cwd56, "D:/DATA"));
    assert(cd_command56("DIR", "*.TXT") && strstr(output, "\xe4.TXT") &&
           !strstr(output, "ONE.EXE"));
    assert(cd_glob56("?.TXT", "\xe6\x9d\xb1.txt") && !cd_glob56("?.TXT", "AB.TXT") &&
           cd_glob56("*.*", "README"));
    assert(cd_path56("\"D:\\DATA\\\xe4.txt\"", path, 0) && !strcmp(path, "D:/DATA/\xc3\xa4.txt"));
    assert(cd_path56("..\\*.TXT", path, mask) && !strcmp(path, "D:/") && !strcmp(mask, "*.TXT"));
    assert(!cd_path56("D:/DA*/FILE", path, mask));
    cd_display56(display, "D:/\xc3\xa4/\xe6\x9d\xb1");
    assert(!strcmp(display, "D:\\\xe4\\?"));
    unsigned old = calls;
    assert(cd_command56("DEL", "FILE.TXT") && calls == old && strstr(output, "read-only"));
    assert(cd_command56("TYPE", "EMPTY.TXT"));
    assert(!cd_command56("DIR", "C:\\"));
    assert(cd_command56("C:", "") && !cd_active56);
    assert(cd_command56("DIR", "D:/DATA"));
    puts("D: console path, wildcard, drive switching and read-only protection OK (API mock)");
}
