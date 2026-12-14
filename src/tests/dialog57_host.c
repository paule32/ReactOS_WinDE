/* Exercise the actual PE shell UI code with mocked KERNEL32 services. */
#define REDE_SHELL54 1
#define REDE_TEXTUI_MODULE 1
#include "../native/textui/textui.c"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static int missing_c, missing_d, bad_list, bad_read, writes, transient_list;
static const char unicode_name[] = "\xe6\x9d\xb1\xe4\xba\xac.TXT";
static unsigned char table[72];
static const unsigned char *text_fixture;
static u32 text_fixture_size;
/* The ABI uses 32-bit pointers; this non-PIE host test restores high stack
 * bits for stack buffers only. PE32 production does not use this shim. */
static void *ptr32(u32 p, const void *near)
{
    uintptr_t a = (uintptr_t)near;
    u32 lo = (u32)a;
    if ((u32)(p - lo) < 0x100000u || (u32)(lo - p) < 0x100000u)
        return (void *)((a & ~(uintptr_t)0xffffffffu) | p);
    return (void *)(uintptr_t)p;
}
u32 RedeFsCall(rede_request54 *r)
{
    r->writable = 1;
    r->capacity = 131072;
    r->spc = 1;
    if (missing_c)
        return REDE54_ERR;
    if (r->op == R54_MOUNT)
        return 0;
    if (r->op == R54_LIST || r->op == R54_LIST130)
    {
        rede_dirent54 *e = ptr32(r->buffer, r);
        memset(e, 0, r->op == R54_LIST130 ? sizeof(rede_dirent130) : sizeof *e);
        memcpy(e->name, "LOCAL   TXT", 11);
        e->attr = 32;
        r->result = 1;
        return 0;
    }
    writes++;
    return REDE54_ERR;
}
u32 RedeReadFile(rede_request54 *r)
{
    return RedeFsCall(r);
}
u32 RedeWriteFile(rede_request54 *r)
{
    return RedeFsCall(r);
}
u32 RedePresent(const uint16_t *p, int c)
{
    (void)p;
    (void)c;
    return 0;
}
u32 RedeGetDate(void)
{
    return 0;
}
u32 RedeBeep(void)
{
    return 0;
}
u32 RedeCdStat(rede_cd56 *r)
{
    if (missing_d)
        return REDE54_ERR;
    r->attr = 17;
    if (!strcmp(r->path, "D:/") || !strcmp(r->path, "D:/DATA"))
        return 0;
    r->attr = 1;
    if (!strcmp(r->path, "D:/DATA/\xe6\x9d\xb1\xe4\xba\xac.TXT"))
    {
        r->size = text_fixture ? text_fixture_size : 5;
        return 0;
    }
    if (!strcmp(r->path, "D:/DATA/TABLE.DBF"))
    {
        r->size = sizeof table;
        return 0;
    }
    return REDE54_ERR;
}
u32 RedeCdNext(rede_cd56 *r)
{
    if (transient_list)
    {
        transient_list--;
        return REDE54_ERR;
    }
    if (bad_list)
        return REDE54_ERR;
    r->result = 0;
    if (!strcmp(r->path, "D:/") && r->offset == 0)
    {
        r->attr = 17;
        strcpy(r->name, "DATA");
        r->result = 1;
    }
    else if (!strcmp(r->path, "D:/DATA") && r->offset < 2)
    {
        r->attr = 1;
        strcpy(r->name, r->offset ? "TABLE.DBF" : unicode_name);
        r->result = 1;
    }
    if (r->result)
        r->offset++;
    return 0;
}
u32 RedeCdRead(rede_cd56 *r)
{
    if (bad_read)
        return REDE54_ERR;
    const unsigned char *p;
    u32 size;
    if (strstr(r->path, "TABLE.DBF"))
    {
        p = table;
        size = sizeof table;
    }
    else
    {
        p = text_fixture ? text_fixture : (const unsigned char *)"Hello";
        size = text_fixture ? text_fixture_size : 5;
    }
    assert(r->offset <= size && r->length <= size - r->offset);
    memcpy(ptr32(r->buffer, r), p + r->offset, r->length);
    r->result = r->length;
    return 0;
}
int main(void)
{
    table[0] = 3;
    table[4] = 1;
    table[8] = 65;
    table[10] = 6;
    memcpy(table + 32, "NAME", 4);
    table[43] = 'C';
    table[48] = 5;
    table[64] = 13;
    memcpy(table + 65, " ALICE", 6);
    table[71] = 26;
    textui_init();
    of_show();
    assert(!of_cd && of.count[1] == 1 && !strcmp(of.names[1][0], "LOCAL.TXT"));
    of_draw();
    assert((s.frame[3 * W + 59] & 255) == 'C' && (s.frame[3 * W + 65] & 255) == 'D');
    of_mouse(65, 3, 1, 1, 0);
    assert(of_cd && of.count[0] == 1 && !of.count[1]);
    of_mouse(8, 7, 1, 1, 0);
    assert(!strcmp(of_cd_path, "D:/DATA") && of.count[0] == 1 && of.count[1] == 2);
    of_mouse(41, 7, 1, 1, 0);
    assert(of_selected && !strcmp(of.input, "??.TXT"));
    bad_read = 1;
    of_accept();
    assert(of.open && strstr(of.msg, "read error"));
    bad_read = 0;
    of_accept();
    assert(!of.open && ed->len == 5 && !memcmp(ed->doc, "Hello", 5));
    of_show();
    of_mouse(65, 3, 1, 1, 0);
    of_mouse(8, 7, 1, 1, 0);
    of_mouse(41, 8, 1, 1, 0);
    of_accept();
    assert(db.open && db_cd && db.readonly && db.count == 1 && !memcmp(db.data + 1, "ALICE", 5));
    db_key(0, 'X');
    assert(!db.dirty);
    db_append();
    assert(strstr(db.msg, "read-only") && !writes);
    db_key(0, 27);
    of_save_show();
    strcpy(of.input, "TEST.DBF");
    of_mouse(65, 3, 1, 1, 0);
    of_save_accept(0);
    assert(of.open && strstr(of.msg, "read-only"));
    of_create_folder();
    assert(of.open && strstr(of.msg, "read-only") && !writes);
    of_mouse(59, 3, 1, 1, 0);
    assert(!of_cd && !strcmp(of.input, "TEST.DBF") && of.count[1] == 1);
    missing_d = 1;
    of_mouse(65, 3, 1, 1, 0);
    assert(of.open && strstr(of.msg, "unavailable") && !of.count[1]);
    missing_d = 0;
    bad_list = 1;
    of_mouse(65, 3, 1, 1, 0);
    assert(strstr(of.msg, "Directory read error"));
    bad_list = 0;
    of_key(0x3f, 0);
    assert(!of.msg && of.count[0] == 1);
    transient_list = 1;
    of_key(0x3f, 0);
    assert(!of.msg && of.count[0] == 1);
    missing_c = 1;
    of_mouse(59, 3, 1, 1, 0);
    assert(strstr(of.msg, "C: Drive unavailable") && !of.count[1]);
    missing_c = 0;
    of_mouse(59, 3, 1, 1, 0);
    assert(!of.msg && of.count[1] == 1);
    for (int i = 0; i < 50; i++)
    {
        of_switch(1);
        assert(!of.msg && of.count[0] == 1);
        of.sel[0] = 0;
        of_pick(0);
        assert(!of.msg && of.count[1] == 2);
        of.sel[0] = 0;
        of_pick(0);
        assert(!of.msg && of.count[0] == 1);
        of_switch(0);
        assert(!of.msg && of.count[1] == 1);
    }
    of.focus = 7;
    of_key(0, 9);
    assert(of.focus == 8);
    of_key(0, 13);
    assert(of_cd);
    puts(
        "Dialog57: drive selection, Unicode selection, TXT, read-only DBF, save guards and error recovery OK (mock KERNEL32)");
    return 0;
}
