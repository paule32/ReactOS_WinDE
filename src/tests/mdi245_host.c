/* Exercise the normal Ring 3 events and verify hit testing after each paint. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void pointer245(unsigned op, int x, int y)
{
    send(op, (unsigned)(unsigned short)x | ((unsigned)(unsigned short)y << 16), tick242 += 3);
}
static void same245(Rect a, Rect b)
{
    assert(a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h);
}
static Rect current245(int editor)
{
    return editor ? editorFrame245 : projectFrame245;
}
static void edges245(int editor)
{
    const int edges[] = {1, 2, 4, 8, 5, 6, 9, 10};
    for (unsigned i = 0; i < 8; i++)
    {
        int e = edges[i];
        Rect a = current245(editor);
        int x = a.x + ((e & 1) ? 2 : (e & 2) ? a.w - 2 : a.w / 2);
        int y = a.y + ((e & 4) ? 2 : (e & 8) ? a.h - 2 : a.h / 2);
        pointer245(MDI_MOVE, x, y);
        assert((packet.panel.help >> 4) == (unsigned)e && !packet.panel.selected);
        pointer245(MDI_DOWN, x, y);
        assert(packet.panel.focus && motion243 == GEOMETRY245 && sizing245.edges == (unsigned)e);
        int dx = (e & 1) ? 9 : (e & 2) ? -9 : 5, dy = (e & 4) ? 7 : (e & 8) ? -7 : 3;
        pointer245(MDI_MOVE, x + dx * 2, y + dy * 2);
        assert(packet.panel.selected && packet.panel.focus);
        pointer245(MDI_MOVE, x + dx, y + dy);
        pointer245(MDI_UP, x + dx, y + dy);
        Rect b = current245(editor);
        assert(!motion243 && !packet.panel.focus);
        assert(b.x == a.x + ((e & 1) ? dx : 0) && b.y == a.y + ((e & 4) ? dy : 0));
        assert(b.x + b.w == a.x + a.w + ((e & 2) ? dx : 0));
        assert(b.y + b.h == a.y + a.h + ((e & 8) ? dy : 0));
        pointer245(MDI_DOWN, x + ((e & 3) ? dx : 0), y + ((e & 12) ? dy : 0));
        assert(packet.panel.focus);
        pointer245(MDI_UP, x, y);
        same245(a, current245(editor));
    }
}
static void resize_cancel245(int editor)
{
    Rect r = current245(editor);
    pointer245(MDI_DOWN, r.x + 1, r.y + 1);
    pointer245(MDI_MOVE, 2000, 2000);
    Rect t = current245(editor);
    assert(t.w == (editor ? SOURCE_W245 : PROJECT_W245) &&
           t.h == (editor ? SOURCE_H245 : PROJECT_H245));
    assert(t.x + t.w == r.x + r.w && t.y + t.h == r.y + r.h);
    send(MDI_KEY, 27, 1);
    assert(!packet.panel.focus);
    same245(r, current245(editor));
    pointer245(MDI_DOWN, r.x + 1, r.y + 1);
    pointer245(MDI_MOVE, -55, -72);
    pointer245(MDI_UP, -32768, -32768);
    same245(r, current245(editor));
}
int main(void)
{
    send(0, 0, 0);
    edges245(0);
    resize_cancel245(0);
    Rect a = projectFrame245;
    pointer245(MDI_DOWN, a.x + a.w - 2, a.y + a.h - 2);
    pointer245(MDI_UP, a.x + a.w - 70, a.y + a.h - 40);
    Rect saved = children[PROJECT].normal;
    assert(saved.w == a.w - 68 && saved.h == a.h - 38);
    assert(find242(CATEGORY, 6).area.w > 0 && find242(ICON, 0).area.h > 0);
    tap242(FRAME242, WDM_MAX242, 0);
    assert(children[PROJECT].state == 3);
    pointer245(MDI_MOVE, view.x + 2, view.y + 40);
    assert(!(packet.panel.help >> 4));
    tap242(FRAME242, WDM_RESTORE242, 0);
    same245(saved, children[PROJECT].normal);
    a = projectFrame245;
    pointer245(MDI_DOWN, a.x + a.w - 1, a.y + a.h - 1);
    pointer245(MDI_UP, 940, 690);
    assert(axis[0].max && axis[1].max);
    axis[0].pos = axis[0].max;
    axis[1].pos = axis[1].max;
    send(1, 748, 522);
    a = projectFrame245;
    int x = a.x + a.w - 2, y = a.y + a.h - 2;
    pointer245(MDI_DOWN, x, y);
    pointer245(MDI_MOVE, x - 23, y - 13);
    pointer245(MDI_UP, x - 23, y - 13);
    assert(children[PROJECT].normal.w == 777 && children[PROJECT].normal.h == 587);
    children[PROJECT].normal = saved;
    axis[0].pos = axis[1].pos = 0;
    send(1, 748, 522);
    /* Text editing with both scroll axes occupied and a live selection. */
    dialog241 = EDIT241;
    edit241.pixel = 0;
    for (int i = 0; i < 40; i++)
        strcat(
            (char *)edit241.data,
            "CLASS a OF FORM // Comment 01234567890123456789012345678901234567890123456789012345\r\n");
    edit241.n = strlen((char *)edit241.data);
    index243(1);
    send(1, 748, 522);
    send(MDI_KEY, 0, 0x204f);
    send(MDI_KEY, 0, 0x84b);
    int caret = edit241.pos, anchor = code243.anchor, n = edit241.n;
    edges245(1);
    resize_cancel245(1);
    a = editorFrame245;
    pointer245(MDI_DOWN, a.x + 57, a.y + 12);
    pointer245(MDI_MOVE, a.x + 20, a.y + 36);
    pointer245(MDI_UP, a.x + 20, a.y + 36);
    assert(editorFrame245.x == a.x - 37 && editorFrame245.y == a.y + 24);
    a = editorFrame245;
    pointer245(MDI_DOWN, a.x + a.w - 2, a.y + a.h - 2);
    pointer245(MDI_UP, a.x + 320, a.y + 218);
    assert(edit241.rows < 10 && edit241.cols < 40);
    assert(edit241.n == n && edit241.pos == caret && code243.anchor == anchor && !edit241.dirty);
    assert(line243(caret) >= edit241.top && line243(caret) < edit241.top + edit241.rows);
    a = editorFrame245;
    send(1, 280, 212);
    assert(editorFrame245.x >= 4 && editorFrame245.x + editorFrame245.w <= 276);
    assert(editorFrame245.y >= 23 && editorFrame245.y + editorFrame245.h <= 208);
    assert(find242(EDIT_EXEC, 0).area.x + find242(EDIT_EXEC, 0).area.w <
           find242(DLG_CANCEL, 0).area.x);
    send(1, 748, 522);
    same245(a, editorFrame245);
    edit241.dirty = 1;
    send(MDI_KEY, 27, 1);
    assert(dialog241 == ASK241);
    send(MDI_KEY, 27, 1);
    assert(dialog241 == EDIT241);
    same245(a, editorFrame245);
    pointer245(MDI_DOWN, a.x + 40, a.y + 10);
    pointer245(MDI_UP, -70, -60);
    assert(editorFrame245.x == 6 && editorFrame245.y == 24);
    puts(
        "Stage 245: 16 edge/corner gestures, hover, capture, limits, scroll, restore, cancel and selection OK");
    return 0;
}
