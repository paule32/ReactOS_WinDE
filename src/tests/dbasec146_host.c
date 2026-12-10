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
static void mouse_at(int x, int y, int buttons)
{
    mouse(x * 8 + 4 - s.mx, y * 16 + 8 - s.my, buttons, 0);
}
static void click(int x, int y)
{
    mouse_at(x, y, 1);
    mouse_at(x, y, 0);
}
static void drag_to(int x, int y, int xx, int yy)
{
    mouse_at(x, y, 1);
    assert(gui_capture == gui_focus);
    mouse_at(xx, yy, 1);
    mouse_at(xx, yy, 0);
    assert(gui_capture == NONE);
}
static void same_rect(tv_rect a, tv_rect b)
{
    assert(a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h);
}
static tv_rect form_rect(int slot)
{
    for (int y = 1; y < H - 1; y++)
        for (int x = 0; x < W; x++)
            if (at(slot, x, y) == 0x1fda)
            {
                int w = 1, h = 1;
                while (x + w < W && at(slot, x + w, y) != 0x1fbf)
                    w++;
                while (y + h < H - 1 && at(slot, x, y + h) != 0x1fc0)
                    h++;
                if (x + w < W && y + h < H - 1 && at(slot, x + w, y + h) == 0x1fd9)
                    return (tv_rect){x, y, w + 1, h + 1};
            }
    assert(0);
    return (tv_rect){0, 0, 0, 0};
}
static void timed_click(int x, int y, unsigned delay)
{
    tick144 += delay;
    click(x, y);
}
static void dbl(int x, int y)
{
    timed_click(x, y, 60);
    timed_click(x, y, 20);
}
int main(void)
{
    const tv_rect full = {0, 1, 80, 23};
    /* Reusable TVISION API preserves the old geometry and independent state. */
    TWindow a, b;
    TWindowZoom az = {0}, bz = {0};
    TWindowInit(&a, -4, 4, 30, 9, 0x1f);
    TWindowInit(&b, 8, 7, 32, 12, 0x2f);
    tv_rect ar = a.bounds, br = b.bounds;
    assert(TWindowToggleMaximize(&a, &az));
    same_rect(a.bounds, full);
    same_rect(b.bounds, br);
    assert(TWindowToggleMaximize(&b, &bz));
    assert(!TWindowToggleMaximize(&a, &az));
    same_rect(a.bounds, ar);
    same_rect(b.bounds, full);
    assert(!TWindowToggleMaximize(&b, &bz));
    same_rect(b.bounds, br);
    assert(a.attr == 0x1f && b.attr == 0x2f);
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int ed = gui_focus;
    replace_text(ed, "CLASS WindowA OF FORM ENDCLASS");
    key(0x3c, 0, 0);
    int slot = gui_focus;
    tv_rect l = log_rect(slot);
    drag_to(l.x + 6, l.y, 11, 16);
    l = log_rect(slot);
    drag_to(l.x + l.w - 1, l.y + l.h - 1, l.x + 35, l.y + 6);
    l = log_rect(slot);
    assert(l.w == 36 && l.h == 7);
    /* One click and slow pairs must not maximize. */
    timed_click(l.x + 7, l.y, 60);
    same_rect(log_rect(slot), l);
    timed_click(l.x + 7, l.y, 51);
    same_rect(log_rect(slot), l);
    /* A different cell, or client click between title clicks, breaks the pair. */
    timed_click(l.x + 8, l.y, 10);
    same_rect(log_rect(slot), l);
    timed_click(l.x + 7, l.y + 1, 10);
    timed_click(l.x + 8, l.y, 10);
    same_rect(log_rect(slot), l);
    /* Clicking outside DBASEC must also invalidate the title pair. */
    timed_click(l.x + 7, l.y, 60);
    timed_click(79, 1, 10);
    timed_click(l.x + 7, l.y, 10);
    same_rect(log_rect(slot), l);
    /* Maximize log, keep bars and workspace clipping, restore exact resized bounds. */
    dbl(l.x + 7, l.y);
    same_rect(log_rect(slot), full);
    assert(at(slot, 79, 2) == 0x2f18 && at(slot, 78, 23) == 0x2f1a);
    for (int x = 0; x < 80; x++)
        assert(!at(slot, x, 0) && !at(slot, x, 24));
    drag_to(10, 1, 30, 5);
    same_rect(log_rect(slot), full);
    click(79, 23);
    same_rect(log_rect(slot), full);
    dbl(12, 1);
    same_rect(log_rect(slot), l);
    /* F2 preserves maximization and original restore bounds, even after errors. */
    dbl(l.x + 7, l.y);
    replace_text(ed, "CLASS Broken OF Missing ENDCLASS");
    key(0x3c, 0, 0);
    same_rect(log_rect(slot), full);
    assert(token(slot, "Unknown parent class", 0x4f));
    dbl(12, 1);
    same_rect(log_rect(slot), l);
    replace_text(ed, "CLASS WindowA OF FORM ENDCLASS");
    key(0x3c, 0, 0);
    tv_rect f = form_rect(slot);
    assert(f.y == 2);
    dbl(f.x + 7, f.y);
    same_rect(form_rect(slot), full);
    assert(!token(slot, "Interpreter log", 0x2f));
    dbl(12, 1);
    same_rect(form_rect(slot), f);
    same_rect(log_rect(slot), l);
    /* Dragging a title must not be counted as the first click of a pair. */
    drag_to(f.x + 7, f.y, 21, 5);
    f = form_rect(slot);
    assert(f.x == 14 && f.y == 5);
    timed_click(f.x + 7, f.y, 10);
    same_rect(form_rect(slot), f);
    timed_click(f.x + 7, f.y, 10);
    same_rect(form_rect(slot), full);
    /* Timer wrap-around is safe. */
    tick144 = 0xfffffff0u;
    click(12, 1);
    timed_click(12, 1, 25);
    same_rect(form_rect(slot), f);
    /* Closing a maximized form must not close the log. */
    dbl(f.x + 7, f.y);
    same_rect(form_rect(slot), full);
    click(2, 1);
    assert(!token(slot, "WindowA", 0x1f));
    same_rect(log_rect(slot), l);
    free(clipboard);
    puts(
        "Stage146: TWindow zoom, independent restore, title timing, drag exclusion, workspace, F2 and close OK");
    return 0;
}
