#include "../tvision/buttons242.h"
#include "../wdm/mdi242.h"
static tv_press242 tvPress;
static wdm_capture242 framePress;
static Hit pressed242;
static int sysId = -1, sysX, sysY, hot = -1;
static Rect sysAnchor;
static int viewerAsk, viewerAfter, viewerHelp;
static int cursorFlags;
static int pressed(int action, int arg)
{
    return pressed242.owner == owner && pressed242.action == action && pressed242.arg == arg &&
           (tvPress.armed || framePress.pressed);
}
static void control_hit(int x, int y, int w, int h, int action, int arg, int kind)
{
    int n = nhits;
    hit(x, y, w, h, action, arg);
    if (n < nhits)
        hits[n].kind = kind;
}
static void button(int x, int y, int w, int h, const char *name, int action, int arg)
{
    tv_button242 b;
    TButtonCreate242(&b, x, y, w, h, length(name), pressed(action, arg));
    box(b.face.x, b.face.y, b.face.w, b.face.h, FACE, b.bevel);
    label(b.labelX, b.labelY, w - 5, name, INK);
    control_hit(x, y, w, h, action, arg, 1);
}
static void arrow243(int x, int y, int action, int arg, int horizontal, int direction)
{
    int d = pressed(action, arg);
    box(x, y, 18, 18, FACE, d ? 2 : 1);
    for (int i = 0; i < 5; i++)
    {
        int offset = direction * (i - 2);
        if (horizontal)
            fill(x + 8 + offset + d, y + 4 + i + d, 1, 9 - 2 * i, INK);
        else
            fill(x + 4 + i + d, y + 8 + offset + d, 9 - 2 * i, 1, INK);
    }
    control_hit(x, y, 18, 18, action, arg, 1);
}
static void title_items242(int id, Rect a)
{
    for (int i = 0; i < 4; i++)
    {
        wdm_item242 it;
        WdmMdiItem242(&it, a.x, a.y, a.w, children[id].state, i, 0);
        int d = pressed(FRAME242, it.command);
        int x = it.x + d, y = it.y + d;
        box(it.x, it.y, it.w, it.h, FACE, d ? 2 : 1);
        if (!i)
        {
            fill(x + 3, y + 3, 12, 10, WHITE);
            fill(x + 3, y + 3, 12, 4, TEAL);
        }
        else if (i == 1)
            fill(x + 4, y + 11, 9, 2, INK);
        else if (i == 3)
            label(x + 5, y, 12, "X", INK);
        else if (it.command == WDM_MAX242)
        {
            fill(x + 4, y + 4, 10, 9, INK);
            fill(x + 5, y + 6, 8, 6, FACE);
        }
        else
        {
            fill(x + 6, y + 3, 8, 7, INK);
            fill(x + 7, y + 5, 6, 4, FACE);
            fill(x + 3, y + 6, 8, 7, INK);
            fill(x + 4, y + 8, 6, 4, FACE);
        }
        control_hit(it.x, it.y, it.w, it.h, FRAME242, it.command, 2);
    }
}
static void system_menu242(Rect full)
{
    clip = full;
    owner = sysId;
    nhits = 0;
    control_hit(sysAnchor.x, sysAnchor.y, sysAnchor.w, sysAnchor.h, FRAME242, WDM_SYSTEM242, 2);
    fill(sysX + 3, sysY + 3, 187, 98, 0x4208);
    box(sysX, sysY, 187, 98, FACE, 1);
    for (int i = 0; i < 4; i++)
    {
        wdm_item242 it;
        WdmMdiItem242(&it, sysX, sysY, 0, children[sysId].state, i, 1);
        int lit = it.enabled && i == hot;
        if (lit)
            fill(it.x, it.y, it.w, it.h, NAVY);
        int color = !it.enabled ? SHADOW : lit ? WHITE : INK;
        label(it.x + 11, it.y + 3, 91, it.label, color);
        label(it.x + 113, it.y + 3, 66, it.shortcut, color);
        if (it.enabled)
            control_hit(it.x, it.y, it.w, it.h, SYSTEM_ITEM242, it.command, 2);
    }
}
typedef struct
{
    int y, range, travel, thumb, size;
} Bar242;
static Bar242 bars242[2];
static int barGrab = -1, barOffset;
static void table_bar242(int x, int y, int h, int which, int top, int n, int rows)
{
    Bar242 *s = bars242 + which;
    int track = h - 36;
    s->range = max(0, n - rows);
    s->size = s->range ? max(16, track * rows / n) : track;
    s->travel = track - s->size;
    s->y = y + 18;
    s->thumb = s->y + (s->range ? top * s->travel / s->range : 0);
    box(x, y, 18, h, PAPER, 2);
    arrow243(x, y, BAR_STEP242, -1, 0, -1);
    arrow243(x, y + h - 18, BAR_STEP242, 1, 0, 1);
    hit(x, y + 18, 18, track, BAR_PAGE242, which);
    box(x + 1, s->thumb, 16, s->size, FACE, barGrab == which ? 2 : 1);
    if (s->range)
        hit(x, s->thumb, 18, s->size, BAR_GRAB242, which);
}
static void scroll_table242(int which, int top)
{
    if (which)
        viewer.top = limit(top, 0, max(0, db242.count - viewer.rows));
    else
    {
        table.top = limit(top, 0, max(0, table.count - designRows242));
        if (table.count)
            table.row =
                limit(table.row, table.top, min(table.top + designRows242 - 1, table.count - 1));
        table.replace = 1;
    }
}
