#define _GNU_SOURCE
#define REDE_SHELL54 1
#define REDE_NETWORK70 1
#define REDE_TEXTUI_MODULE 1
#define REDE_GUI_EXTERNAL 1
#define REDE_EDIT_EXTERNAL 1
#define REDE_DYNAMIC_CLIP 1
#define REDE_EMBEDDED_HELP 1
#include "../native/textui/textui.c"
#include "../../tests/share122_fatmock.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
/* Test guest pointers must fit in the real 32-bit filesystem ABI. */
static int deny_alloc143;
static unsigned char *clipboard;
static u32 clipboard_size;
void *GetProcessHeap(void)
{
    return (void *)1;
}
void *HeapAlloc(void *h, u32 flags, u32 n)
{
    (void)h;
    (void)flags;
    if (deny_alloc143)
        return 0;
    size_t bytes = (size_t)n + 16;
    unsigned char *p =
        mmap(0, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    if (p == MAP_FAILED)
        return 0;
    memcpy(p, &bytes, sizeof bytes);
    return p + 16;
}
int HeapFree(void *h, u32 flags, void *ptr)
{
    (void)h;
    (void)flags;
    size_t n;
    unsigned char *p = (unsigned char *)ptr - 16;
    memcpy(&n, p, sizeof n);
    return !munmap(p, n);
}
u32 RedeClipboardSize(void)
{
    return clipboard_size;
}
int RedeClipboardSet(const void *p, u32 n)
{
    unsigned char *q = n ? malloc(n) : 0;
    if (n && !q)
        return 0;
    if (n)
        memcpy(q, p, n);
    free(clipboard);
    clipboard = q;
    clipboard_size = n;
    return 1;
}
int RedeClipboardGet(void *p, u32 n)
{
    if (n != clipboard_size)
        return 0;
    if (n)
        memcpy(p, clipboard, n);
    return 1;
}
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
u32 RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdNext(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeNetCall(rede_net70 *r)
{
    (void)r;
    return 1;
}
#ifdef REDE_PRINT_TEST207
static unsigned print_calls207;
static char print_command207[APP70_IN];
#endif
u32 RedeAppCall(rede_app70 *r)
{
#ifdef REDE_PRINT_TEST207
    if(r->op==APP70_START && !strcmp(r->program,"SPOOLSV.EXE")) {
        print_calls207++;
        strcpy(print_command207,r->input);
        r->status=APP70_DONE; strcpy((char*)r->output,"Durably queued on Windows host: OK 1\n");r->length=(uint32_t)strlen((char*)r->output); return 0;
    }
#endif
    (void)r;
    return 1;
}
void *HeapReAlloc(void *h, u32 flags, void *old, u32 n)
{
    size_t bytes;
    memcpy(&bytes, (unsigned char *)old - 16, sizeof bytes);
    void *p = HeapAlloc(h, flags, n);
    if (p)
    {
        memcpy(p, old, bytes - 16 < n ? bytes - 16 : n);
        HeapFree(h, 0, old);
    }
    return p;
}
int edit_a_entry(rede_gui *), dbasec_entry(rede_gui *);
#ifdef REDE_PRINT_TEST207
int console207_entry(rede_gui *);
static int live[3];
#else
static int live[2];
#endif
static u32 tick144 = 100;
static unsigned chunks, log_opens, green_starts;
static int fail_open229;
u32 RedeGuiCall(rede_gui *r)
{
    int i;
    if (r->op == GUI_OPEN)
    {
        i = r->kind == GUI_DBASEC;
#ifdef REDE_PRINT_TEST207
        if(r->kind==GUI_CONSOLE)i=2;
#endif
        if (i==1 && fail_open229) {
            r->status=GUI_FAILED;r->field=GUI_ERR_MEMORY229;return 0;
        }
        if (i==1)
            log_opens++;
        assert(!live[i]);
        live[i] = 1;
        r->id = 100 + i;
    }
    else
        i = (int)r->id - 100;
    assert(i >= 0 && (unsigned)i < sizeof live/sizeof live[0] && live[i]);
#ifdef REDE_PRINT_TEST207
    r->kind = i==2 ? GUI_CONSOLE : i ? GUI_DBASEC : GUI_EDIT;
#else
    r->kind = i ? GUI_DBASEC : GUI_EDIT;
#endif
    r->tick = tick144;
    if (r->op == GUI_SOURCE_APPEND)
        chunks++;
#ifdef REDE_PRINT_TEST207
    int rc = (i==2 ? console207_entry : i ? dbasec_entry : edit_a_entry)(r);
#else
    int rc = (i ? dbasec_entry : edit_a_entry)(r);
#endif
    assert(!rc);
    if (r->op == GUI_SOURCE_APPEND && r->pressed)
    {
        int green = 0;
        for (unsigned j = 0; j < GUI_CELLS; j++)
        {
            assert((r->cells[j] >> 8) != 0x4f);
            if ((r->cells[j] >> 8) == 0x2f)
                green = 1;
        }
        assert(green);
        green_starts++;
    }
    if (r->status != GUI_LIVE)
        live[i] = 0;
    return 0;
}
static int token(int slot, const char *t, int attr)
{
    const u16 *f = gui_views[slot].cells;
    int n = length(t);
    for (int y = 1; y < H - 1; y++)
        for (int x = 0; x + n <= W; x++)
        {
            int k = 0;
            while (k < n && (f[y * W + x + k] & 255) == (u8)t[k] &&
                   (attr < 0 || (f[y * W + x + k] >> 8) == attr))
                k++;
            if (k == n)
                return 1;
        }
    return 0;
}
#include "../userland/dbasec/parser.h"
int main(int argc, char **argv)
{
    db_program p;
    const char *src = "// hi\r\nCLASS a OF FORM ENDCLASS\nclass b of a endclass";
    assert(db_parse(&p, (const unsigned char *)src, strlen(src)) && p.count == 2 &&
           p.classes[1].form && p.classes[1].parent == 0 && p.classes[0].line == 2);
    src = "CLASS a OF FORM ENDCLASS\nCLASS A OF FORM ENDCLASS";
    assert(!db_parse(&p, (const unsigned char *)src, strlen(src)) && p.error_line == 2);
    src = "/* comment\n";
    assert(!db_parse(&p, (const unsigned char *)src, strlen(src)) && p.error_line == 1);
    TWindow win;
    tv_rect rect;
    TWindowInit(&win, 4, 3, 20, 10, 0x1f);
    assert(TWindowChildBounds(&win, 1, 1, 5, 3, &rect) &&
           !TWindowChildBounds(&win, 1, 1, 100, 3, &rect));
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int edslot = gui_focus;
    unsigned n = 20000;
    char *data = malloc(n + 128);
    assert(data);
    memcpy(data, "/*", 2);
    memset(data + 2, 'a', n - 2);
    const char *tail = argc > 1 && !strcmp(argv[1], "error")
                           ? "*/\n// test\nCLASS form1 OF Missing ENDCLASS"
                           : "*/\nCLASS form1 OF FORM ENDCLASS\nCLASS form2 OF form1 ENDCLASS";
    strcpy(data + n, tail);
    n += strlen(tail);
    assert(RedeClipboardSet(data, n));
    gui_edit_action141(edslot, GUI_ED_PASTE);
    assert(token(edslot, "*", -1));
    assert(menu_longest144(&menus[0]) == 11);
    assert(menu_caption144("Save  Ctrl+S") == 4);
    assert(!strcmp(menu_shortcut144("Save  Ctrl+S"), "Ctrl+S"));
    if(argc>1 && !strcmp(argv[1],"load-error")) {
        fail_open229=1;key(0x3c,0,0);
        assert(s.modal==M_DBASE_RUN229 && gui_count==1 && gui_views[edslot].id);
        assert(!strcmp(gui_run_detail229(),"Not enough loader memory for DBASEC."));
        /* Render the actual modal: the old generic search/error branch must not take it. */
        u16 frame[GUI_CELLS]={0};s.dirty=1;textui_present(frame);
        const char *detail="Not enough loader memory for DBASEC.";
        for(unsigned j=0;detail[j];j++)assert((frame[(s.modaly+4)*W+s.modalx+3+j]&255)==(u8)detail[j]);
        key(0,13,0);assert(!s.modal);
        assert(clipboard_size==n && !memcmp(clipboard,data,n));
        fail_open229=0;
    }
    key(0x3c, 0, 0);
    assert(gui_count == 2 && gui_views[gui_focus].kind == GUI_DBASEC && chunks >= 3);
    int slot = gui_focus;
    assert(clipboard_size == n && !memcmp(clipboard, data, n));
    assert(token(slot, "Interpreter log - DBASEC", 0x2f));
    if (argc > 1 && !strcmp(argv[1],"error"))
    {
        assert(token(slot, "Syntax error at line 3:", 0x4f) &&
               token(slot, "Unknown parent class", 0x4f) && !token(slot, "form1", 0x1f));
    }
    else
    {
        assert(token(slot, "Parse successful.", 0x2f) && token(slot, "form1", 0x1f) &&
               token(slot, "form2", 0x1f));
    }
    gui_raise(edslot);
    assert(gui_focus == edslot && gui_count == 2);
    free(data);
    free(clipboard);
    puts("Stage144: F2 unsaved multi-chunk source, DBASEC parser, forms/log and menu metrics OK");
    return 0;
}
