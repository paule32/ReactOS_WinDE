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
static void alt_tab(int reverse)
{
    u32 e[4] = {1, 0x0f, 0, 4u | (reverse ? 8u : 0u)};
    textui_event(e);
}
static void key_event(u32 scan, u32 ch, u32 flags)
{
    u32 e[4] = {1, scan, ch, flags};
    textui_event(e);
}
static int foreground_form(int slot, const char *name, int x, int y)
{
    return at(slot, x, y) == 0x1fda && token(slot, name, 0x1f);
}
int main(void)
{
    mock_init122();
    textui_init();
    alt_tab(0);
    assert(gui_count == 0 && gui_focus == NONE);
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int editor = gui_focus;
    alt_tab(0);
    assert(gui_focus == editor && gui_count == 1);
    replace_text(editor, "CLASS Alpha OF FORM ENDCLASS\nCLASS Beta OF FORM ENDCLASS");
    key_event(0x3c, 0, 0);
    int log = gui_focus;
    assert(gui_count == 2 && log_opens == 1);
    tv_rect original = log_rect(log);
    u32 eid = gui_views[editor].id, lid = gui_views[log].id;
    dbl(original.x + 7, original.y);
    same_rect(log_rect(log), (tv_rect){0, 1, 80, 23});
    alt_tab(0);
    assert(gui_focus == log && foreground_form(log, "Alpha", 4, 2));
    alt_tab(0);
    assert(gui_focus == log && foreground_form(log, "Beta", 7, 3));
    alt_tab(0);
    assert(gui_focus == editor && gui_order[gui_count - 1] == editor);
    key_event(0x0f, 0, 5);
    assert(gui_focus == editor);
    alt_tab(0);
    assert(gui_focus == log);
    same_rect(log_rect(log), (tv_rect){0, 1, 80, 23});
    assert(!token(log, "Alpha", 0x1f));
    alt_tab(1);
    assert(gui_focus == editor);
    alt_tab(1);
    assert(gui_focus == log && foreground_form(log, "Beta", 7, 3));
    alt_tab(1);
    assert(foreground_form(log, "Alpha", 4, 2));
    alt_tab(1);
    assert(!token(log, "Alpha", 0x1f));
    dbl(12, 1);
    same_rect(log_rect(log), original);
    open_modal(M_ABOUT);
    alt_tab(0);
    assert(s.modal == M_ABOUT && gui_focus == log);
    modal_accept(0);
    action(A_CALC);
    assert(TGadgetActive() == 2);
    action(A_CALENDAR);
    assert(TGadgetActive() == 3 && TGadgetCount() == 2);
    alt_tab(1);
    assert(TGadgetActive() == 2 && gui_focus == NONE);
    alt_tab(1);
    assert(gui_focus == log && foreground_form(log, "Beta", 7, 3));
    alt_tab(0);
    assert(TGadgetActive() == 2 && gui_focus == NONE);
    alt_tab(0);
    assert(TGadgetActive() == 3);
    alt_tab(0);
    assert(gui_focus == editor && !TGadgetActive());
    gui_help(5);
    assert(s.help_open && s.help_modeless123 && s.float_focus123 == 2);
    alt_tab(0);
    assert(gui_focus == editor && s.float_focus123 == 0);
    alt_tab(1);
    assert(gui_focus == NONE && s.float_focus123 == 2);
    alt_tab(0);
    assert(gui_focus == editor);
    replace_text(editor, "X");
    key_event(0x0f, 9, 0);
    gui_edit_action141(editor, GUI_ED_ALL);
    gui_edit_action141(editor, GUI_ED_COPY);
    assert(clipboard_size == 5 && memchr(clipboard, 'X', 5));
    assert(gui_views[editor].id == eid && gui_views[log].id == lid && log_opens == 1 &&
           gui_count == 2);
    replace_text(editor, "CLASS Alpha OF FORM ENDCLASS\nCLASS Beta OF FORM ENDCLASS");
    key_event(0x3c, 0, 0);
    alt_tab(0);
    assert(foreground_form(log, "Alpha", 4, 2));
    key_event(0x3e, 0, 0);
    alt_tab(0);
    assert(gui_focus == log && foreground_form(log, "Beta", 7, 3));
    assert(!token(log, "Alpha", 0x1f));
    gui_begin(log, GUI_CLOSE);
    gui_finish(log);
    assert(gui_count == 1);
    gui_raise(editor);
    alt_tab(0);
    assert(TGadgetActive() == 2);
    free(clipboard);
    puts(
        "Stage147: task cycle, reverse, individual forms, geometry, modal, gadgets, regular Tab, reuse and close OK");
    return 0;
}
