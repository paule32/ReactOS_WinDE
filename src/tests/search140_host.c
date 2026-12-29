/* Exercise production shell and separate child translation units through a
 * value-copy GUI transport, using the real FAT32 driver on a RAM disk. */
#define REDE_SHELL54 1
#define REDE_NETWORK70 1
#define REDE_TEXTUI_MODULE 1
#define REDE_GUI_EXTERNAL 1
#define REDE_EMBEDDED_HELP 1
#include "../native/textui/textui.c"
#include "../../tests/share122_fatmock.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int table_a_entry(rede_gui *);
int table_b_entry(rede_gui *);
int console_entry(rede_gui *);
int console_b_entry(rede_gui *);
int designer_entry(rede_gui *);
static int ticks, net_active, console_opened;
static u32 last_kind;
static struct
{
    u32 id, kind;
    char path[256];
    int (*entry)(rede_gui *);
} slots[5];
u32 RedePresent(const uint16_t *p, int c)
{
    (void)p;
    (void)c;
    return 0;
}
u32 RedeGetDate(void)
{
    return 0x5d83;
}
u32 RedeBeep(void)
{
    return 0;
}
void *GetProcessHeap(void)
{
    return 0;
}
void *HeapAlloc(void *heap, u32 flags, u32 size)
{
    (void)heap;
    return flags == HEAP_ZERO_MEMORY ? calloc(1, size) : malloc(size);
}
void *HeapReAlloc(void *heap, u32 flags, void *memory, u32 size)
{
    (void)heap;
    assert(!flags);
    return realloc(memory, size);
}
int HeapFree(void *heap, u32 flags, void *memory)
{
    (void)heap;
    assert(!flags);
    free(memory);
    return 1;
}
static const struct {
    const char *name, *contents;
    u32 attr;
} cd_items[] = {
    {"one.TXT", "disc-first\r\n", 1},
    {"two.txt", "disc-next", 1},
    {"CDTABLE.DBF", "", 1},
    {"FOLDER.TXT", "", 16},
};
static const char *cd_test_contents(const char *path)
{
    const char prefix[] = "D:/DBASE/";
    if (strncmp(path, prefix, sizeof prefix - 1))
        return 0;
    for (unsigned i = 0; i < sizeof cd_items / sizeof *cd_items; i++)
        if (!(cd_items[i].attr & 16) && !strcmp(path + sizeof prefix - 1, cd_items[i].name))
            return cd_items[i].contents;
    return 0;
}
u32 RedeCdStat(rede_cd56 *r)
{
    if (!strcmp(r->path, "D:/") || !strcmp(r->path, "D:/DBASE") ||
        !strcmp(r->path, "D:/DBASE/FOLDER.TXT") ||
        !strcmp(r->path, "D:/DBASE/FOLDER.TXT/DATEN.TXT"))
    {
        r->attr = 16;
        return 0;
    }
    const char *contents = cd_test_contents(r->path);
    if (!contents)
        return REDE54_ERR;
    r->attr = 1;
    r->size = (u32)strlen(contents);
    r->result = ((2026u - 1980u) << 25) | (12u << 21) | (29u << 16) | (15u << 11);
    return 0;
}
u32 RedeCdNext(rede_cd56 *r)
{
    if (!strcmp(r->path, "D:/DBASE/FOLDER.TXT/DATEN.TXT"))
    {
        r->result = 0;
        return 0;
    }
    if (!strcmp(r->path, "D:/DBASE/FOLDER.TXT"))
    {
        r->result = r->offset < 2;
        if (r->result)
        {
            int directory = r->offset++ != 0;
            strcpy(r->name, directory ? "DATEN.TXT" : "nested.TXT");
            r->attr = directory ? 16 : 1;
            r->size = 0;
        }
        return 0;
    }
    if (strcmp(r->path, "D:/DBASE"))
        return REDE54_ERR;
    r->result = r->offset < sizeof cd_items / sizeof *cd_items;
    if (r->result)
    {
        unsigned i = r->offset++;
        strcpy(r->name, cd_items[i].name);
        r->attr = cd_items[i].attr;
        r->size = (u32)strlen(cd_items[i].contents);
    }
    return 0;
}
u32 RedeCdRead(rede_cd56 *r)
{
    const char *contents = cd_test_contents(r->path);
    if (!contents || (size_t)r->offset + r->length > strlen(contents))
        return REDE54_ERR;
    memcpy((void *)(uintptr_t)r->buffer, contents + r->offset, r->length);
    r->result = r->length;
    return 0;
}
u32 RedeNetCall(rede_net70 *r)
{
    (void)r;
    return 1;
}
u32 RedeAppCall(rede_app70 *r)
{
    r->length = 0;
    if (r->op == APP70_START)
    {
        assert(!strcmp(r->program, "PING.EXE"));
        net_active = 1;
        r->status = APP70_RUNNING;
    }
    else if (r->op == APP70_STEP)
    {
        assert(net_active);
        ticks++;
        net_active = 0;
        r->status = APP70_DONE;
        memcpy(r->output, "Ping complete.\n", 15);
        r->length = 15;
    }
    else if (r->op == APP70_STOP)
    {
        net_active = 0;
        r->status = APP70_DONE;
    }
    else
        assert(0);
    return 0;
}
u32 RedeGuiCall(rede_gui *r)
{
    assert(r->version == GUI_ABI && sizeof(*r) <= GUI_STACK_REQUEST);
    int i = -1;
    rede_gui copy = *r;
    if (r->op == GUI_OPEN)
    {
        last_kind = r->kind;
        i = r->kind == GUI_CONSOLE ? (console_opened++ ? 4 : 0)
            : r->kind == GUI_DESIGN ? 1
            : !r->path[0] || !strcmp(r->path, "FIRST   DBF") ? 2 : 3;
        assert(r->kind == GUI_CONSOLE || r->kind == GUI_DESIGN || r->kind == GUI_TABLE);
        if (slots[i].id)
        {
            copy.op = GUI_REFRESH;
        }
        else
        {
            slots[i].id = (u32)i + 100;
            slots[i].kind = r->kind;
            slots[i].entry = i == 0   ? console_entry
                             : i == 1 ? designer_entry
                             : i == 2 ? table_a_entry
                             : i == 3 ? table_b_entry
                                      : console_b_entry;
            strcpy(slots[i].path, r->path);
        }
        copy.id = slots[i].id;
    }
    else
        for (int j = 0; j < 5; j++)
            if (slots[j].id && slots[j].id == r->id)
                i = j;
    if (i < 0)
    {
        r->status = GUI_FAILED;
        return 0;
    }
    copy.kind = slots[i].kind;
    assert(slots[i].entry(&copy) == 0);
    if (copy.kind == GUI_TABLE && !slots[i].path[0] && copy.path[0] &&
        (copy.op == GUI_KEY || copy.op == GUI_MOUSE))
        strcpy(slots[i].path, copy.path);
    *r = copy;
    if (r->status != GUI_LIVE)
        slots[i].id = 0;
    return 0;
}
static void click(int x, int y)
{
    mouse(x * 8 - s.mx, y * 16 - s.my, 0, 0);
    mouse(0, 0, 1, 0);
    mouse(0, 0, 0, 0);
}
static void type(const char *t)
{
    while (*t)
        key(0, (u8)*t++, 0);
}
static int contains(const u16 *frame, const char *t)
{
    int n = length(t);
    for (int y = 0; y < H; y++)
        for (int x = 0; x + n <= W; x++)
        {
            int k = 0;
            while (k < n && (frame[y * W + x + k] & 255) == (u8)t[k])
                k++;
            if (k == n)
                return 1;
        }
    return 0;
}
static void select_search(void)
{
    click(11, 0);
    assert(s.menu == 1);
    int row = 0;
    while (row < menus[1].count && menus[1].items[row].action != A_SEARCH140)
        row++;
    assert(row < menus[1].count);
    click(13, row + 2);
    assert(search140.open && search140.focus);
}
static void set_term(const char *t)
{
    assert(length(t) < 128);
    strcpy(search140.term, t);
    search140.pos = length(t);
    search140.focus = 1;
}
static void modal_ok(void)
{
    assert(s.modal);
    click(s.modalx + 20, s.modaly + 7);
    assert(!s.modal);
}
static void make_dbf(const char *path, int rows, const char *needle, int at)
{
    u8 b[97 + 70 * 17 + 1] = {0};
    assert(rows <= 70);
    b[0] = 3;
    for (int i = 0; i < 4; i++)
        b[4 + i] = (u8)((u32)rows >> (8 * i));
    b[8] = 97;
    b[10] = 17;
    memcpy(b + 32, "NAME", 4);
    b[43] = 'C';
    b[48] = 8;
    memcpy(b + 64, "CITY", 4);
    b[75] = 'C';
    b[80] = 8;
    b[96] = 13;
    for (int i = 0; i < rows; i++)
    {
        u8 *p = b + 97 + i * 17;
        memset(p, ' ', 17);
        memcpy(p + 1, "OTHER", 5);
        memcpy(p + 9, "BERLIN", 6);
        if (i == 1)
        {
            p[0] = '*';
            memcpy(p + 9, needle, length(needle));
        }
        if (i == at)
            memcpy(p + 9, needle, length(needle));
    }
    b[97 + rows * 17] = 26;
    assert(mock_binary122(path, b, 98 + rows * 17));
}
int main(void)
{
    mock_init122();
    assert(mock_mkdir122("TEMP       "));
    make_dbf("FIRST   DBF", 70, "WEIMAR", 55);
    make_dbf("SECOND  DBF", 4, "ERFURT", 3);
    textui_init();
    /* Menu layout and real child launch; submenu keyboard and mouse. */
    click(1, 0);
    render();
    assert(contains(s.frame, "DOS-Prompt"));
    assert(contains(s.frame, "Display Settings"));
    assert(menu_width144(&menus[NETWORK_TAB121])==23);
    assert((s.frame[8 * W + 1] & 255) == 196);
    click(4, 9);render();assert(s.network_menu121==2 && contains(s.frame,"80 x 25 Display") && contains(s.frame,"80 x 50 Display"));
    assert(contains(s.frame,"80 x 60 Display") && contains(s.frame,"132 x 60 Display"));
    assert(enabled(A_DISPLAY13225_213)&&enabled(A_DISPLAY13260_213));
    click(NETWORK_X121+2, SUB_Y211+1+4);assert(W==132 && H==25);
    action(A_DISPLAY13243_213);assert(W==132&&H==43);
    action(A_DISPLAY13250_213);assert(W==132&&H==50);
    action(A_DISPLAY13260_213);assert(W==132&&H==60);
    action(A_DISPLAY60_212);assert(W==80&&H==60);
    action(A_DISPLAY25_211);assert(W==80&&H==25);
    click(1,0);click(4, 10);
    assert(last_kind == GUI_CONSOLE && gui_focus >= 0);
    int console = gui_focus;
    assert(contains(gui_views[console].cells, "DOS Prompt"));
    type("cd TEMP");
    key(0, 13, 0);
    assert(!strcmp(dos.cwd, "TEMP       "));
    type("ping 127.0.0.1");
    key(0, 13, 0);
    assert(gui_views[console].busy);
    u32 tick[4] = {3, 0, 0, 0};
    textui_event(tick);
    assert(ticks == 1 && !gui_views[console].busy);
    assert(contains(gui_views[console].cells, "Ping complete."));
    type("exit");
    key(0, 13, 0);
    assert(!gui_views[console].id && !strcmp(dos.cwd, "TEMP       "));
    click(4, 0);
    click(8, 2);
    render();
    assert(s.new_menu140 && contains(s.frame, "Table Designer"));
    click(menus[0].x - 1 + menu_width144(&menus[0]) + 2, 2);
    assert(last_kind == GUI_DESIGN && gui_focus >= 0);
    assert(contains(gui_views[gui_focus].cells, "Tabellen Designer"));
    /* Close the designer with its own process callback. */
    gui_begin(gui_focus, GUI_CLOSE);
    gui_finish(gui_focus);
    assert(gui_focus == NONE);
    click(4, 0);
    key(0x4d, 0, 0);
    key(0x50, 0, 0);
    key(0, 13, 0);
    assert(s.count == 1 && ed->open);
    type("alpha ");
    key(0, 0xe4, 0);
    type("pfel omega");
    int first = s.active;
    assert(ed->len == 18);
    select_search();
    assert(!search140.id);
    type("apfel");
    key(0, 13, 0);
    assert(s.modal == M_SEARCH_TEXT);
    render();
    assert((s.frame[(s.modaly + 3) * W + s.modalx + 3] >> 8) == 0x4e);
    int oldlen = ed->len;
    key(0, 'X', 0);
    assert(ed->len == oldlen && s.modal);
    int oldx = s.modalx, oldy = s.modaly;
    mouse((oldx + 5) * 8 - s.mx, oldy * 16 - s.my, 0, 0);
    mouse(0, 0, 1, 0);
    mouse(3 * 8, 2 * 16, 1, 0);
    mouse(0, 0, 0, 0);
    assert(s.modalx == oldx + 3 && s.modaly == oldy + 2);
    modal_ok();
    assert(search140.open);
    set_term("\xe4pfel");
    key(0, 13, 0);
    assert(!s.modal && ed->anchor == 6 && ed->pos == 12 && search140.open && !search140.focus);
    /* Modeless: another editor can be created while search remains open. */
    key(0, 14, 0);
    assert(s.count == 2 && s.active != first && search140.open);
    type("different");
    set_term("omega");
    search_run140();
    assert(s.active == first && ed->pos == 18);
    /* The DOS Prompt starts the separate table editor in chooser or file mode. */
    assert(gui_launch(GUI_CONSOLE, 'C', 0, ""));
    console = gui_focus;
    type("D:");
    key(0, 13, 0);
    type("cd DBASE");
    key(0, 13, 0);
    assert(!strcmp(cd_cwd56, "D:/DBASE"));
    type("FOR /F %A IN (*.TXT) DO ECHO %A");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "disc-first"));
    assert(contains(gui_views[console].cells, "disc-next"));
    type("FOR /R %A IN (*.TXT) DO ECHO %A");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "D:\\DBASE\\FOLDER.TXT\\nested.TXT"));
    type("FOR /D %A IN (D:\\DBASE\\*.TXT) DO ECHO dir=[%A]");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "dir=[D:\\DBASE\\FOLDER.TXT]"));
    assert(!contains(gui_views[console].cells, "dir=[D:\\DBASE\\one.TXT]"));
    type("FOR /D /R D:\\DBASE %A IN (*.TXT) DO ECHO tree=[%A]");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "tree=[D:\\DBASE\\FOLDER.TXT]"));
    assert(contains(gui_views[console].cells, "tree=[D:\\DBASE\\FOLDER.TXT\\DATEN.TXT]"));
    assert(!contains(gui_views[console].cells, "tree=[D:\\DBASE\\FOLDER.TXT\\nested.TXT]"));
    type("FOR %A IN (.\\FOLDER.TXT\\nested.TXT) DO ECHO path=[%~dpA] name=[%~nxA]");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "path=[D:\\DBASE\\FOLDER.TXT\\] name=[nested.TXT]"));
    type("C:");
    key(0, 13, 0);
    type("FOR %A IN (d:one.TXT) DO ECHO full=[%~fA]");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "full=[D:\\DBASE\\one.TXT]"));
    type("FOR %A IN (D:one.TXT C:\\FIRST.DBF) DO ECHO meta=[%~zA] [%~tA] [%~aA]");
    key(0, 13, 0);
    assert(contains(gui_views[console].cells, "meta=[12] [2026-12-29 15:00:00] [-r---]"));
    assert(contains(gui_views[console].cells, "meta=[1288]"));
    type("D:");
    key(0, 13, 0);
    type("tbledit.exe");
    key(0, 13, 0);
    int a = gui_focus;
    assert(a != console && gui_views[a].kind == GUI_TABLE);
    assert(contains(gui_views[a].cells, "Open DBF table"));
    assert(contains(gui_views[a].cells, "CDTABLE.DBF"));
    assert(!contains(gui_views[a].cells, "one.TXT"));
    click(59, 3);
    click(20, 4);
    type("C:\\FIRST.DBF");
    key(0, 13, 0);
    assert(contains(gui_views[a].cells, "1 / 70"));
    assert(gui_views[a].drive == 'C' && !strcmp(gui_views[a].path, "FIRST   DBF"));
    gui_raise(console);
    type("D:\\DBASE\\TUI\\TBLEDIT.EXE C:\\SECOND.DBF");
    key(0, 13, 0);
    int b = gui_focus;
    assert(b != a && b != console && gui_views[b].kind == GUI_TABLE);
    assert(contains(gui_views[b].cells, "1 / 4"));
    gui_raise(console);
    type("C:");
    key(0, 13, 0);
    type("exit");
    key(0, 13, 0);
    assert(!gui_views[console].id);
    /* Multiple table processes, field selector and actual bounded FAT reads. */
    gui_raise(b);
    select_search();
    assert(search140.id == gui_views[b].id && search140.nfields == 2 &&
           !strcmp(search140.fields[1], "CITY"));
    click(search140.x + 20, search140.y + 4);
    assert(search140.drop);
    click(search140.x + 20, search140.y + 6);
    assert(search140.field == 1 && !search140.drop);
    set_term("ERFURT");
    key(0, 13, 0);
    assert(!s.modal && gui_focus == b && contains(gui_views[b].cells, "4 / 4"));
    assert(contains(gui_views[a].cells, "1 / 70"));
    gui_raise(a);
    select_search();
    assert(search140.id == gui_views[a].id);
    search140.field = 1;
    set_term("WEIMAR");
    key(0, 13, 0);
    assert(search140.pending && !s.modal);
    textui_event(tick);
    assert(!search140.pending && !s.modal && gui_focus == a &&
           contains(gui_views[a].cells, "56 / 70"));
    set_term("UNKNOWN");
    search_run140();
    assert(search140.pending);
    textui_event(tick);
    assert(search140.pending);
    textui_event(tick);
    assert(s.modal == M_SEARCH_RECORD);
    modal_ok();
    set_term("UNKNOWN");
    search_run140();
    assert(search140.pending);
    key(0, 27, 0);
    assert(!search140.pending && !search140.open);
    textui_event(tick);
    assert(!s.modal);
    /* Wrong field must not match, deleted record must not be returned. */
    gui_raise(b);
    select_search();
    search140.field = 0;
    set_term("ERFURT");
    search_run140();
    assert(s.modal == M_SEARCH_RECORD);
    modal_ok();
    search_close140();
    gui_raise(a);
    select_search();
    search140.field = 1;
    set_term("WEIMAR");
    mock_fail_next122(R54_READ);
    search_run140();
    assert(s.modal == M_SEARCH_IO);
    modal_ok();
    printf(
        "Stage140: menus, separate console/designer, UTF-8 search, modal drag, modeless target, DBF fields, 32-row chunks, cancel, I/O error OK\n");
    return 0;
}
