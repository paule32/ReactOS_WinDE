/* Exercise the real SHELL32, EDIT, TVISION and DBASEC cell surfaces together. */
#define main stage144_main
#include "dbasec144_host.c"
#undef main
static u16 at(int slot, int x, int y)
{
    return gui_views[slot].cells[y * W + x];
}
static tv_rect log_rect(int slot)
{
    for (int y = 1; y < H - 1; y++)
        for (int x = 0; x < W; x++)
            if (at(slot, x, y) == 0x2fda)
            {
                int w = 1, h = 1;
                while (x + w < W && at(slot, x + w, y) != 0x2fbf)
                    w++;
                while (y + h < H - 1 && at(slot, x, y + h) != 0x2fc0)
                    h++;
                assert(x + w < W && y + h < H - 1 && at(slot, x + w, y + h) == 0x2fd9);
                return (tv_rect){x, y, w + 1, h + 1};
            }
    assert(0);
    return (tv_rect){0, 0, 0, 0};
}
static void replace_text(int slot, const char *s)
{
    gui_raise(slot);
    gui_edit_action141(slot, GUI_ED_ALL);
    assert(RedeClipboardSet(s, strlen(s)));
    gui_edit_action141(slot, GUI_ED_PASTE);
}
static void click(int x, int y)
{
    assert(gui_mouse(x, y, 1, 1, 0, 0));
    gui_mouse(x, y, 0, 0, 0, 0);
}
static void drag_to(int x, int y, int xx, int yy)
{
    assert(gui_mouse(x, y, 1, 1, 0, 0));
    assert(gui_capture == gui_focus);
    assert(gui_mouse(xx, yy, 0, 1, 0, 0));
    assert(gui_mouse(xx, yy, 0, 0, 0, 0));
    assert(gui_capture == NONE);
}
static void same_rect(tv_rect a, tv_rect b)
{
    assert(a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h);
}
int main(void)
{
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int ed = gui_focus;
    char source_text[4096];
    size_t n = 0;
    for (int i = 1; i <= 24; i++)
        n += (size_t)snprintf(
            source_text + n, sizeof source_text - n,
            "CLASS C%02d_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ OF TObject ENDCLASS\n",
            i);
    assert(n < sizeof source_text);
    replace_text(ed, source_text);
    key(0x3c, 0, 0);
    int log = gui_focus;
    u32 log_id = gui_views[log].id;
    assert(gui_count == 2 && log_opens == 1 && green_starts == 1 &&
           token(log, "Parse successful.", 0x2f));
    tv_rect old = log_rect(log);
    assert(old.x + old.w < 80 && old.y + old.h < 24 &&
           at(log, old.x + old.w, old.y + 1) == GUI_SHADOW &&
           at(log, old.x + 1, old.y + old.h) == GUI_SHADOW);
    drag_to(old.x + 5, old.y, 8, 3);
    tv_rect b = log_rect(log);
    assert(b.x == 3 && b.y == 3);
    drag_to(b.x + b.w - 1, b.y + b.h - 1, b.x + 35, b.y + 7);
    b = log_rect(log);
    assert(b.w == 36 && b.h == 8);
    int right = b.x + b.w - 1, bottom = b.y + b.h - 1;
    assert(at(log, right + 1, b.y + 1) == GUI_SHADOW &&
           at(log, b.x + 1, bottom + 1) == GUI_SHADOW && !gui_hit(log, right + 1, b.y + 1));
    assert(at(log, right, b.y + 1) == 0x2f18 && at(log, right, bottom - 1) == 0x2f19 &&
           at(log, b.x + 1, bottom) == 0x2f1b && at(log, right - 1, bottom) == 0x2f1a &&
           at(log, right, bottom) == 0x2fd9);
    click(right, bottom - 1);
    assert(!token(log, "Parse successful.", 0x2f) && token(log, "Line 1: C01_", 0x2f));
    click(right, b.y + 1);
    assert(token(log, "Parse successful.", 0x2f));
    assert(gui_mouse(b.x + 3, b.y + 2, 0, 0, -2, 0));
    assert(token(log, "Line 2: C02_", 0x2f));
    /* Return to origin and drag vertical thumb all the way to the end. */
    assert(gui_mouse(b.x + 3, b.y + 2, 0, 0, 127, 0));
    drag_to(right, b.y + 2, right, bottom - 2);
    assert(token(log, "Line 24: C24_", 0x2f));
    /* Horizontal arrows and thumb reach the unwrapped last columns. */
    click(right - 1, bottom);
    assert(token(log, "ine 24: C24_", 0x2f) && !token(log, "Line 24: C24_", 0x2f));
    click(b.x + 1, bottom);
    assert(token(log, "Line 24: C24_", 0x2f));
    drag_to(b.x + 2, bottom, right - 2, bottom);
    assert(token(log, "XYZ - class", 0x2f));
    /* Rerun while log focused, no extra process, reset scroll and retain geometry. */
    key(0x3c, 0, 0);
    assert(gui_count == 2 && gui_focus == log && gui_views[log].id == log_id && log_opens == 1 &&
           green_starts == 2);
    same_rect(b, log_rect(log));
    assert(token(log, "Parse successful.", 0x2f));
    replace_text(ed, "CLASS broken OF Missing ENDCLASS");
    key(0x3c, 0, 0);
    assert(gui_focus == log && log_opens == 1 && green_starts == 3 &&
           token(log, "Syntax error at line 1:", 0x4f) && token(log, "Unknown parent class", 0x4f));
    assert(at(log, b.x + 1, b.y + 3) == 0x4f20);
    same_rect(b, log_rect(log));
    /* Error is red again when the same bad source is run, but new transfer begins green. */
    key(0x3c, 0, 0);
    assert(green_starts == 4 && token(log, "Unknown parent class", 0x4f) && log_opens == 1);
    replace_text(ed, "CLASS fixed OF FORM ENDCLASS");
    key(0x3c, 0, 0);
    assert(green_starts == 5 && token(log, "Parse successful.", 0x2f) &&
           !token(log, "Unknown parent class", -1) && token(log, "fixed", 0x1f));
    same_rect(b, log_rect(log));
    /* Close log while form survives, then run again, reusing DBASEC. */
    click(b.x + 2, b.y);
    assert(gui_count == 2 && !token(log, "Interpreter log", 0x2f));
    key(0x3c, 0, 0);
    assert(log_opens == 1 && green_starts == 6 && gui_focus == log);
    same_rect(b, log_rect(log));
    /* Without an editor F2 can still raise the last log, without parsing. */
    gui_begin(ed, GUI_CLOSE);
    gui_finish(ed);
    gui_raise(ed);
    gui_key(0, 'y');
    assert(gui_count == 1);
    key(0x3c, 0, 0);
    assert(gui_focus == log && log_opens == 1 && green_starts == 6);
    same_rect(b, log_rect(log));
    /* Oversized and undersized resize requests are clipped to workspace. */
    drag_to(right, bottom, 79, 23);
    tv_rect full = log_rect(log);
    assert(full.x + full.w == 80 && full.y + full.h == 24);
    drag_to(79, 23, 0, 1);
    tv_rect tiny = log_rect(log);
    assert(tiny.w == 16 && tiny.h == 6);
    free(clipboard);
    puts(
        "Stage145: singleton F2, preserved geometry, shadow, resize, both scrollbars, error palette and log reopen OK");
    return 0;
}
