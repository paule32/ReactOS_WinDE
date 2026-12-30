#include "amiga174.h"
#include "edit.h"
static int clamp(int x, int a, int b)
{
    return x < a ? a : x > b ? b : x;
}
void AmigaGeometry174(amiga174 *r)
{
    int x = r->x, y = r->y, w = r->w, h = r->h, dx = r->dx, dy = r->dy, e = r->edges;
    if (!e)
    {
        x = clamp(x + dx, 36 - w + 24, 764 - 24);
        y = clamp(y + dy, 36 + 23 - 16, 564 - 24);
    }
    else
    {
        if (e & 1)
        {
            int right = x + w;
            x = clamp(x + dx, right - 800, right - 150);
            w = right - x;
        }
        if (e & 2)
            w = clamp(w + dx, 150, 800);
        if (e & 4)
        {
            int bottom = y + h;
            y = clamp(y + dy, bottom - 600, bottom - 90);
            h = bottom - y;
        }
        if (e & 8)
            h = clamp(h + dy, 90, 600);
    }
    r->x = x;
    r->y = y;
    r->w = w;
    r->h = h;
}

/* Stateful window manager: only this PE DLL processes interactive Workbench
 * input when the external supervisor is active. The native side consumes a
 * validated presentation snapshot and never writes user pages directly. */
typedef unsigned u32;
typedef amiga_window174 Win;
typedef struct
{
    int pos, len, thumb, thumb_len, max, view;
} Scroll;
typedef struct
{
    int x, y, w, h, id;
    const char *name;
} Icon;
#define W 800
#define H 600
#define WB_MARGIN 36
#define WB_LEFT WB_MARGIN
#define WB_RIGHT (W-WB_MARGIN)
#define WB_BOTTOM (H-WB_MARGIN)
#define WB_BAR 23
#define WB_MIN_W 150
#define WB_MIN_H 90
#define EDGE_L 1
#define EDGE_R 2
#define EDGE_T 4
#define EDGE_B 8
#define DRAG_NONE (-1)
#define DRAG_SCREEN (-2)
#define DRAG_SCROLL (-3)
#define DRAG_ICON (-4)
#define WB_WINDOWS A174_WINDOWS
#define STEP 16
static Win win[WB_WINDOWS], drag_original;
static int order[WB_WINDOWS], front, mx, my, selection, drag, dragx, dragy, menu, hover, last_id,
    last_window, selected_window;
static int scroll_window, scroll_axis, scroll_grab, shell_slot, screen_top, resize_edges,
    shell_opened;
static u32 previous, last_click;
static u32 last_text_click;
static int last_text_field, last_text_x, last_text_y;
enum { TEXT_FOLDER = 1, TEXT_SHELL, TEXT_FTP };
static int text_capture, text_double, text_press_x, text_press_y;
static int icon_window, icon_id, icon_x, icon_y, ctrl177, drag_ctrl, icon_moved183;
static int clip_drive, clip_count, clip_mode;
static char clip_image[13], clip_parent[128], clip_names[A177_ENTRIES][31];
static amiga174 *wire;
#define shell_count (wire->count)
#define shell_len (wire->len)
#define shell_lines (wire->lines)
#define shell_input (wire->input)
#include "layout174.h"
static int inside(int x, int y, int l, int t, int w, int h)
{
    return x >= l && y >= t && x < l + w && y < t + h;
}
static int slen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}
static int screen_offset(void)
{
    return screen_top - WB_MARGIN;
}
static void raise_window(int n)
{
    int i = 0;
    while (i < WB_WINDOWS && order[i] != n)
        i++;
    if (i == WB_WINDOWS)
        return;
    for (; i < WB_WINDOWS - 1; i++)
        order[i] = order[i + 1];
    order[WB_WINDOWS - 1] = n;
    front = n;
}
static void refocus(void)
{
    front = -1;
    for (int i = WB_WINDOWS - 1; i >= 0; i--)
        if (win[order[i]].open)
        {
            front = order[i];
            break;
        }
}
static void close_window(int n)
{
    if (n < 0)
        return;
    win[n].open = 0;
    if (win[n].kind == A233_FTP_WINDOW)
        wire->ftp_action233 = A233_FTP_DISMISS;
    wire->drawers[n].count = 0;
    wire->marks[n] = 0;
    if (n == shell_slot)
        shell_slot = -1;
    if (selected_window == n)
    {
        selection = -1;
        selected_window = -1;
    }
    last_id = -1;
    refocus();
}
static void defaults(void)
{
    wire->starters[0] = (amiga_starter181){2, 28, 30, 1};
    wire->starters[1] = (amiga_starter181){2, 148, 30, 1};
    wire->utility_slot = -1;
    for (int i = 0; i < WB_WINDOWS; i++)
        wire->utilities[i] = (amiga_util181){0};
    for (int i = 0; i < WB_WINDOWS + 1; i++)
        for (int j = 0; j < A178_OFFSET_COUNT; j++)
            wire->offsets[i][j] = (amiga_offset177){0};
    for (int i = 0; i < WB_WINDOWS; i++)
        wire->drawers[i] = (amiga_drawer177){0};
    ctrl177 = drag_ctrl = clip_count = 0;
    for (int i = 0; i < WB_WINDOWS; i++)
        wire->marks[i] = 0;
    wire->gui_slot = wire->context_slot = -1;
    wire->gui_action = wire->dialog = wire->dialog_len = wire->context_new = 0;
    wire->shell_anchor = wire->dialog_anchor = 0;
    wire->edit_menu_open = 0;
    text_capture = 0;
    wire->notice[0] = 0;
    for (int i = 0; i < WB_WINDOWS; i++)
    {
        win[i] = (Win){0};
        order[i] = i;
    }
    win[0] = (Win){66, 90, 478, 200, 1, 1, 0, 0, -1};
    win[1] = (Win){228, 310, 420, 193, 1, 7, 0, 0, -1};
    raise_window(0);
    raise_window(1);
    selection = -1;
    selected_window = -1;
    drag = DRAG_NONE;
    menu = -1;
    hover = -1;
    last_id = -1;
    last_text_field = -1;
    last_window = -2;
    screen_top = WB_MARGIN;
    resize_edges = 0;
    shell_slot = -1;
}
static const Icon *drawer_icons(int kind, u32 *count)
{
    *count = 0;
    if (kind == 1)
    {
        *count = sizeof mainicons / sizeof *mainicons;
        return mainicons;
    }
    if (kind == 7)
    {
        *count = sizeof prefsicons / sizeof *prefsicons;
        return prefsicons;
    }
    return 0;
}
static int starter_icon181(int index, int parent, Icon *a)
{
    amiga_starter181 *t = &wire->starters[index];
    if (!t->visible || t->parent != parent)
        return 0;
    *a = (Icon){t->x, t->y, 100, 64, A181_CLOCK_ICON + index, index ? "Calculator" : "Clock"};
    return 1;
}
static int shell_cols(const Win *v)
{
    return clamp((v->w - 39) / 7, 1, A174_INPUT + 8);
}
static int shell_wrap(int n, int cols)
{
    return n ? (n + cols - 1) / cols : 1;
}
static int shell_rows(const Win *v)
{
    int cols = shell_cols(v), n = 0;
    for (int i = 0; i < shell_count; i++)
        n += shell_wrap(slen(shell_lines[i]), cols);
    return n + (8 + shell_len) / cols + 1;
}
static void content_size(const Win *v, int *w, int *h)
{
    u32 count;
    const Icon *a = drawer_icons(v->kind, &count);
    *w = 0;
    *h = 0;
    for (u32 i = 0; i < count; i++)
    {
        amiga_offset177 o = wire->offsets[v - win][a[i].id];
        int r = a[i].x + o.x - 15 + a[i].w + 4, b = a[i].y + o.y - 23 + a[i].h + 4;
        if (r > *w)
            *w = r;
        if (b > *h)
            *h = b;
    }
    for (int i = 0; i < 2; i++)
    {
        Icon icon;
        if (starter_icon181(i, v->kind, &icon))
        {
            if (icon.x + 104 > *w)
                *w = icon.x + 104;
            if (icon.y + 68 > *h)
                *h = icon.y + 68;
        }
    }
    if (v->kind == A177_DRAWER)
    {
        amiga_drawer177 *d = &wire->drawers[v - win];
        for (int i = 0; i < d->count; i++)
        {
            int x = d->item[i].x + amiga_entry_width177(&d->item[i]), y = d->item[i].y + 68;
            if (x > *w)
                *w = x;
            if (y > *h)
                *h = y;
        }
    }
    else if (v->kind == 14)
    {
        *w = 230;
        *h = 80;
    }
    else if (v->kind == 15)
    {
        *w = v->w - 37;
        *h = shell_rows(v) * 16 + 4;
    }
}
static int scroll_max(const Win *v, int axis)
{
    int w, h;
    content_size(v, &w, &h);
    int n = axis ? h - (v->h - 45) : w - (v->w - 37);
    return n > 0 ? n : 0;
}
static void clamp_scroll(Win *v)
{
    v->sx = clamp(v->sx, 0, scroll_max(v, 0));
    v->sy = clamp(v->sy, 0, scroll_max(v, 1));
}
static Scroll scroll_geometry(const Win *v, int axis)
{
    int y = v->y + screen_offset(), view = axis ? v->h - 45 : v->w - 37;
    int pos = axis ? y + 42 : v->x + 34, len = axis ? v->h - 84 : v->w - 75;
    int max = scroll_max(v, axis), off = axis ? v->sy : v->sx;
    int thumb_len = max ? clamp(len * view / (view + max), len <= 8 ? len - 1 : 8, len - 1) : len;
    int thumb = pos + (max ? (len - thumb_len) * off / max : 0);
    return (Scroll){pos, len, thumb, thumb_len, max, view};
}
static void open_icon(int id)
{
    if (id == A233_FTP_ICON)
    {
        for (int n = 0; n < WB_WINDOWS; ++n)
            if (win[n].open && win[n].kind == A233_FTP_WINDOW)
            {
                raise_window(n);
                return;
            }
        for (int n = 0; n < WB_WINDOWS; ++n)
            if (!win[n].open)
            {
                int y = clamp(A233_FTP_Y, WB_MARGIN + WB_BAR, WB_BOTTOM - A233_FTP_HEIGHT);
                if (y + screen_offset() + 24 >= WB_BOTTOM) return;
                win[n] = (Win){A233_FTP_X, y, A233_FTP_WIDTH, A233_FTP_HEIGHT, 1,
                               A233_FTP_WINDOW, 0, 0, -1};
                raise_window(n);
                wire->ftp_action233 = A233_FTP_OPEN;
                return;
            }
        return;
    }
    if (amiga_starter_id181(id))
    {
        int n = -1;
        for (int i = 0; i < WB_WINDOWS; i++)
            if (!win[i].open)
            {
                n = i;
                break;
            }
        if (n < 0)
            return;
        int kind = id == A181_CLOCK_ICON ? A181_CLOCK : A181_CALC, offset = (n % 6) * 16;
        int h = kind == A181_CLOCK ? 234 : 252;
        win[n] = (Win){kind == A181_CLOCK ? 520 : 300,
                       clamp(250 + offset, WB_MARGIN + WB_BAR, WB_BOTTOM - h),
                       kind == A181_CLOCK ? 206 : 218,
                       h,
                       1,
                       kind,
                       0,
                       0,
                       -1};
        wire->utilities[n] = (amiga_util181){0};
        wire->utility_slot = n;
        wire->utility_key = kind == A181_CALC ? A181_KEY_RESET : -1;
        raise_window(n);
        return;
    }
    if (id < 0 || id > 14)
        return;
    if (id == 6 && shell_slot >= 0)
    {
        raise_window(shell_slot);
        return;
    }
    int n = -1;
    if (id == 1 && !win[0].open)
        n = 0;
    else if (id == 7 && !win[1].open)
        n = 1;
    if (n < 0)
        for (int i = 0; i < WB_WINDOWS; i++)
            if (!win[i].open)
            {
                n = i;
                break;
            }
    if (n < 0)
        return;
    int d = (n % 8) * 22;
    if (id == 1 && n == 0)
        win[n] = (Win){66, 90, 478, 200, 1, 1, 0, 0, -1};
    else if (id == 7 && n == 1)
        win[n] = (Win){228, 310, 420, 193, 1, 7, 0, 0, -1};
    else if (id == 6)
    {
        win[n] = (Win){40, 350, 720, 200, 1, 15, 0, 0, -1};
        shell_slot = n;
        shell_count = shell_len = 0;
        shell_input[0] = 0;
        wire->count = wire->len = wire->caret = wire->shell_anchor = 0;
        wire->input[0] = 0;
        shell_opened = 1;
    }
    else
        win[n] = (Win){80 + d, 80 + d, 420, 220, 1, id, 0, 0, -1};
    raise_window(n);
}
static int hit_icons(const Icon *a, u32 count, int ox, int oy, int slot)
{
    for (u32 i = 0; i < count; i++)
    {
        amiga_offset177 o = wire->offsets[slot][a[i].id];
        if (inside(mx, my, a[i].x + ox + o.x, a[i].y + oy + o.y, a[i].w, a[i].h))
            return a[i].id;
    }
    return -1;
}
static void open_adf(int drive, const char *path, const char *child)
{
    int n = -1;
    for (int i = 0; i < WB_WINDOWS; i++)
        if (!win[i].open)
        {
            n = i;
            break;
        }
    if (n < 0)
        return;
    int len = slen(path), c = slen(child);
    if (len + c + (len && c) >= 128)
        return;
    amiga_drawer177 *d = &wire->drawers[n];
    *d = (amiga_drawer177){0};
    d->drive = drive;
    for (int i = 0; i < len; i++)
        d->path[i] = path[i];
    if (len && c)
        d->path[len++] = '/';
    for (int i = 0; i < c; i++)
        d->path[len + i] = child[i];
    int o = (n % 8) * 22;
    win[n] = (Win){80 + o, 80 + o, 440, 260, 1, A177_DRAWER, 0, 0, -1};
    raise_window(n);
    wire->marks[n] = 0;
    wire->gui_slot = n;
    wire->gui_action = 1;
}
static void activate_icon(int n, int id)
{
    if (amiga_starter_id181(id))
    {
        open_icon(id);
        return;
    }
    if (n < 0 && id >= A177_DISK_ID && id < A177_DISK_ID + A177_DRIVES)
    {
        open_adf(id - A177_DISK_ID, "", "");
        return;
    }
    if (n >= 0 && win[n].kind == A177_DRAWER && id >= A177_ENTRY_ID)
    {
        amiga_drawer177 *d = &wire->drawers[n];
        int i = id - A177_ENTRY_ID;
        if (i < d->count && d->item[i].dir)
            open_adf(d->drive, d->path, d->item[i].name);
        return;
    }
    open_icon(id);
}
static void begin_icon_drag(int n, int id)
{
    icon_window = n;
    icon_id = id;
    drag_ctrl = ctrl177;
    dragx = mx;
    dragy = my;
    drag = DRAG_ICON;
    icon_moved183 = 0;
    if (amiga_starter_id181(id))
    {
        amiga_starter181 *t = &wire->starters[id - A181_CLOCK_ICON];
        icon_x = t->x;
        icon_y = t->y;
    }
    else if (n >= 0 && win[n].kind == A177_DRAWER)
    {
        amiga_entry177 *e = &wire->drawers[n].item[id - A177_ENTRY_ID];
        icon_x = e->x;
        icon_y = e->y;
    }
    else
    {
        amiga_offset177 o = wire->offsets[n < 0 ? WB_WINDOWS : n][id];
        icon_x = o.x;
        icon_y = o.y;
    }
}
static int move_icon(void)
{
    int dx = mx - dragx, dy = my - dragy;
    if (!icon_moved183 && dx > -4 && dx < 4 && dy > -4 && dy < 4)
        return 0;
    last_id = -1;
    int n = icon_window, id = icon_id;
    if (drag_ctrl && n >= 0 && win[n].kind == A177_DRAWER)
        return 0;
    if (amiga_starter_id181(id))
    {
        amiga_starter181 *t = &wire->starters[id - A181_CLOCK_ICON];
        t->x = clamp(icon_x + dx, n < 0 ? WB_LEFT : 15, n < 0 ? WB_RIGHT - 100 : 9000);
        t->y = clamp(icon_y + dy, n < 0 ? WB_MARGIN + WB_BAR : 23,
                     n < 0 ? clamp(WB_BOTTOM - screen_offset() - 64, WB_MARGIN + WB_BAR, WB_BOTTOM)
                           : 9000);
    }
    else if (n >= 0 && win[n].kind == A177_DRAWER)
    {
        amiga_entry177 *e = &wire->drawers[n].item[id - A177_ENTRY_ID];
        e->x = clamp(icon_x + dx, 16, 9000);
        e->y = clamp(icon_y + dy, 23, 9000);
    }
    else
    {
        amiga_offset177 *o = &wire->offsets[n < 0 ? WB_WINDOWS : n][id];
        const Icon *a = 0;
        u32 count = 0;
        Icon disk = {amiga_disk_x178(id - A177_DISK_ID),
                     amiga_disk_y178(id - A177_DISK_ID),
                     100,
                     58,
                     id,
                     ""};
        if (n < 0)
        {
            if (id >= A177_DISK_ID)
                a = &disk, count = 1;
            else
                a = diskicons, count = 2;
        }
        else
            a = drawer_icons(win[n].kind, &count);
        for (u32 i = 0; i < count; i++)
            if (a[i].id == id)
            {
                o->x = clamp(icon_x + dx, (n < 0 ? WB_LEFT : 15) - a[i].x,
                             (n < 0 ? WB_RIGHT : 9000) - a[i].x - a[i].w);
                o->y = clamp(icon_y + dy, (n < 0 ? WB_MARGIN + WB_BAR : 23) - a[i].y,
                             (n < 0 ? WB_BOTTOM - screen_offset() : 9000) - a[i].y - a[i].h);
                break;
            }
    }
    icon_moved183 = 1;
    return 1;
}
/* Compute conservative bounds for art, shadow and selected label. The
 * renderer clips these to the same window client/Workbench as normal drawing. */
static int icon_bounds183(int n, int id, Icon *a)
{
    if (amiga_starter_id181(id))
        return starter_icon181(id - A181_CLOCK_ICON, win[n].kind, a);
    if (win[n].kind == A177_DRAWER)
    {
        int i = id - A177_ENTRY_ID;
        amiga_drawer177 *d = &wire->drawers[n];
        if (i < 0 || i >= d->count)
            return 0;
        amiga_entry177 *e = &d->item[i];
        *a = (Icon){e->x, e->y, amiga_entry_width177(e), 64, id, e->name};
        return 1;
    }
    u32 count;
    const Icon *items = drawer_icons(win[n].kind, &count);
    for (u32 i = 0; i < count; i++)
        if (items[i].id == id)
        {
            *a = items[i];
            a->x += wire->offsets[n][id].x;
            a->y += wire->offsets[n][id].y;
            return 1;
        }
    return 0;
}
static amiga_rect183 visible_icon183(const Win *v, const Icon *a)
{
    int y = v->y + screen_offset(), x = v->x + a->x - v->sx, iy = y + a->y - v->sy;
    int l = clamp(v->x + 15, WB_LEFT, WB_RIGHT), r = clamp(v->x + v->w - 22, l, WB_RIGHT);
    int t = clamp(y + 23, screen_top + WB_BAR, WB_BOTTOM), b = clamp(y + v->h - 22, t, WB_BOTTOM);
    return (amiga_rect183){clamp(x - 2, l, r), clamp(iy - 2, t, b), clamp(x + a->w + 2, l, r),
                           clamp(iy + a->h + 2, t, b)};
}
static int move_icon183(void)
{
    int n = icon_window, id = icon_id;
    if (n < 0)
        return move_icon() ? 1 : 0; /* desktop drag remains on its existing path */
    Icon before, after;
    if (!icon_bounds183(n, id, &before))
        return move_icon() ? 1 : 0;
    Win *v = win + n;
    Scroll h = scroll_geometry(v, 0), b = scroll_geometry(v, 1);
    amiga_rect183 old = visible_icon183(v, &before);
    if (!move_icon())
        return 0;
    if (!icon_bounds183(n, id, &after))
        return 1;
    if (before.x == after.x && before.y == after.y)
        return 0;
    /* A starter is shared by all windows showing the same static drawer. */
    if (amiga_starter_id181(id))
        for (int i = 0; i < WB_WINDOWS; i++)
            if (i != n && win[i].open && win[i].kind == v->kind)
                return 1;
    int sx = v->sx, sy = v->sy;
    clamp_scroll(v);
    if (sx != v->sx || sy != v->sy)
        return A182_DIRTY_CONTENT;
    Scroll nh = scroll_geometry(v, 0), nb = scroll_geometry(v, 1);
    wire->icon_damage[0] = old;
    wire->icon_damage[1] = visible_icon183(v, &after);
    wire->icon_tracks = (h.thumb != nh.thumb || h.thumb_len != nh.thumb_len ? 1u : 0u) |
                        (b.thumb != nb.thumb || b.thumb_len != nb.thumb_len ? 2u : 0u);
    return A183_DIRTY_ICON;
}
static int hit_window(void)
{
    if (my < screen_top + WB_BAR)
        return -1;
    for (int i = WB_WINDOWS - 1; i >= 0; i--)
    {
        int n = order[i];
        Win *v = win + n;
        if (v->open && inside(mx, my, v->x, v->y + screen_offset(), v->w, v->h))
            return n;
    }
    return -1;
}
static int hit_icon(int n)
{
    if (my < screen_top + WB_BAR)
        return -1;
    if (n < 0)
    {
        for (int i = 1; i >= 0; i--)
        {
            Icon a;
            if (starter_icon181(i, -1, &a) && inside(mx, my, a.x, a.y + screen_offset(), a.w, a.h))
                return a.id;
        }
        for (int i = 0; i < A177_DRIVES; i++)
            if (wire->mounts[i][0])
            {
                Icon a = {amiga_disk_x178(i), amiga_disk_y178(i), 100, 58, A177_DISK_ID + i, ""};
                int id = hit_icons(&a, 1, 0, screen_offset(), WB_WINDOWS);
                if (id >= 0)
                    return id;
            }
        return hit_icons(diskicons, 2, 0, screen_offset(), WB_WINDOWS);
    }
    Win *v = win + n;
    int y = v->y + screen_offset();
    if (!inside(mx, my, v->x + 15, y + 23, v->w - 37, v->h - 45))
        return -1;
    for (int i = 1; i >= 0; i--)
    {
        Icon a;
        if (starter_icon181(i, v->kind, &a) &&
            inside(mx, my, v->x - v->sx + a.x, y - v->sy + a.y, a.w, a.h))
            return a.id;
    }
    if (v->kind == A177_DRAWER)
    {
        amiga_drawer177 *d = &wire->drawers[n];
        for (int i = d->count - 1; i >= 0; i--)
            if (inside(mx, my, v->x - v->sx + d->item[i].x, y - v->sy + d->item[i].y,
                       amiga_entry_width177(&d->item[i]), 64))
                return A177_ENTRY_ID + i;
        return -1;
    }
    u32 count;
    const Icon *a = drawer_icons(v->kind, &count);
    return hit_icons(a, count, v->x - v->sx, y - v->sy, n);
}
static int scrollbar_press(int n)
{
    Win *v = win + n;
    if (amiga_util_kind181(v->kind))
        return 0;
    int x = v->x, y = v->y + screen_offset(), axis;
    if (inside(mx, my, x + v->w - 21, y + 23, 18, v->h - 45))
        axis = 1;
    else if (inside(mx, my, x + 5, y + v->h - 21, v->w - 26, 18))
        axis = 0;
    else
        return 0;
    Scroll g = scroll_geometry(v, axis);
    int p = axis ? my : mx, *off = axis ? &v->sy : &v->sx;
    if (p < g.pos)
        *off -= STEP;
    else if (p >= g.pos + g.len)
        *off += STEP;
    else if (p < g.thumb)
        *off -= g.view;
    else if (p >= g.thumb + g.thumb_len)
        *off += g.view;
    else if (g.max && g.len > g.thumb_len)
    {
        drag = DRAG_SCROLL;
        scroll_window = n;
        scroll_axis = axis;
        scroll_grab = p - g.thumb;
    }
    clamp_scroll(v);
    last_id = -1;
    return 1;
}
static int scrollbar_drag(void)
{
    Win *v = win + scroll_window;
    Scroll g = scroll_geometry(v, scroll_axis);
    int range = g.len - g.thumb_len;
    if (range <= 0)
        return 0;
    int p = clamp((scroll_axis ? my : mx) - scroll_grab - g.pos, 0, range),
        *off = scroll_axis ? &v->sy : &v->sx;
    int next = (p * g.max + range / 2) / range;
    if (next == *off)
        return 0;
    *off = next;
    return 1;
}
static int resize_hit(const Win *v)
{
    int x = mx - v->x, y = my - v->y - screen_offset(), e = 0;
    if (x >= v->w - 21 && y >= v->h - 21 && v->kind != A233_FTP_WINDOW)
        return EDGE_R | EDGE_B;
    if (x < 4)
        e |= EDGE_L;
    else if (x >= v->w - 4)
        e |= EDGE_R;
    if (y < 3)
        e |= EDGE_T;
    else if (y >= v->h - 4)
        e |= EDGE_B;
    return e;
}
static void start_window_drag(int n, int edges)
{
    drag = n;
    resize_edges = edges;
    dragx = mx;
    dragy = my - screen_offset();
    drag_original = win[n];
    last_id = -1;
}
static int update_window_drag(void)
{
    Win *v = win + drag, o = drag_original;
    int dx = mx - dragx, dy = my - screen_offset() - dragy;
    wire->x = o.x;
    wire->y = o.y;
    wire->w = o.w;
    wire->h = o.h;
    wire->dx = dx;
    wire->dy = dy;
    wire->edges = resize_edges;
    AmigaGeometry174(wire);
    o.x = wire->x;
    o.y = wire->y;
    o.w = wire->w;
    o.h = wire->h;
    if (o.kind == A233_FTP_WINDOW)
    {
        if (o.w < A233_FTP_WIDTH)
        {
            if (resize_edges & EDGE_L) o.x += o.w - A233_FTP_WIDTH;
            o.w = A233_FTP_WIDTH;
        }
        if (o.h < A233_FTP_HEIGHT)
        {
            if (resize_edges & EDGE_T) o.y += o.h - A233_FTP_HEIGHT;
            o.h = A233_FTP_HEIGHT;
        }
    }
    if (amiga_util_kind181(o.kind) && o.h < 174)
    {
        if (resize_edges & EDGE_T)
            o.y = o.y + o.h - 174;
        o.h = 174;
    }
    if (v->x == o.x && v->y == o.y && v->w == o.w && v->h == o.h)
        return 0;
    *v = o;
    clamp_scroll(v);
    return 1;
}
static void command(int tab, int row)
{
    if (tab == 0)
    {
        if (row == 0)
            open_icon(selection);
        else if (row == 1)
        {
            if (front >= 0) close_window(front);
            else
            {
                screen_top = clamp(screen_top, WB_MARGIN, WB_BOTTOM - WB_BAR - A174_ENV_HEIGHT);
                wire->dialog = A174_ENV_DIALOG;
            }
        }
    }
    else if (tab == 1)
    {
        if (row == 0)
            open_icon(0);
        else if (row == 1)
            open_icon(1);
        else
            close_window(front);
    }
    else if (tab == 2)
    {
        if (row == 0)
            open_icon(14);
        else if (row == 1)
        {
            for (int i = 0; i < WB_WINDOWS; ++i)
                if (win[i].open && win[i].kind == A233_FTP_WINDOW) close_window(i);
            defaults();
        }
    }
}
static void copystr177(char *d, const char *s, int cap)
{
    int i = 0;
    while (i + 1 < cap && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static int equal177(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static void save_clip177(int n, int mode)
{
    if (n < 0 || win[n].kind != A177_DRAWER)
        return;
    amiga_drawer177 *d = &wire->drawers[n];
    clip_count = 0;
    clip_mode = mode;
    clip_drive = d->drive;
    copystr177(clip_image, wire->mounts[d->drive], 13);
    copystr177(clip_parent, d->path, 128);
    unsigned mask = wire->marks[n];
    if (!mask && win[n].selected >= A177_ENTRY_ID)
        mask = 1u << (win[n].selected - A177_ENTRY_ID);
    for (int i = 0; i < d->count; i++)
        if (mask & (1u << i))
            copystr177(clip_names[clip_count++], d->item[i].name, 31);
}
static void paste177(int n, const char *child, int mode)
{
    if (n < 0 || win[n].kind != A177_DRAWER || !clip_count ||
        !equal177(clip_image, wire->mounts[clip_drive]))
        return;
    amiga_drawer177 *d = &wire->drawers[n];
    int l = slen(d->path), c = slen(child);
    if (l + c + (l && c) >= 128)
        return;
    wire->transfer_drive = clip_drive;
    wire->transfer_dest_drive = d->drive;
    wire->transfer_mode = mode;
    wire->transfer_count = clip_count;
    wire->transfer_index = 0;
    copystr177(wire->transfer_parent, clip_parent, 128);
    copystr177(wire->transfer_dest, d->path, 128);
    if (l && c)
        wire->transfer_dest[l++] = '/';
    copystr177(wire->transfer_dest + l, child, 128 - l);
    for (int i = 0; i < clip_count; i++)
        copystr177(wire->transfer_names[i], clip_names[i], 31);
    wire->gui_slot = n;
    wire->gui_action = 3;
    wire->notice[0] = 0;
    if (mode == 1 || mode == 2)
        clip_count = 0;
}
static void action177(int n, int row)
{
    if (n < 0 || win[n].kind != A177_DRAWER)
        return;
    if (row == 0)
        save_clip177(n, 1);
    else if (row == 1)
        save_clip177(n, 0);
    else if (row == 2)
        paste177(n, "", clip_mode);
    else if (row == 3)
    {
        int c = wire->drawers[n].count;
        wire->marks[n] = c ? (1u << c) - 1u : 0;
    }
    else if (row == 4)
    {
        unsigned mask = wire->marks[n];
        if (!mask && win[n].selected < A177_ENTRY_ID)
            return;
        if (WB_BOTTOM - screen_top - WB_BAR < 112)
        {
            copystr177(wire->notice, "Move Workbench up to open dialog", 80);
            return;
        }
        wire->context_slot = n;
        wire->context_new = 0;
        wire->dialog = 2;
        wire->notice[0] = 0;
    }
}
static void drop_starter181(void)
{
    int dst = hit_window(), src = icon_window;
    amiga_starter181 *t = &wire->starters[icon_id - A181_CLOCK_ICON];
    if (dst == src)
        return;
    if (dst < 0)
    {
        t->parent = -1;
        t->x = clamp(mx - 50, WB_LEFT, WB_RIGHT - 100);
        t->y = clamp(my - screen_offset() - 22, WB_MARGIN + WB_BAR,
                     clamp(WB_BOTTOM - screen_offset() - 64, WB_MARGIN + WB_BAR, WB_BOTTOM));
    }
    else if (win[dst].kind >= 0 && win[dst].kind <= 13 && win[dst].kind != 6 &&
             inside(mx, my, win[dst].x + 15, win[dst].y + screen_offset() + 23, win[dst].w - 37,
                    win[dst].h - 45))
    {
        t->parent = win[dst].kind;
        t->x = clamp(mx - win[dst].x + win[dst].sx - 50, 15, 9000);
        t->y = clamp(my - win[dst].y - screen_offset() + win[dst].sy - 22, 23, 9000);
    }
    else
    {
        t->x = icon_x;
        t->y = icon_y;
        return;
    }
    if (src >= 0)
        win[src].selected = -1;
    selection = t->visible ? icon_id : -1;
    selected_window = dst;
    if (dst >= 0)
        win[dst].selected = icon_id;
}
static void drop177(void)
{
    int src = icon_window, dst = hit_window();
    if (src < 0 || dst < 0 || win[src].kind != A177_DRAWER || win[dst].kind != A177_DRAWER)
        return;
    int id = hit_icon(dst);
    amiga_drawer177 *d = &wire->drawers[dst];
    const char *child = "";
    if (id >= A177_ENTRY_ID && id - A177_ENTRY_ID < d->count && d->item[id - A177_ENTRY_ID].dir)
        child = d->item[id - A177_ENTRY_ID].name;
    else if (src == dst)
        return;
    save_clip177(src, 0);
    paste177(dst, child, *child ? 1 : 0);
}
static void folder_dialog(void)
{
    if (WB_BOTTOM - screen_top - WB_BAR < 112)
    {
        copystr177(wire->notice, "Move Workbench up to open dialog", 80);
        wire->context_slot = -1;
        return;
    }
    wire->dialog = 1;
    wire->dialog_len = wire->dialog_caret = wire->dialog_anchor = 0;
    wire->folder[0] = 0;
    wire->notice[0] = 0;
    wire->context_new = 0;
}
static void folder_ok(void)
{
    if (!wire->dialog_len || equal177(wire->folder, ".") || equal177(wire->folder, ".."))
    {
        copystr177(wire->notice, "Invalid folder name", 80);
        return;
    }
    wire->dialog = 0;
    wire->gui_slot = wire->context_slot;
    wire->gui_action = 2;
    wire->context_slot = -1;
}
static int dialog_y177(void)
{
    return clamp(260, screen_top + WB_BAR, WB_BOTTOM - 112);
}
static void delete_ok178(void)
{
    int n = wire->context_slot;
    wire->dialog = 0;
    wire->context_slot = -1;
    if (n < 0 || n >= WB_WINDOWS || !win[n].open || win[n].kind != A177_DRAWER)
        return;
    save_clip177(n, 2);
    paste177(n, "", 2);
}
static int text_double_click(int field, u32 ticks)
{
    int fast = last_text_field == field && ticks - last_text_click <= 40 &&
               inside(mx, my, last_text_x - 4, last_text_y - 4, 9, 9);
    last_text_field = fast ? -1 : field;
    last_text_click = ticks;
    last_text_x = mx;
    last_text_y = my;
    return fast;
}
static int shell_pointer_position(const Win *v, int extending)
{
    int y = v->y + screen_offset(), cols = shell_cols(v), row = 0;
    if (!extending && !inside(mx, my, v->x + 17, y + 25, v->w - 39, v->h - 47))
        return -1;
    for (int i = 0; i < shell_count; ++i)
        row += shell_wrap(slen(shell_lines[i]), cols);
    int line = (my - y - 25 + v->sy) / 16 - row;
    int end = (8 + shell_len) / cols;
    if (!extending && (line < 0 || line > end)) return -1;
    int column = clamp((mx - v->x - 17) / 7, 0, cols - 1);
    return amiga_edit_position(clamp(line, 0, end) * cols + column - 8, shell_len);
}
static void open_edit_menu(void)
{
    wire->edit_menu_open = 1;
    wire->edit_menu_x = clamp(mx, WB_LEFT, WB_RIGHT - A174_EDIT_MENU_W);
    wire->edit_menu_y = clamp(my, screen_top + WB_BAR, WB_BOTTOM - A174_EDIT_MENU_H);
    wire->edit_menu_hover = -1;
    menu = hover = -1;
    wire->context_slot = -1;
    wire->context_new = 0;
    wire->wm.dirty = 1;
}
static int edit_menu_mouse(unsigned press)
{
    if (!wire->edit_menu_open) return 0;
    int x = wire->edit_menu_x + 2, y = wire->edit_menu_y + 2;
    int row = inside(mx, my, x, y, A174_EDIT_MENU_W - 4, 3 * A174_EDIT_MENU_ROW) ?
              (my - y) / A174_EDIT_MENU_ROW : -1;
    if (press & 3)
    {
        if (row >= 0 && (press & 1))
        {
            if (!(wire->edit_menu_enabled & (1u << row))) return 1;
            wire->edit_command = (unsigned)row + 1;
        }
        wire->edit_menu_open = 0;
        wire->wm.dirty = wire->edit_command ? 1 : A174_DIRTY_EDIT_MENU;
    }
    else if (wire->edit_menu_hover != row)
    {
        wire->edit_menu_hover = row;
        wire->wm.dirty = A174_DIRTY_EDIT_MENU;
    }
    return 1;
}
static int text_mouse(unsigned buttons, unsigned press, unsigned release, u32 ticks)
{
    if (text_capture && ((buttons | release) & 1))
    {
        if (mx != text_press_x || my != text_press_y)
        {
            last_text_field = -1;
            text_double = 0;
        }
        if (!text_double && (wire->dx || wire->dy))
        {
            if (text_capture == TEXT_FOLDER)
            {
                int pos = amiga_edit_position((mx - 247) / 7, wire->dialog_len);
                if (pos != wire->dialog_caret) wire->wm.dirty = A174_DIRTY_FOLDER_EDIT;
                wire->dialog_caret = pos;
            }
            else if (text_capture == TEXT_SHELL && shell_slot >= 0)
            {
                int pos = shell_pointer_position(&win[shell_slot], 1);
                if (pos != wire->caret)
                {
                    wire->wm.dirty = A182_DIRTY_CONTENT;
                    wire->wm.dirty_slot = shell_slot;
                }
                wire->caret = pos;
            }
            else if (text_capture == TEXT_FTP && front >= 0 && win[front].kind == A233_FTP_WINDOW)
            {
                wire->ftp_action233 = A233_FTP_DRAG;
                wire->wm.dirty = A182_DIRTY_CONTENT;
                wire->wm.dirty_slot = front;
            }
        }
        if (release & 1) text_capture = 0;
        return 1;
    }
    if (!(press & 3) || menu >= 0 || drag != DRAG_NONE) return 0;
    int n = -1, kind = 0, row = 0, pos = 0;
    if (wire->dialog == 1 && inside(mx, my, 242, dialog_y177() + 26, 312, 27))
    {
        kind = TEXT_FOLDER;
        pos = (mx - 247) / 7;
    }
    else if (!wire->dialog && (n = hit_window()) >= 0)
    {
        const Win *v = &win[n];
        if (n == shell_slot && !wire->net_status232 && (pos = shell_pointer_position(v, 0)) >= 0)
            kind = TEXT_SHELL;
        else if (v->kind == A233_FTP_WINDOW && wire->ftp_open233)
        {
            int y = my - v->y - screen_offset() - 94;
            if (mx >= v->x + 132 && mx < v->x + v->w - 8 && y >= 0 && y < 120 &&
                y % 24 < 20 && (wire->ftp_lines233[11][4] & (1 << (y / 24))))
            {
                kind = TEXT_FTP;
                row = y / 24;
            }
        }
    }
    if (!kind) return 0;
    int right = (press & 2) != 0, raised = n >= 0 && n != front;
    if (raised) raise_window(n);
    int twice = !right && text_double_click(kind * 8 + row, ticks);
    if (kind == TEXT_FOLDER)
    {
        if (!right || wire->dialog_caret == wire->dialog_anchor)
            amiga_edit_click(wire->folder, wire->dialog_len, pos, twice,
                             &wire->dialog_caret, &wire->dialog_anchor);
    }
    else if (kind == TEXT_SHELL)
    {
        if (!right || wire->caret == wire->shell_anchor)
            amiga_edit_click(wire->input, shell_len, pos, twice, &wire->caret, &wire->shell_anchor);
    }
    else
    {
        wire->ftp_action233 = right ? A233_FTP_CONTEXT : A233_FTP_CLICK;
        wire->ftp_double_click = twice;
    }
    if (right)
    {
        last_text_field = -1;
        open_edit_menu();
    }
    else
    {
        text_capture = kind;
        text_double = twice;
        text_press_x = mx;
        text_press_y = my;
        wire->wm.dirty = raised ? 1 : n >= 0 ? A182_DIRTY_CONTENT : A174_DIRTY_FOLDER_EDIT;
        wire->wm.dirty_slot = n;
    }
    return 1;
}
static int dialog_mouse(unsigned press)
{
    if (!wire->dialog)
        return 0;
    int y = dialog_y177();
    if (press & 1)
    {
        if (wire->dialog == A174_ENV_DIALOG)
        {
            int top = amiga_environment_y(screen_top);
            if (inside(mx, my, A174_ENV_X + 18, top + 36, 344, 112))
            {
                const unsigned targets[] = {2, 1, 3, 0};
                wire->environment_target = targets[(my - top - 36) / 28];
                wire->dialog = 0;
            }
            return 1;
        }
        if (wire->dialog == 2)
        {
            if (inside(mx, my, 246, y + 68, 90, 25))
                delete_ok178();
            else if (inside(mx, my, 350, y + 68, 90, 25))
            {
                wire->dialog = 0;
                wire->context_slot = -1;
            }
            return 1;
        }
        if (inside(mx, my, 246, y + 68, 90, 25))
            folder_ok();
        else if (inside(mx, my, 350, y + 68, 90, 25))
        {
            wire->dialog = 0;
            wire->context_slot = -1;
        }
        else if (inside(mx, my, 454, y + 68, 90, 25))
        {
            const char *s = "Enter 1-30 characters; no slash or colon.";
            int i = 0;
            while ((wire->notice[i] = s[i]))
                i++;
        }
    }
    return 1;
}
static void mouse(int dx, int dy, u32 buttons, u32 ticks)
{
    int dirty = 0, partial = 0, dirty_slot = -1;
    mx = clamp(mx + clamp(dx, -W, W), WB_LEFT, WB_RIGHT - 1);
    /* During screen dragging the pointer may pull the title back upward. */
    my = clamp(my + clamp(dy, -H, H), drag == DRAG_SCREEN ? WB_MARGIN : screen_top, WB_BOTTOM - 1);
    int wheel = (int)(signed char)(buttons >> 8);
    buttons &= 7;
    u32 press = buttons & ~previous, release = previous & ~buttons;
    if (edit_menu_mouse(press) || text_mouse(buttons, press, release, ticks))
    {
        previous = buttons;
        return;
    }
    if (dialog_mouse(press))
    {
        previous = buttons;
        wire->wm.dirty = (press & 1) ? 1 : 0;
        return;
    }
    if ((press & 2) && wire->context_slot < 0)
    {
        int n = hit_window();
        if (n >= 0 && win[n].kind == A177_DRAWER)
        {
            int changed = front != n || menu >= 0;
            raise_window(n);
            int id = hit_icon(n);
            if (id >= A177_ENTRY_ID && !(wire->marks[n] & (1u << (id - A177_ENTRY_ID))))
            {
                wire->marks[n] = 1u << (id - A177_ENTRY_ID);
                win[n].selected = id;
                changed = 1;
            }
            wire->context_slot = n;
            wire->context_x = clamp(mx, WB_LEFT, WB_RIGHT - 310);
            wire->context_y = clamp(my, screen_top + WB_BAR, WB_BOTTOM - 150);
            wire->context_new = 0;
            menu = -1;
            previous = buttons;
            wire->wm.dirty = changed ? 1 : A182_DIRTY_CONTEXT;
            return;
        }
    }
    if (wire->context_slot >= 0)
    {
        if (press & 1)
        {
            int x = wire->context_x, y = wire->context_y;
            if (wire->context_new && inside(mx, my, x + 210, y + 120, 98, 22))
            {
                folder_dialog();
                dirty = 1;
            }
            else if (inside(mx, my, x, y + 120, 210, 22))
            {
                if (!wire->context_new)
                {
                    wire->context_new = 1;
                    dirty = A182_DIRTY_CONTEXT;
                }
            }
            else
            {
                int n = wire->context_slot, row = (my - y) / 20;
                if (my >= y && mx >= x && mx < x + 210)
                {
                    if (row < 4)
                        action177(n, row);
                    else if (row == 5)
                        action177(n, 4);
                }
                if (!wire->dialog)
                    wire->context_slot = -1;
                wire->context_new = 0;
                dirty = 1;
            }
        }
        /* A stationary menu is already in the clean backbuffer. Motion and
   * button release only restore/draw the pointer, no scene repaint. */
        previous = buttons;
        wire->wm.dirty = dirty;
        return;
    }
    /* Workbench 1.x right-button menu: hold, move over heading/item, release. */
    if (press & 2)
    {
        menu = 0;
        hover = -1;
        drag = DRAG_NONE;
        dirty = 1;
    }
    if (buttons & 2)
    {
        int tab = menu;
        if (my >= screen_top && my < screen_top + 22 && mx >= 49 && mx < 385)
            tab = (mx - 49) / 112;
        if (tab != menu)
        {
            menu = tab;
            dirty = 1;
        }
        int row = -1;
        if (menu >= 0 && inside(mx, my, 49 + menu * 112, screen_top + 24, 158, 60))
            row = (my - screen_top - 24) / 20;
        if (row != hover)
        {
            hover = row;
            dirty = 1;
        }
    }
    if (release & 2)
    {
        if (menu >= 0 && inside(mx, my, 49 + menu * 112, screen_top + 24, 158, 60))
            command(menu, (my - screen_top - 24) / 20);
        menu = hover = -1;
        dirty = 1;
    }
    if (!(buttons & 2) && !(release & 2))
    {
        if (press & 1)
        {
            if (my < screen_top + WB_BAR)
            {
                drag = DRAG_SCREEN;
                dragy = my - screen_top;
                last_id = -1;
            }
            else
            {
                int n = hit_window(), id = hit_icon(n);
                if (n >= 0)
                {
                    Win *v = win + n;
                    int y = v->y + screen_offset(), e = resize_hit(v), was_front = front == n;
                    raise_window(n);
                    dirty = 1;
                    if (e)
                    {
                        start_window_drag(n, e);
                        id = -1;
                    }
                    else if (v->kind == A233_FTP_WINDOW && my >= y + 22)
                    {
                        wire->ftp_action233 = A233_FTP_CLICK;
                        id = -1;
                    }
                    else if (v->kind != A233_FTP_WINDOW && scrollbar_press(n))
                    {
                        id = -1;
                        if (was_front)
                        {
                            dirty = 0;
                            partial = A182_DIRTY_CONTENT;
                            dirty_slot = n;
                        }
                    }
                    else if (v->kind == A181_CALC && my >= y + 52 && my < y + v->h - 23 &&
                             mx >= v->x + 5 && mx < v->x + v->w - 5)
                    {
                        int row = (my - y - 52) * 4 / (v->h - 75),
                            col = (mx - v->x - 5) * 5 / (v->w - 10);
                        wire->utility_slot = n;
                        wire->utility_key = amiga_calc_key181(row, col);
                        id = -1;
                    }
                    else if (my < y + 22)
                    {
                        if (mx < v->x + 22)
                        {
                            close_window(n);
                        }
                        else if (mx >= v->x + v->w - 42)
                        {
                            for (int i = WB_WINDOWS - 1; i > 0; i--)
                                order[i] = order[i - 1];
                            order[0] = n;
                            refocus();
                            last_id = -1;
                        }
                        else
                            start_window_drag(n, 0);
                        id = -1;
                    }
                }
                if (id >= 0)
                {
                    selection = id;
                    selected_window = n;
                    if (n >= 0)
                    {
                        win[n].selected = id;
                        if (win[n].kind == A177_DRAWER && id >= A177_ENTRY_ID)
                        {
                            unsigned bit = 1u << (id - A177_ENTRY_ID);
                            if (!(ctrl177 && (wire->marks[n] & bit)))
                                wire->marks[n] = bit;
                        }
                    }
                    if (id == 6 || (!ctrl177 && id == last_id && n == last_window &&
                                    (u32)(ticks - last_click) <= 50))
                    {
                        activate_icon(n, id);
                        last_id = -1;
                    }
                    else
                    {
                        last_id = id;
                        last_window = n;
                        last_click = ticks;
                        begin_icon_drag(n, id);
                    }
                    dirty = 1;
                }
                else if (n < 0)
                {
                    selection = last_id = -1;
                    selected_window = -1;
                    dirty = 1;
                }
                else if (drag == DRAG_NONE)
                {
                    last_id = -1;
                }
            }
        }
        if (((buttons | release) & 1) && drag == DRAG_SCREEN)
        {
            int t = clamp(my - dragy, WB_MARGIN, WB_BOTTOM - WB_BAR);
            if (t != screen_top)
            {
                screen_top = t;
                dirty = 1;
            }
        }
        else if (((buttons | release) & 1) && drag == DRAG_ICON)
        {
            int mode = move_icon183();
            if (mode == 1)
                dirty = 1;
            else if (mode)
            {
                partial = mode;
                dirty_slot = icon_window;
            }
        }
        else if (((buttons | release) & 1) && drag == DRAG_SCROLL)
        {
            if (scrollbar_drag())
            {
                partial = A182_DIRTY_CONTENT;
                dirty_slot = scroll_window;
            }
        }
        else if (((buttons | release) & 1) && drag >= 0)
        {
            dirty_slot = drag;
            partial = update_window_drag() ? 2 : 0;
        }
        if (release & 1)
        {
            if (drag == DRAG_ICON &&
                (mx - dragx > 4 || mx - dragx < -4 || my - dragy > 4 || my - dragy < -4))
            {
                if (amiga_starter_id181(icon_id))
                {
                    if (hit_window() != icon_window)
                    {
                        drop_starter181();
                        dirty = 1;
                    }
                }
                else if (drag_ctrl)
                {
                    drop177();
                    dirty = 1;
                }
            }
            drag = DRAG_NONE;
            resize_edges = 0;
        }
    }
    if (wheel && drag == DRAG_NONE && menu < 0)
    {
        int n = hit_window();
        if (n < 0 && front == shell_slot)
            n = shell_slot;
        if (n >= 0 && !amiga_util_kind181(win[n].kind) && win[n].kind != A233_FTP_WINDOW)
        {
            Win *v = win + n;
            int old = v->sy;
            v->sy = clamp(old - wheel * STEP * (v->kind == 15 ? 3 : 1), 0, scroll_max(v, 1));
            if (old != v->sy)
            {
                if (partial && dirty_slot != n)
                    dirty = 1;
                else
                {
                    partial = A182_DIRTY_CONTENT;
                    dirty_slot = n;
                }
            }
        }
    }
    my = clamp(my, screen_top, WB_BOTTOM - 1);
    previous = buttons;
    wire->wm.dirty = dirty ? 1 : partial;
    wire->wm.dirty_slot = dirty_slot;
}

static void snapshot(amiga174 *r)
{
    int n = menu >= 0 || r->dialog || r->format_progress || r->edit_menu_open || text_capture ?
            -1 : hit_window();
    r->cursor_edges = drag >= 0 ? resize_edges : n >= 0 ? resize_hit(&win[n]) : 0;
    r->ftp_slot233 = -1;
    for (int i = 0; i < WB_WINDOWS; i++)
    {
        if (win[i].open && win[i].kind == A233_FTP_WINDOW) r->ftp_slot233 = i;
        r->wm.win[i] = win[i];
        r->wm.order[i] = order[i];
    }
    r->wm.front = front;
    r->wm.mx = mx;
    r->wm.my = my;
    r->wm.selection = selection;
    r->wm.drag = drag;
    r->wm.menu = menu;
    r->wm.hover = hover;
    r->wm.selected_window = selected_window;
    r->wm.screen_top = screen_top;
    r->wm.shell_slot = shell_slot;
    r->wm.shell_opened = shell_opened;
}
void AmigaWindowEvent174(amiga174 *r)
{
    wire = r;
    shell_opened = 0;
    r->utility_slot = -1;
    r->wm.dirty = 0;
    r->wm.dirty_slot = -1;
    r->icon_tracks = 0;
    r->ftp_action233 = 0;
    r->ftp_double_click = 0;
    r->edit_command = 0;
    if (r->op == A174_KEY && !(r->flags & 1))
        text_capture = 0;
    if (r->op == A174_WM_INIT)
    {
        defaults();
        mx = 664;
        my = 236;
        previous = 0;
        last_click = 0;
        r->wm.dirty = 1;
    }
    else if (r->op == A181_START)
    {
        open_icon(r->utility_key);
        r->wm.dirty = 1;
    }
    else if (r->op == A233_FTP_CLOSE)
    {
        close_window(r->ftp_slot233);
        r->wm.dirty = 1;
    }
    else if (r->op == A174_MOUSE)
        mouse(r->dx, r->dy, r->flags, r->scan);
    else if (r->op == A174_KEY && r->edit_menu_open)
    {
        unsigned scan = r->scan & 255;
        if (!(r->flags & 1) && (scan == 0x48 || scan == 0x50))
        {
            int step = scan == 0x48 ? -1 : 1, row = r->edit_menu_hover;
            for (int i = 0; i < 3; ++i)
            {
                row = (row < 0 ? (step < 0 ? 2 : 0) : (row + step + 3) % 3);
                if (r->edit_menu_enabled & (1u << row))
                {
                    r->edit_menu_hover = row;
                    r->wm.dirty = A174_DIRTY_EDIT_MENU;
                    break;
                }
            }
        }
        else if (!(r->flags & 1) && scan != 0x1d && scan != 0x2a && scan != 0x36)
        {
            r->edit_command = amiga_edit_shortcut(r->scan, r->ascii, r->flags);
            int row = r->edit_menu_hover;
            if (r->ascii == 13 && row >= 0 && (r->edit_menu_enabled & (1u << row)))
                r->edit_command = (unsigned)row + 1;
            r->edit_menu_open = 0;
            r->wm.dirty = r->edit_command ? 1 : A174_DIRTY_EDIT_MENU;
        }
    }
    else if (r->op == A174_KEY || r->op == A174_RESULT)
    {
        if (r->op == A174_KEY && !(r->flags & 1) && !r->dialog)
        {
            if ((r->scan & 255) == 0x53 && (!r->ascii || r->ascii == 127 || (r->flags & 2)) &&
                amiga_starter_id181(selection) && (front == selected_window || selected_window < 0))
            {
                r->starters[selection - A181_CLOCK_ICON].visible = 0;
                if (selected_window >= 0)
                    win[selected_window].selected = -1;
                selection = last_id = -1;
                r->wm.dirty = 1;
            }
            else if (front >= 0 && win[front].kind == A181_CALC)
            {
                int k = (int)r->ascii;
                if (k == 13)
                    k = '=';
                else if (k == 8)
                    k = A181_KEY_BACK;
                else if (k == 27)
                    k = A181_KEY_RESET;
                if ((k >= '0' && k <= '9') || k == '.' || k == '+' || k == '-' || k == '*' ||
                    k == '/' || k == '=' || k == A181_KEY_BACK || k == A181_KEY_RESET)
                {
                    r->utility_slot = front;
                    r->utility_key = k;
                }
            }
        }
        if (r->op == A174_KEY && (r->scan & 255) == 0x1d)
            ctrl177 = !(r->flags & 1);
        if (r->op == A174_KEY && !r->dialog && front >= 0 && win[front].kind == A177_DRAWER &&
            !(r->flags & 1))
        {
            unsigned a = r->ascii, scan = r->scan & 255;
            if (a == 24)
                action177(front, 0);
            else if (a == 3)
                action177(front, 1);
            else if (a == 22)
                action177(front, 2);
            else if (a == 1)
                action177(front, 3);
            else if (scan == 0x53 && (!a || a == 127 || (r->flags & 2)))
                action177(front, 4);
        }
        for (int i = 0; i < WB_WINDOWS; i++)
            if (win[i].open && win[i].kind == A177_DRAWER)
            {
                if (!r->mounts[r->drawers[i].drive][0])
                    close_window(i);
                else if (r->op == A174_RESULT)
                    clamp_scroll(win + i);
            }
        if (r->dialog && r->op == A174_KEY && !(r->flags & 1))
        {
            unsigned a = r->ascii;
            if (r->dialog == A174_ENV_DIALOG)
            {
                if (a == 27) r->dialog = 0;
                if (a >= '1' && a <= '3')
                {
                    r->environment_target = a == '1' ? 2 : a == '2' ? 1 : 3;
                    r->dialog = 0;
                }
            }
            else if (r->dialog == 2)
            {
                if (a == 13)
                    delete_ok178();
                else if (a == 27)
                {
                    r->dialog = 0;
                    r->context_slot = -1;
                }
            }
            else if (a == 13)
                folder_ok();
            else if (a == 27)
            {
                r->dialog = 0;
                r->context_slot = -1;
            }
            else if (amiga_edit_move(r->scan & 255, r->flags & 8, r->dialog_len,
                                     &r->dialog_caret, &r->dialog_anchor))
            {
                /* The anchor remains fixed while Shift is held. */
            }
            else if ((a == 8 || (r->scan & 255) == 0x53) && r->dialog_anchor != r->dialog_caret)
                r->dialog_len = amiga_edit_erase(r->folder, r->dialog_len, &r->dialog_caret, &r->dialog_anchor);
            else if (a == 8 && r->dialog_caret)
            {
                r->dialog_caret--;
                for (int i = r->dialog_caret; i < r->dialog_len; i++)
                    r->folder[i] = r->folder[i + 1];
                r->dialog_len--;
            }
            else if ((r->scan & 255) == 0x53 && r->dialog_caret < r->dialog_len)
            {
                for (int i = r->dialog_caret; i < r->dialog_len; i++)
                    r->folder[i] = r->folder[i + 1];
                r->dialog_len--;
            }
            else if (a >= 32 && a < 127 && a != '/' && a != ':' &&
                     (r->dialog_len < 30 || r->dialog_anchor != r->dialog_caret))
            {
                r->dialog_len = amiga_edit_erase(r->folder, r->dialog_len, &r->dialog_caret, &r->dialog_anchor);
                for (int i = r->dialog_len; i >= r->dialog_caret; i--)
                    r->folder[i + 1] = r->folder[i];
                r->folder[r->dialog_caret++] = (char)a;
                r->dialog_len++;
            }
            if (!(r->flags & 8)) r->dialog_anchor = r->dialog_caret;
            r->wm.dirty = 1;
            snapshot(r);
            wire = 0;
            return;
        }
        if (r->close)
            close_window(shell_slot);
        else if (shell_slot >= 0)
        {
            Win *v = win + shell_slot;
            v->sx = 0;
            int scan = (int)(r->scan & 0xff), view = v->h - 45;
            if (r->op == A174_KEY && (!r->ascii || (r->flags & 2)) &&
                (scan == 0x49 || scan == 0x51))
            {
                v->sy = clamp(v->sy + (scan == 0x49 ? -view : view), 0, scroll_max(v, 1));
            }
            else
            {
                int cols = shell_cols(v), row = 0;
                for (int i = 0; i < shell_count; i++)
                    row += shell_wrap(slen(shell_lines[i]), cols);
                int y = (row + (8 + clamp(r->caret, 0, r->len)) / cols) * 16;
                if (y < v->sy)
                    v->sy = y;
                if (y + 16 > v->sy + view - 4)
                    v->sy = y + 16 - view + 4;
                clamp_scroll(v);
            }
        }
        r->wm.dirty = 1;
    }
    snapshot(r);
    wire = 0;
}
