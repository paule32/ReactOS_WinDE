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
u32 RedeAppCall(rede_app70 *r)
{
    (void)r;
    return 1;
}
int edit_a_entry(rede_gui *), edit_b_entry(rede_gui *);
static int live[2];
static u32 tick143 = 100;
u32 RedeGuiCall(rede_gui *r)
{
    int i;
    if (r->op == GUI_OPEN)
    {
        for (i = 0; i < 2 && live[i]; i++)
        {
        }
        assert(i < 2);
        live[i] = 1;
        r->id = 100 + i;
    }
    else
        i = (int)r->id - 100;
    assert(i >= 0 && i < 2 && live[i]);
    r->kind = GUI_EDIT;
    r->tick = tick143;
    int rc = (i ? edit_b_entry : edit_a_entry)(r);
    assert(!rc);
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
int main(void)
{
    mock_init122();
    int n = 1100000;
    char *data = malloc(n + 32), *readback = malloc(n + 32);
    assert(data && readback);
    for (int i = 0; i < n; i++)
        data[i] = i % 55 == 54 ? '\n' : 'a';
    memcpy(data + n - 20, "\nFUNCTION ENDNEEDLE\n", 20);
    assert(mock_binary122("LARGE   PRG", data, n));
    textui_init();
    assert(edit_items[0].action == A_UNDO143 && edit_items[1].action == A_REDO143 &&
           !edit_items[2].action);
    for (int i = 0; i < NTABS; i++)
        assert(strcmp(menus[i].title, "Search"));
    assert(gui_launch(GUI_EDIT, 'C', 0, "LARGE   PRG"));
    int a = gui_focus;
    assert(!enabled(A_UNDO143));
    gui_begin(a, GUI_FIND);
    strcpy(gui_request.path, "ENDNEEDLE");
    gui_finish(a);
    assert(gui_request.search_result == 1 && token(a, "FUNCTION", 0x16) &&
           token(a, "ENDNEEDLE", 0x70));
    gui_key(0, 'X');
    assert(enabled(A_UNDO143));
    key(0, 26, 0);
    assert(enabled(A_REDO143) && token(a, "ENDNEEDLE", 0x70));
    key(0, 25, 0);
    assert(token(a, "X", 0x1e));
    key(0, 26, 0);
    assert(!token(a, "LARGE.PRG*", -1));
    /* Saving a reverted document is a no-op, then copy entire large file. */
    assert(gui_save142(a, GUI_SAVE, 0, 0, 0, 0) == 0);
    gui_edit_action141(a, GUI_ED_ALL);
    gui_edit_action141(a, GUI_ED_COPY);
    assert(clipboard_size == (u32)n && !memcmp(clipboard, data, n));
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int b = gui_focus;
    assert(a != b && enabled(A_PASTE));
    gui_edit_action141(b, GUI_ED_PASTE);
    assert(enabled(A_UNDO143));
    assert(gui_save142(b, GUI_SAVE_AS, 'C', 0, "COPY    PRG", 0) == 1);
    assert(mock_read122("COPY    PRG", readback, n + 32) == n && !memcmp(readback, data, n));
    key(0, 26, 0);
    assert(enabled(A_REDO143));
    key(0, 25, 0);
    assert(gui_save142(b, GUI_SAVE, 0, 0, 0, 0) == 0);
    /* Direct edits must affect only the targeted document. */
    gui_raise(a);
    gui_edit_action141(a, GUI_ED_ALL);
    gui_key(0, 'Q');
    key(0, 26, 0);
    assert(gui_save142(a, GUI_SAVE, 0, 0, 0, 0) == 0);
    assert(mock_read122("LARGE   PRG", readback, n + 32) == n && !memcmp(readback, data, n));
    deny_alloc143 = 1;
    gui_raise(b);
    gui_edit_action141(b, GUI_ED_ALL);
    gui_edit_action141(b, GUI_ED_PASTE);
    assert(gui_views[b].editor_flags & GUI_EDIT_MODAL);
    deny_alloc143 = 0;
    gui_key(0, 13);
    assert(!(gui_views[b].editor_flags & GUI_EDIT_MODAL));
    assert(gui_save142(b, GUI_SAVE, 0, 0, 0, 0) == 0);
    free(data);
    free(readback);
    free(clipboard);
    puts(
        "Stage143: actual EDIT.EXE entry, >1 MiB FAT open/search/copy/paste/Save As, targeted undo/redo and OOM modal OK");
    return 0;
}
