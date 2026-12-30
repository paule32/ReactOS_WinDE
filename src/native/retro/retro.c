#include "retro.h"
#ifdef REDE_FREESTANDING
#ifdef REDE_FREESTANDING
#define PCM189_CLIENT 1
#endif
#include "../../drivers/audio/pcm187.h"
#endif
#include "../../userland/amiga/amiga174.h"
#if defined(REDE_FREESTANDING)
_Static_assert(sizeof(void *) == 4, "Retro kernel requires 32-bit pointers");
#if !defined(__i386__)
#error Retro kernel requires the i386 target
#endif
#endif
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
#define WB_WINDOWS 16
#define SHELL_ROWS 32
#define SHELL_COLS A174_COLS
#define STEP 16
#define CURSOR_COLOR RGB(238,71,29)
#define RGB(r,g,b) ((u16)(((r)>>3)<<11|((g)>>2)<<5|((b)>>3)))
#define BLUE RGB(0,86,173)
#define WHITE 0xffffu
#define BACKDROP RGB(0,40,85)
#define BLACK 0u
#define ORANGE RGB(255,136,0)
#define GRAY RGB(170,170,170)
#define EDIT_SELECTION RGB(96,160,224)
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
static u16 *scene;
static volatile u16 *screen;
static u32 stride;
#include "c64_editor185.inc"
#include "c64_basic185.inc"
/* Workbench owns its background surface only while boot target 4 is active.
 * UI changes redraw this RAM surface once; motion restores only the old
 * cursor rectangle and draws the new cursor. */
static const u8 *font_chars, *font_rows;
static Win win[WB_WINDOWS];
static int order[WB_WINDOWS], front, mx, my, selection, drag, menu, hover, selected_window,
    shell_slot;
#ifndef REDE_FREESTANDING
static int dragx, dragy, last_id, last_window, scroll_window, scroll_axis, scroll_grab,
    resize_edges;
static Win drag_original;
static u32 last_click;
#endif
static u32 previous;
static char shell_lines[SHELL_ROWS][SHELL_COLS + 1], shell_input[A174_INPUT + 1];
static amiga174 request174;
static int external174, pending174;
static int damage_l, damage_t, damage_r = W, damage_b = H;
static int shell_count, shell_len, shell_caret;
static unsigned cursor_edges;
static int screen_top;
static int clip_l, clip_t, clip_r, clip_b;
static char memory_text[32];
static u32 free177, total177;
static void format_memory(u32 pages);
static const char *const names[] = {"RAM DISK",  "Workbench1.3", "Utilities", "System",
                                    "Expansion", "Empty",        "Shell",     "Prefs",
                                    "Trashcan",  "Preferences",  "CopyPrefs", "Pointer",
                                    "Printer",   "Serial",       "About",     "AmigaShell"};
#include "../../userland/amiga/layout174.h"
static const char *const tabs[] = {"Workbench", "Disk", "Special"};
static const char *const items[3][3] = {{"Open", "Close", "Redraw"},
                                        {"Open RAM Disk", "Open Workbench", "Close Drawer"},
                                        {"About", "Reset Layout", "Redraw"}};
static int clamp(int x, int a, int b)
{
    return x < a ? a : x > b ? b : x;
}
#ifndef REDE_FREESTANDING
static int inside(int x, int y, int l, int t, int w, int h)
{
    return x >= l && y >= t && x < l + w && y < t + h;
}
#endif
static void clip(int l, int t, int r, int b)
{
    clip_l = clamp(l, damage_l, damage_r);
    clip_t = clamp(t, damage_t, damage_b);
    clip_r = clamp(r, clip_l, damage_r);
    clip_b = clamp(b, clip_t, damage_b);
}
static void full_clip(void)
{
    clip(0, 0, W, H);
}
static void desktop_clip(void)
{
    clip(WB_LEFT, screen_top + WB_BAR, WB_RIGHT, WB_BOTTOM);
}
static int screen_offset(void)
{
    return screen_top - WB_MARGIN;
}
static void box(int x, int y, int w, int h, u16 c)
{
    if (w <= 0 || h <= 0)
        return;
    int x0 = clamp(x, clip_l, clip_r), x1 = clamp(x + w, clip_l, clip_r),
        y0 = clamp(y, clip_t, clip_b), y1 = clamp(y + h, clip_t, clip_b);
    if (x0 >= x1 || y0 >= y1)
        return;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++)
            scene[j * W + i] = c;
}
static void frame(int x, int y, int w, int h, u16 c)
{
    box(x, y, w, 1, c);
    box(x, y + h - 1, w, 1, c);
    box(x, y, 1, h, c);
    box(x + w - 1, y, 1, h, c);
}
static int slen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}
/* Use the existing kernel bitmap glyphs, vertically doubled for the tall
 * narrow appearance of the reference. No bundled host fonts. */
static void text(int x, int y, const char *s, u16 c)
{
    if (y + 14 <= clip_t || y >= clip_b)
        return;
    while (*s && x + 5 <= clip_l)
    {
        x += 7;
        s++;
    }
    while (*s && x < clip_r)
    {
        u32 n = 0;
        while (font_chars[n] && font_chars[n] != (u8)*s)
            n++;
        if (font_chars[n])
            for (int row = 0; row < 7; row++)
            {
                u8 b = font_rows[n * 7 + (u32)row];
                for (int i = 0; i < 5; i++)
                    if (b & (16 >> i))
                        box(x + i, y + row * 2, 1, 2, c);
            }
        x += 7;
        s++;
    }
}
static void bevel(int x, int y, int w, int h)
{
    box(x, y, w, h, WHITE);
    frame(x, y, w, h, BLACK);
    box(x + 2, y + h - 3, w - 3, 1, GRAY);
    box(x + w - 3, y + 2, 1, h - 3, GRAY);
}
static void gadget(int x, int y, int kind)
{
    bevel(x, y, 18, 18);
    if (kind == 0)
    {
        box(x + 5, y + 5, 8, 8, BLACK);
        box(x + 7, y + 7, 4, 4, WHITE);
    }
    else if (kind == 1)
    {
        frame(x + 4, y + 3, 10, 9, BLACK);
        frame(x + 7, y + 7, 8, 8, BLACK);
    }
    else
    {
        frame(x + 4, y + 4, 10, 10, BLACK);
        box(x + 5, y + 10, 8, 2, BLACK);
    }
}
/* Original four-colour pixel art: white highlights, black outlines,
 * orange labels/details and the blue Workbench background. */
static void arrow_icon(int x, int y)
{
    for (int i = 0; i < 14; i++)
    {
        box(x + i, y + i, 7, 5, BLACK);
        box(x + i + 1, y + i + 1, 5, 3, ORANGE);
    }
    box(x, y, 13, 9, BLACK);
    box(x + 1, y + 1, 10, 6, ORANGE);
    box(x + 1, y + 1, 7, 1, WHITE);
}
static void floppy(int m, int y, int ram)
{
    int x = m - 24;
    box(x + 2, y + 2, 46, 37, BLACK);
    box(x, y, 46, 36, WHITE);
    frame(x, y, 46, 36, BLACK);
    box(x + 1, y + 1, 44, 2, WHITE);
    box(x + 43, y + 3, 2, 31, GRAY);
    box(x + 8, y + 1, 29, 13, BLACK);
    box(x + 10, y + 1, 18, 11, GRAY);
    box(x + 24, y + 2, 8, 9, WHITE);
    box(x + 26, y + 3, 3, 7, BLACK);
    box(x + 6, y + 18, 33, 15, BLACK);
    box(x + 7, y + 19, 31, 13, ram ? ORANGE : WHITE);
    for (int i = 0; i < 3; i++)
        box(x + 10, y + 22 + i * 3, 25 - i * 4, 1, BLACK);
    box(x + 2, y + 29, 3, 4, BLACK);
    box(x + 40, y + 29, 3, 4, BLACK);
}
static void drawer(int m, int y, int id)
{
    int x = m - 33;
    box(x + 5, y + 5, 64, 32, BLACK);
    box(x + 3, y + 1, 62, 29, WHITE);
    frame(x + 3, y + 1, 62, 29, BLACK);
    box(x + 6, y + 3, 56, 4, ORANGE);
    box(x, y + 8, 64, 27, BLACK);
    box(x + 1, y + 9, 62, 24, WHITE);
    box(x + 4, y + 12, 56, 2, ORANGE);
    frame(x + 7, y + 16, 50, 13, BLACK);
    box(x + 23, y + 19, 18, 5, BLACK);
    box(x + 25, y + 20, 14, 2, ORANGE);
    if (id == 5)
        box(x + 10, y + 29, 44, 2, GRAY);
}
static void line181(int x, int y, int x1, int y1, u16 c, int thick)
{
    int dx = x1 > x ? x1 - x : x - x1, dy = y1 > y ? y1 - y : y - y1, sx = x < x1 ? 1 : -1,
        sy = y < y1 ? 1 : -1, e = dx - dy;
    for (;;)
    {
        box(x, y, thick, thick, c);
        if (x == x1 && y == y1)
            break;
        int e2 = e * 2;
        if (e2 > -dy)
        {
            e -= dy;
            x += sx;
        }
        if (e2 < dx)
        {
            e += dx;
            y += sy;
        }
    }
}
static void circle181(int x, int y, int r, u16 c)
{
    int edge = r;
    for (int j = 0; j <= r; j++)
    {
        while (edge * edge + j * j > r * r)
            edge--;
        box(x - edge, y + j, 2 * edge + 1, 1, c);
        if (j)
            box(x - edge, y - j, 2 * edge + 1, 1, c);
    }
}
static void icon(const Icon *a, int ox, int oy)
{
    int x = a->x + ox, y = a->y + oy, id = a->id;
    if (x - 2 >= clip_r || x + a->w + 2 <= clip_l || y - 2 >= clip_b || y + a->h + 2 <= clip_t)
        return;
    /* Compute visible glyph width and label position BEFORE positioning art.
  * The five-pixel last glyph has no trailing two-pixel character spacing. */
    int tw = slen(a->name) * 7 - 2, tx = x + (a->w - tw) / 2, m = tx + tw / 2, ty = y + a->h - 15;
    u16 label = WHITE;
    if (selection == id)
    {
        box(tx - 2, ty - 1, tw + 4, 16, ORANGE);
        label = BLACK;
    }
    if (id < 2 || (id >= A177_DISK_ID && id < A177_DISK_ID + A177_DRIVES))
        floppy(m, y, id == 0);
    else if (id == A181_CLOCK_ICON)
    {
        circle181(m, y + 22, 22, BLACK);
        circle181(m, y + 22, 20, WHITE);
        for (int i = 0; i < 60; i += 5)
            box(m + amiga_sin181(i) * 17 / 1000, y + 22 - amiga_sin181(i + 15) * 17 / 1000, 2, 2,
                BLACK);
        line181(m, y + 22, m + 8, y + 12, BLACK, 2);
        line181(m, y + 22, m + 12, y + 29, BLACK, 2);
    }
    else if (id == A181_CALC_ICON)
    {
        bevel(m - 22, y + 1, 44, 43);
        box(m - 18, y + 5, 36, 9, BLACK);
        text(m + 9, y + 3, "0", WHITE);
        for (int row = 0; row < 3; row++)
            for (int col = 0; col < 4; col++)
            {
                box(m - 18 + col * 9, y + 17 + row * 8, 7, 6, BLACK);
                box(m - 17 + col * 9, y + 18 + row * 8, 5, 4, ORANGE);
            }
    }
    else if (id >= A177_ENTRY_ID)
        drawer(m, y, 2);
    else if (id >= 2 && id <= 5)
        drawer(m, y, id);
    else if (id == 6)
    {
        bevel(m - 28, y + 1, 56, 35);
        box(m - 25, y + 4, 50, 27, BLACK);
        box(m - 23, y + 6, 46, 23, BLUE);
        text(m - 19, y + 8, "1>", WHITE);
        box(m - 4, y + 19, 6, 2, ORANGE);
    }
    else if (id == 7 || id == 9 || id == 10)
    {
        bevel(m - 30, y + 9, 60, 25);
        box(m - 20, y + 1, 40, 9, BLACK);
        box(m - 18, y + 3, 36, 5, ORANGE);
        for (int i = 0; i < 3; i++)
        {
            box(m - 23, y + 15 + i * 6, 45, 2, BLACK);
            box(m - 17 + i * 13, y + 13 + i * 6, 6, 6, ORANGE);
            frame(m - 17 + i * 13, y + 13 + i * 6, 6, 6, BLACK);
        }
        if (id == 10)
        {
            bevel(m + 20, y + 3, 14, 24);
        }
    }
    else if (id == 8)
    {
        box(m - 23, y + 5, 46, 5, BLACK);
        box(m - 20, y + 7, 40, 2, WHITE);
        box(m - 18, y + 10, 36, 34, ORANGE);
        frame(m - 18, y + 10, 36, 34, BLACK);
        box(m - 11, y + 1, 22, 4, BLACK);
        box(m - 8, y + 2, 16, 2, WHITE);
        for (int i = 0; i < 4; i++)
        {
            box(m - 13 + i * 8, y + 14, 2, 25, BLACK);
            box(m - 11 + i * 8, y + 14, 1, 25, WHITE);
        }
    }
    else if (id == A233_FTP_ICON)
    {
        bevel(m-24, y+1, 48, 36);
        box(m-20, y+5, 40, 24, BLUE);
        text(m-10, y+10, "FTP", WHITE);
        box(m-14, y+37, 28, 4, BLACK);
        box(m+14, y+31, 5, 3, ORANGE);
    }
    else if (id == 11)
        arrow_icon(m - 12, y + 3);
    else if (id == 12)
    {
        bevel(m - 25, y + 13, 50, 24);
        bevel(m - 17, y + 1, 34, 22);
        for (int i = 0; i < 5; i++)
            box(m - 13, y + 5 + i * 3, 26, 1, BLACK);
        box(m - 20, y + 27, 40, 4, BLACK);
        box(m + 15, y + 17, 5, 3, ORANGE);
    }
    else
    {
        bevel(m - 25, y + 14, 50, 22);
        box(m - 29, y + 3, 58, 11, BLACK);
        box(m - 26, y + 5, 52, 7, WHITE);
        for (int i = 0; i < 9; i++)
            box(m - 22 + i * 5, y + 7, 2, 2, BLACK);
        box(m - 15, y + 18, 30, 3, BLACK);
    }
    text(tx, ty, a->name, label);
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
#ifndef REDE_FREESTANDING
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
#endif
static void defaults(void)
{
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
    screen_top = WB_MARGIN;
    shell_slot = -1;
#ifndef REDE_FREESTANDING
    last_id = -1;
    last_window = -2;
    resize_edges = 0;
#endif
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
    amiga_starter181 *t = &request174.starters[index];
    if (!external174 || !t->visible || t->parent != parent)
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
        amiga_offset177 o =
            external174 ? request174.offsets[v - win][a[i].id] : (amiga_offset177){0};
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
    if (external174 && v->kind == A177_DRAWER)
    {
        amiga_drawer177 *d = &request174.drawers[v - win];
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
#ifndef REDE_FREESTANDING
static void clamp_scroll(Win *v)
{
    v->sx = clamp(v->sx, 0, scroll_max(v, 0));
    v->sy = clamp(v->sy, 0, scroll_max(v, 1));
}
#endif
static Scroll scroll_geometry(const Win *v, int axis)
{
    int y = v->y + screen_offset(), view = axis ? v->h - 45 : v->w - 37;
    int pos = axis ? y + 42 : v->x + 34, len = axis ? v->h - 84 : v->w - 75;
    int max = scroll_max(v, axis), off = axis ? v->sy : v->sx;
    int thumb_len = max ? clamp(len * view / (view + max), len <= 8 ? len - 1 : 8, len - 1) : len;
    int thumb = pos + (max ? (len - thumb_len) * off / max : 0);
    return (Scroll){pos, len, thumb, thumb_len, max, view};
}
static void scroll_arrow(int x, int y, int w, int h, int axis, int dir)
{
    bevel(x, y, w, h);
    int cx = x + w / 2, cy = y + h / 2;
    for (int i = 0; i < 5; i++)
    {
        int k = dir * (i - 2);
        if (axis)
            box(cx - i, cy - k, 2 * i + 1, 1, BLACK);
        else
            box(cx - k, cy - i, 1, 2 * i + 1, BLACK);
    }
}
static void scroll_thumb(int x, int y, int w, int h)
{
    if (w >= 5 && h >= 5)
        bevel(x, y, w, h);
    else
    {
        box(x, y, w, h, WHITE);
        if (w > 2 && h > 2)
            frame(x, y, w, h, BLACK);
    }
}
static void draw_scrollbars(const Win *v)
{
    int x = v->x, y = v->y + screen_offset(), w = v->w, h = v->h;
    Scroll a = scroll_geometry(v, 0), b = scroll_geometry(v, 1);
    frame(x + w - 21, y + 23, 18, h - 45, BLACK);
    frame(x + 5, y + h - 21, w - 26, 18, BLACK);
    scroll_arrow(x + w - 19, y + 25, 14, 16, 1, -1);
    scroll_arrow(x + w - 19, y + h - 40, 14, 16, 1, 1);
    scroll_arrow(x + 7, y + h - 19, 26, 14, 0, -1);
    scroll_arrow(x + w - 40, y + h - 19, 16, 14, 0, 1);
    box(x + w - 18, b.pos, 12, b.len, BLUE);
    scroll_thumb(x + w - 18, b.thumb, 12, b.thumb_len);
    box(a.pos, y + h - 18, a.len, 12, BLUE);
    scroll_thumb(a.thumb, y + h - 18, a.thumb_len, 12);
}
/* Text remains in the bounded logical-line buffer. Only visible wrapped
 * rows are rasterized into the existing backbuffer, no pixel allocation. */
static void shell_row182(int x, int y, const char *s, int n)
{
    if (y + 14 <= clip_t || y >= clip_b || n <= 0)
        return;
    char row[A174_COLS + 1];
    for (int i = 0; i < n; i++)
        row[i] = s[i];
    row[n] = 0;
    text(x, y, row, WHITE);
}
static void selected_text(int x, int y, const char *value, int count)
{
    box(x, y, count * 7, 16, EDIT_SELECTION);
    for (int i = 0; i < count; ++i)
    {
        char glyph[2] = {value[i], 0};
        text(x + i * 7, y + 1, glyph, WHITE);
    }
}
static void shell_render(const Win *v)
{
    int x = v->x + 17, y = v->y + screen_offset() + 25 - v->sy, cols = shell_cols(v), row = 0;
    for (int i = 0; i < shell_count; i++)
    {
        int n = slen(shell_lines[i]), rows = shell_wrap(n, cols);
        if (y + (row + rows) * 16 > clip_t && y + row * 16 < clip_b)
        {
            for (int j = 0; j < n; j += cols)
            {
                int k = n - j;
                if (k > cols)
                    k = cols;
                shell_row182(x, y + (row + j / cols) * 16, shell_lines[i] + j, k);
            }
        }
        row += rows;
        if (y + row * 16 >= clip_b)
            return;
    }
    char line[A174_INPUT + 9] = "1.SYS:> ";
    if (external174 && request174.active_drive >= 0 && request174.active_drive < A177_DRIVES)
    {
        const char *name=amiga_disk_name178(request174.active_drive);
        for(unsigned i=0;i<3;i++)line[2+i]=name[i];
    }
    if (external174 && request174.net_status232)
    {
        const char *p = request174.net_prompt232;
        if (!*p) p = "NET... ";
        for (unsigned j = 0; j < 8; j++)
            line[j] = *p ? *p++ : ' ';
    }
    for (int j = 0; j < shell_len; j++)
        line[8 + j] = shell_input[j];
    for (int j = 0; j < 8 + shell_len; j += cols)
    {
        int k = 8 + shell_len - j;
        if (k > cols)
            k = cols;
        shell_row182(x, y + (row + j / cols) * 16, line + j, k);
    }
    int caret = external174 ? shell_caret : shell_len, pos = 8 + caret;
    int selecting = 0;
    if (external174 && !request174.net_status232)
    {
        int anchor = request174.shell_anchor;
        int first = anchor < caret ? anchor : caret, last = anchor > caret ? anchor : caret;
        selecting = first != last;
        while (first < last)
        {
            int cell = 8 + first, column = cell % cols;
            int run = clamp(last - first, 0, cols - column);
            selected_text(x + column * 7, y + (row + cell / cols) * 16 - 1,
                          shell_input + first, run);
            first += run;
        }
    }
    if (front == shell_slot && !selecting)
    {
        int cx = x + (pos % cols) * 7, cy = y + (row + pos / cols) * 16;
        if (cy + 14 > clip_t && cy < clip_b)
        {
            box(cx, cy, 7, 14, CURSOR_COLOR);
            if (caret < shell_len)
            {
                char c[2] = {shell_input[caret], 0};
                text(cx, cy, c, BLACK);
            }
        }
    }
}
static const char *title177(int n)
{
    if (win[n].kind == A181_CLOCK)
        return "Clock V1.0";
    if (win[n].kind == A181_CALC)
        return "Calc V1.0";
    if (external174 && win[n].kind == A177_DRAWER)
    {
        amiga_drawer177 *d = &request174.drawers[n];
        if (d->path[0])
            return d->path;
        return amiga_disk_name178(d->drive);
    }
    return names[win[n].kind];
}
static void utility_render181(int n, int x, int y, int w, int h)
{
    const amiga_util181 *u = &request174.utilities[n];
    clip(clamp(x + 4, WB_LEFT, WB_RIGHT), clamp(y + 22, screen_top + WB_BAR, WB_BOTTOM),
         clamp(x + w - 4, WB_LEFT, WB_RIGHT), clamp(y + h - 4, screen_top + WB_BAR, WB_BOTTOM));
    box(x + 4, y + 22, w - 8, h - 26, BLUE);
    if (win[n].kind == A181_CLOCK)
    {
        int r = (w - 20) / 2;
        if ((h - 58) / 2 < r)
            r = (h - 58) / 2;
        int cx = x + w / 2, cy = y + 24 + (h - 36) / 2;
        circle181(cx, cy, r, BLACK);
        circle181(cx, cy, r - 2, WHITE);
        for (int i = 0; i < 60; i++)
        {
            int outer = r - 3, inner = outer - (i % 5 == 0 ? 8 : 3);
            int sx = amiga_sin181(i), sy = -amiga_sin181(i + 15);
            line181(cx + sx * inner / 1000, cy + sy * inner / 1000, cx + sx * outer / 1000,
                    cy + sy * outer / 1000, BLACK, i % 5 == 0 ? 2 : 1);
        }
        if (u->valid)
        {
            line181(cx, cy, cx + u->hx * r / 100, cy + u->hy * r / 100, BLACK, 3);
            line181(cx, cy, cx + u->mx * r / 100, cy + u->my * r / 100, BLACK, 2);
            line181(cx, cy, cx + u->sx * r / 100, cy + u->sy * r / 100, CURSOR_COLOR, 1);
            circle181(cx, cy, 3, BLACK);
            text(x + w - 25, y + 25, u->pm ? "PM" : "AM", WHITE);
        }
        else
            text(x + 10, y + 25, "No RTC", WHITE);
    }
    else
    {
        box(x + 4, y + 22, w - 8, h - 26, BLACK);
        frame(x + 5, y + 25, w - 10, 23, WHITE);
        const char *d = u->display[0] ? u->display : "0";
        text(x + w - 9 - slen(d) * 7, y + 30, d, WHITE);
        const char *labels[20] = {"7", "8", "9", "CA", "CE", "4", "5", "6",  "*",  "/",
                                  "1", "2", "3", "+",  "-",  "0", ".", "<-", "+-", "="};
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 5; col++)
            {
                int l = x + 5 + col * (w - 10) / 5, t = y + 52 + row * (h - 75) / 4,
                    r = x + 5 + (col + 1) * (w - 10) / 5, b = y + 52 + (row + 1) * (h - 75) / 4;
                frame(l + 2, t + 2, r - l - 4, b - t - 4, WHITE);
                const char *label = labels[row * 5 + col];
                text(l + (r - l - slen(label) * 7) / 2, t + (b - t - 14) / 2, label, WHITE);
            }
    }
    desktop_clip();
    frame(x + w - 20, y + h - 20, 16, 16, BLACK);
    box(x + w - 18, y + h - 18, 12, 12, WHITE);
    for (int i = 0; i < 3; i++)
    {
        int q = 4 + i * 4;
        box(x + w - 7 - q, y + h - 7, q, 1, BLACK);
        box(x + w - 7, y + h - 7 - q, 1, q + 1, BLACK);
    }
}
static void draw_ftp_window(const Win *v, int y, int focused)
{
    const unsigned mocha = RGB(218, 183, 151), navy = RGB(0, 0, 128), yellow = RGB(255, 255, 0);
    int x = v->x, w = v->w, h = v->h;
    char (*lines)[48] = request174.ftp_lines233;
    static const char *const buttons[] = {"Server", "PASV", "Users", "Save", "Cancel",
                                          "Prev", "Next", "Add", "Delete"};
    box(x, y, w, h, mocha);
    frame(x, y, w, h, BLACK);
    frame(x + 2, y + 2, w - 4, h - 4, BLACK);
    gadget(x + 3, y + 3, 0);
    gadget(x + w - 40, y + 3, 1);
    gadget(x + w - 21, y + 3, 2);
    text(x + 26, y + 4, "FTP Server", BLACK);
    box(x + 4, y + 23, w - 8, 1, GRAY);
    text(x + 12, y + 30, lines[10], BLACK);
    for (int i = 0; i < (lines[11][0] == 2 ? 9 : 5); ++i)
    {
        int bx = x + 12 + 76 * (i % 5), by = y + (i < 5 ? 50 : 220);
        bevel(bx, by, 66, 20);
        if (i == lines[11][0]) box(bx + 2, by + 2, 61, 15, ORANGE);
        text(bx + 8, by + 3, buttons[i], BLACK);
    }
    for (int i = 0; i < 5 && lines[i + 5][0]; ++i)
    {
        int fy = y + 94 + i * 24, info = !lines[11][0] && i >= 2;
        text(x + 12, fy + 3, lines[i + 5], BLACK);
        if (!info) box(x + 132, fy, w - 140, 20, navy);
        text(x + 139, fy + 3, lines[i], info ? BLACK : yellow);
        if (focused && i == lines[11][1])
        {
            int start = lines[11][2], end = lines[11][3];
            frame(x + 131, fy - 1, w - 138, 22, ORANGE);
            if (start >= 0 && end <= 22 && end > start)
                selected_text(x + 139 + start * 7, fy + 2, lines[i] + start, end - start);
        }
    }
    clip(clamp(x + 12, WB_LEFT, WB_RIGHT), clamp(y + h - 22, screen_top + WB_BAR, WB_BOTTOM),
         clamp(x + w - 12, WB_LEFT, WB_RIGHT), clamp(y + h - 4, screen_top + WB_BAR, WB_BOTTOM));
    text(x + 12, y + h - 22, request174.ftp_status233, BLACK);
    desktop_clip();
}
static void draw_window(int n)
{
    Win *v = win + n;
    int x = v->x, y = v->y + screen_offset(), w = v->w, h = v->h;
    if (!v->open || x >= damage_r || x + w <= damage_l || y >= damage_b || y + h <= damage_t)
        return;
    if (v->kind == A233_FTP_WINDOW)
    {
        draw_ftp_window(v, y, n == front);
        return;
    }
    box(x, y, w, h, WHITE);
    frame(x, y, w, h, BLACK);
    frame(x + 2, y + 2, w - 4, h - 4, BLACK);
    box(x + 4, y + 22, w - 26, h - 45, BLUE);
    box(x + 5, y + 23, 9, h - 48, ORANGE);
    gadget(x + 3, y + 3, 0);
    gadget(x + w - 40, y + 3, 1);
    gadget(x + w - 21, y + 3, 2);
    clip(clamp(x + 24, WB_LEFT, WB_RIGHT), clamp(y + 3, screen_top + WB_BAR, WB_BOTTOM),
         clamp(x + w - 42, WB_LEFT, WB_RIGHT), clamp(y + 21, screen_top + WB_BAR, WB_BOTTOM));
    text(x + 24, y + 4, title177(n), BLACK);
    desktop_clip();
    int line = x + 26 + slen(title177(n)) * 7;
    for (int i = 0; i < 4; i++)
        box(line, y + 5 + i * 3, x + w - 43 - line, 1, BLACK);
    if (external174 && amiga_util_kind181(v->kind))
    {
        utility_render181(n, x, y, w, h);
        return;
    }
    draw_scrollbars(v);
    if (v->kind != 15)
    {
        int hbar = h - 78;
        if (external174 && v->kind == A177_DRAWER)
        {
            const amiga_drawer177 *d = &request174.drawers[n];
            /* The gauge uses filesystem block counts, never PMM/RAM values. */
            int fill = (int)amiga_disk_visible182(d->free_blocks, d->total_blocks, (unsigned)hbar);
            box(x + 5, y + 39, 9, hbar, BLUE);
            box(x + 5, y + 39 + hbar - fill, 9, fill, CURSOR_COLOR);
        }
        else if (external174 && total177)
        {
            /* Preserve the legacy RAM gauge for non-disk drawers. */
            unsigned frac = free177 <= 0xffffffffu / (unsigned)hbar
                                ? free177 * (unsigned)hbar / total177
                                : free177 / (total177 / (unsigned)hbar + 1u);
            int fill = clamp((int)frac, 0, hbar);
            box(x + 5, y + 39, 9, hbar, BLUE);
            box(x + 5, y + 39 + hbar - fill, 9, fill, CURSOR_COLOR);
        }
        box(x + 5, y + 23, 9, 16, BLACK);
        text(x + 7, y + 24, "F", WHITE);
        box(x + 5, y + h - 39, 9, 16, BLACK);
        text(x + 7, y + h - 38, "E", WHITE);
    }
    else
        box(x + 5, y + 23, 9, h - 48, BLUE);
    frame(x + w - 20, y + h - 20, 16, 16, BLACK);
    for (int i = 0; i < 3; i++)
    {
        int q = 4 + i * 4;
        box(x + w - 7 - q, y + h - 7, q, 1, BLACK);
        box(x + w - 7, y + h - 7 - q, 1, q + 1, BLACK);
    }
    clip(clamp(x + 15, WB_LEFT, WB_RIGHT), clamp(y + 23, screen_top + WB_BAR, WB_BOTTOM),
         clamp(x + w - 22, WB_LEFT, WB_RIGHT), clamp(y + h - 22, screen_top + WB_BAR, WB_BOTTOM));
    u32 count;
    const Icon *a = drawer_icons(v->kind, &count);
    int old = selection;
    selection = v->selected;
    for (u32 i = 0; i < count; i++)
    {
        amiga_offset177 o = external174 ? request174.offsets[n][a[i].id] : (amiga_offset177){0};
        icon(a + i, x - v->sx + o.x, y - v->sy + o.y);
    }
    for (int i = 0; i < 2; i++)
    {
        Icon a1;
        if (starter_icon181(i, v->kind, &a1))
            icon(&a1, x - v->sx, y - v->sy);
    }
    if (external174 && v->kind == A177_DRAWER)
    {
        amiga_drawer177 *d = &request174.drawers[n];
        for (int i = 0; i < d->count; i++)
        {
            amiga_entry177 *e = &d->item[i];
            Icon a1 = {e->x, e->y, amiga_entry_width177(e), 64, A177_ENTRY_ID + i, e->name};
            if (request174.marks[n] & (1u << i))
                selection = a1.id;
            else
                selection = -1;
            if (e->dir)
                icon(&a1, x - v->sx, y - v->sy);
            else
            {
                int xx = x - v->sx + e->x, yy = y - v->sy + e->y;
                int iw = amiga_entry_width177(e), ix = xx + (iw - 37) / 2;
                bevel(ix, yy, 37, 43);
                for (int j = 0; j < 4; j++)
                    box(ix + 6, yy + 8 + j * 6, 22, 1, BLACK);
                int tw = slen(e->name) * 7;
                text(xx + (iw - tw) / 2, yy + 49, e->name, selection == a1.id ? ORANGE : WHITE);
            }
        }
        if (d->overflow)
            text(x + 18, y + h - 38, "More entries: use DIR", WHITE);
    }
    selection = old;
    if (v->kind == 14)
    {
        text(x + 24 - v->sx, y + 35 - v->sy, "ReactOS DE Workbench preview", WHITE);
        text(x + 24 - v->sx, y + 59 - v->sy, "Native RGB565 / USB HID", WHITE);
        text(x + 24 - v->sx, y + 83 - v->sy, "No AmigaOS emulation", WHITE);
    }
    else if (v->kind == 15)
        shell_render(v);
    desktop_clip();
}
static void draw_scene(void)
{
    full_clip();
    box(0, 0, W, H, BACKDROP);
    desktop_clip();
    box(WB_LEFT, screen_top + WB_BAR, WB_RIGHT - WB_LEFT, WB_BOTTOM - screen_top - WB_BAR, BLUE);
    int old = selection;
    if (selected_window >= 0)
        selection = -1;
    for (u32 i = 0; i < sizeof diskicons / sizeof *diskicons; i++)
    {
        amiga_offset177 o = external174 ? request174.offsets[WB_WINDOWS][i] : (amiga_offset177){0};
        icon(diskicons + i, o.x, screen_offset() + o.y);
    }
    if (external174)
        for (int i = 0; i < A177_DRIVES; i++)
            if (request174.mounts[i][0])
            {
                Icon a = {amiga_disk_x178(i), amiga_disk_y178(i),   100, 58,
                          A177_DISK_ID + i,   amiga_disk_name178(i)};
                amiga_offset177 o = request174.offsets[WB_WINDOWS][a.id];
                icon(&a, o.x, screen_offset() + o.y);
            }
    for (int i = 0; i < 2; i++)
    {
        Icon a;
        if (starter_icon181(i, -1, &a))
            icon(&a, 0, screen_offset());
    }
    selection = old;
    for (int i = 0; i < WB_WINDOWS; i++)
        draw_window(order[i]);
    /* The screen title is above every window. The exposed backdrop is never
  * part of the window clipping region. */
    clip(WB_LEFT, screen_top, WB_RIGHT, WB_BOTTOM);
    bevel(WB_LEFT, screen_top, WB_RIGHT - WB_LEFT, WB_BAR);
    if (menu < 0)
    {
        text(51, screen_top + 4, "Workbench Screen", BLACK);
        text(264, screen_top + 4, memory_text, BLACK);
    }
    else
        for (int i = 0; i < 3; i++)
        {
            int x = 49 + i * 112;
            if (menu == i)
                box(x, screen_top + 2, 112, 19, BLACK);
            text(x + 4, screen_top + 4, tabs[i], menu == i ? WHITE : BLACK);
        }
    gadget(WB_RIGHT - 38, screen_top + 2, 1);
    gadget(WB_RIGHT - 19, screen_top + 2, 2);
    if (menu >= 0)
    {
        int x = 49 + menu * 112, y = screen_top + 22;
        bevel(x, y, 158, 66);
        for (int i = 0; i < 3; i++)
        {
            if (hover == i)
                box(x + 2, y + 2 + i * 20, 154, 20, BLACK);
            text(x + 7, y + 5 + i * 20, items[menu][i], hover == i ? WHITE : BLACK);
        }
    }
    if (external174)
    {
        desktop_clip();
        if (request174.context_slot >= 0 && !request174.dialog)
        {
            int x = request174.context_x, y = request174.context_y;
            bevel(x, y, 210, 144);
            const char *names[] = {"Cut",        "Copy",   "Paste",
                                   "Select All", "Delete", "New          >"};
            const char *keys[] = {"CTRL + X", "CTRL + C", "CTRL + V", "CTRL + A", "Del", ""};
            for (int i = 0; i < 6; i++)
            {
                int yy = y + 5 + i * 20 + (i >= 4 ? 20 : 0);
                text(x + 6, yy, names[i], BLACK);
                text(x + 140, yy, keys[i], BLACK);
            }
            box(x + 4, y + 86, 202, 1, BLACK);
            if (request174.context_new)
            {
                bevel(x + 210, y + 120, 98, 22);
                text(x + 216, y + 124, "Folder", BLACK);
            }
        }
        if (request174.format_progress)
        {
            int y = clamp(260, screen_top + WB_BAR, WB_BOTTOM - 112),
                pct = clamp(request174.format_progress - 1, 0, 100);
            bevel(229, y, 342, 112);
            text(240, y + 8, request174.transfer_progress298?"File Transfer Manager":"Format ADF image", BLACK);
            text(240, y + 31, request174.transfer_progress298?request174.notice:"Allocating and initializing OFS/FFS", BLACK);
            frame(244, y + 56, 310, 24, BLACK);
            box(246, y + 58, 306, 20, BLUE);
            box(246, y + 58, 306 * pct / 100, 20, CURSOR_COLOR);
            char value[5];
            int n = 0;
            if (pct == 100)
                value[n++] = '1';
            if (pct >= 10)
                value[n++] = (char)('0' + (pct / 10) % 10);
            value[n++] = (char)('0' + pct % 10);
            value[n++] = '%';
            value[n] = 0;
            text(385, y + 86, value, BLACK);
            if(request174.transfer_progress298){bevel(470,y+84,87,22);text(488,y+88,"Cancel",BLACK);}
        }
        else if (request174.dialog == A174_ENV_DIALOG)
        {
            int y = amiga_environment_y(screen_top);
            static const char *const options[] = {"ReactOS DE GUI", "dBASE Text Domain",
                                                   "Commodore C64", "Cancel"};
            bevel(A174_ENV_X, y, A174_ENV_WIDTH, A174_ENV_HEIGHT);
            text(A174_ENV_X + 18, y + 9, "Leave Workbench", BLACK);
            for (int i = 0; i < 4; ++i)
            {
                int yy = y + 36 + i * 28;
                bevel(A174_ENV_X + 18, yy, 344, 24);
                text(A174_ENV_X + 190 - slen(options[i]) * 7 / 2, yy + 5, options[i], BLACK);
            }
        }
        else if (request174.dialog == 2)
        {
            int y = clamp(260, screen_top + WB_BAR, WB_BOTTOM - 112);
            bevel(229, y, 342, 112);
            text(240, y + 5, "Confirm Delete", BLACK);
            text(240, y + 28, "Delete selected files and folders?", BLACK);
            text(240, y + 46, "All subfolders will be deleted.", BLACK);
            bevel(246, y + 68, 90, 25);
            text(260, y + 74, "Ok", BLACK);
            bevel(350, y + 68, 90, 25);
            text(364, y + 74, "Cancel", BLACK);
        }
        else if (request174.dialog)
        {
            int y = clamp(260, screen_top + WB_BAR, WB_BOTTOM - 112);
            bevel(229, y, 342, 112);
            text(240, y + 5, "New Folder", BLACK);
            box(242, y + 26, 312, 27, BLUE);
            int a = request174.dialog_anchor, b = request174.dialog_caret;
            if (a > b) { int tmp = a; a = b; b = tmp; }
            text(247, y + 32, request174.folder, WHITE);
            if (b > a) selected_text(247 + a * 7, y + 31, request174.folder + a, b - a);
            else box(247 + request174.dialog_caret * 7, y + 32, 7, 14, CURSOR_COLOR);
            const char *buttons[] = {"Ok", "Cancel", "Help"};
            for (int i = 0; i < 3; i++)
            {
                bevel(246 + i * 104, y + 68, 90, 25);
                text(260 + i * 104, y + 74, buttons[i], BLACK);
            }
            if (request174.notice[0])
                text(240, y + 95, request174.notice, BLACK);
        }
        else if (request174.notice[0])
        {
            box(WB_LEFT, WB_BOTTOM - 18, WB_RIGHT - WB_LEFT, 18, WHITE);
            text(WB_LEFT + 5, WB_BOTTOM - 16, request174.notice, BLACK);
        }
        if (request174.edit_menu_open)
        {
            int x = request174.edit_menu_x, y = request174.edit_menu_y;
            static const char *const labels[] = {"Cut", "Copy", "Paste"};
            static const char *const shortcuts[] = {"CTRL + X", "CTRL + C", "CTRL + V"};
            bevel(x, y, A174_EDIT_MENU_W, A174_EDIT_MENU_H);
            for (int i = 0; i < 3; ++i)
            {
                int row = y + 2 + i * A174_EDIT_MENU_ROW;
                int enabled = (request174.edit_menu_enabled & (1u << i)) != 0;
                int selected = enabled && request174.edit_menu_hover == i;
                if (selected) box(x + 2, row, A174_EDIT_MENU_W - 4, A174_EDIT_MENU_ROW, BLUE);
                unsigned fg = selected ? WHITE : enabled ? BLACK : GRAY;
                text(x + 7, row + 3, labels[i], fg);
                text(x + 82, row + 3, shortcuts[i], fg);
            }
        }
    }
    full_clip();
}
static void copy_rect(int x, int y, int w, int h)
{
    int x1 = clamp(x + w, 0, W), y1 = clamp(y + h, 0, H);
    x = clamp(x, 0, W);
    y = clamp(y, 0, H);
    for (int j = y; j < y1; j++)
        for (int i = x; i < x1; i++)
            screen[(u32)j * stride + (u32)i] = scene[j * W + i];
}
/* 16x16 NW pointer, red-orange body, white highlight and black outline.
 * Transparent dots leave the clean scene intact; hotspot is the arrow tip. */
static const char pointer[16][17] = {
    "KKKKKKKKKK......", "KWWWWWWKK.......", "KWOOOOOK........", "KWOOOOK.........",
    "KWOOOOOK........", "KWOOOOOOK.......", "KWOKOOOOOK......", "KK..KOOOOOK.....",
    "K....KOOOOOK....", "......KOOOOOK...", ".......KOOOOOK..", "........KOOOOOK.",
    ".........KOOOK..", "..........KKK...", "................", "................"};
static void cursor(void)
{
    if (cursor_edges)
    {
        int dx = (cursor_edges & 3) != 0, dy = (cursor_edges & 12) != 0;
        if (dx && dy && (cursor_edges == 6 || cursor_edges == 9)) dy = -1;
        for (int i = -7; i <= 7; ++i)
            for (int j = -3; j <= 3; ++j)
            {
                int along = i < 0 ? -i : i, across = j < 0 ? -j : j;
                if (across > (along >= 4 ? 7 - along : 1)) continue;
                int x = mx + i * dx - j * dy, y = my + i * dy + j * dx;
                if (x >= WB_LEFT && x < WB_RIGHT && y >= screen_top && y < WB_BOTTOM)
                    screen[(u32)y * stride + (u32)x] = across == 0 && along < 7 ? WHITE : BLACK;
            }
        return;
    }
    for (int y = 0; y < 16 && my + y < WB_BOTTOM; y++)
        for (int x = 0; x < 16 && mx + x < WB_RIGHT; x++)
        {
            char c = pointer[y][x];
            if (c != '.')
                screen[(u32)(my + y) * stride + (u32)(mx + x)] = c == 'K'   ? BLACK
                                                                 : c == 'W' ? WHITE
                                                                            : RGB(238, 71, 29);
        }
}
static void erase_cursor(int x, int y)
{
    copy_rect(x - 10, y - 10, 26, 26);
}
static void publish(void)
{
    draw_scene();
    copy_rect(0, 0, W, H);
    cursor();
}
static void redraw_region183(int l, int t, int r, int b)
{
    damage_l = clamp(l, WB_LEFT, WB_RIGHT);
    damage_t = clamp(t, screen_top + WB_BAR, WB_BOTTOM);
    damage_r = clamp(r, damage_l, WB_RIGHT);
    damage_b = clamp(b, damage_t, WB_BOTTOM);
    if (damage_l < damage_r && damage_t < damage_b)
    {
        draw_scene();
        copy_rect(damage_l, damage_t, damage_r - damage_l, damage_b - damage_t);
    }
    damage_l = damage_t = 0;
    damage_r = W;
    damage_b = H;
    full_clip();
}
static void publish_region182(int l, int t, int r, int b, int ox, int oy)
{
    redraw_region183(l, t, r, b);
    erase_cursor(ox, oy);
    cursor();
}
static void publish_icon183(int n, int ox, int oy)
{
    Win *v = win + n;
    amiga_rect183 a = request174.icon_damage[0], b = request174.icon_damage[1];
    /* Nearby moves usually overlap. Merge only when the bounding rectangle
  * is cheaper than two separate transfers; distant moves stay separate. */
    int l = a.l < b.l ? a.l : b.l, t = a.t < b.t ? a.t : b.t, r = a.r > b.r ? a.r : b.r,
        bot = a.b > b.b ? a.b : b.b;
    if (a.l < a.r && a.t < a.b && b.l < b.r && b.t < b.b &&
        (r - l) * (bot - t) <= (a.r - a.l) * (a.b - a.t) + (b.r - b.l) * (b.b - b.t))
        redraw_region183(l, t, r, bot);
    else
    {
        redraw_region183(a.l, a.t, a.r, a.b);
        redraw_region183(b.l, b.t, b.r, b.b);
    }
    int y = v->y + screen_offset();
    if (request174.icon_tracks & 1u)
        redraw_region183(v->x + 34, y + v->h - 18, v->x + v->w - 41, y + v->h - 6);
    if (request174.icon_tracks & 2u)
        redraw_region183(v->x + v->w - 18, y + 42, v->x + v->w - 6, y + v->h - 42);
    erase_cursor(ox, oy);
    cursor();
}
static void publish_drag(Win old, Win now, int ox, int oy)
{
    int l = old.x < now.x ? old.x : now.x, t = old.y < now.y ? old.y : now.y,
        r = old.x + old.w > now.x + now.w ? old.x + old.w : now.x + now.w,
        b = old.y + old.h > now.y + now.h ? old.y + old.h : now.y + now.h;
    publish_region182(l, t + screen_offset(), r, b + screen_offset(), ox, oy);
}
static void publish_content182(Win v, int ox, int oy)
{
    int y = v.y + screen_offset();
    /* Client and both scrollbar tracks, not the title, gauge or outer frame. */
    publish_region182(v.x + 5, y + 23, v.x + v.w - 3, y + v.h - 3, ox, oy);
}
static void request_shell174(unsigned op)
{
    request174.op = op;
    request174.close = 0;
    request174.program[0] = 0;
    request174.wm.dirty = 0;
    request174.wm.dirty_slot = -1;
    /* request174 already contains the prior validated shell state on pointer
  * and RTC events. The renderer never mutates its text while external. */
    if (op != A174_MOUSE && op != A181_TICK && op != A232_NET_STEP)
    {
        request174.count = shell_count;
        request174.len = shell_len;
        request174.caret = shell_caret;
        for (int i = 0; i < shell_count; i++)
            for (int j = 0; j <= SHELL_COLS; j++)
                request174.lines[i][j] = shell_lines[i][j];
        for (int j = 0; j <= shell_len; j++)
            request174.input[j] = shell_input[j];
    }
    pending174 = 1;
}

#ifndef REDE_FREESTANDING
static void open_icon(int id)
{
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
        shell_count = shell_len = shell_caret = 0;
        shell_input[0] = 0;
        if (external174)
            request_shell174(A174_INIT);
#ifdef REDE_FREESTANDING
        else
        {
            const char *e = "AMISHELL.EXE unavailable";
            int i = 0;
            while (e[i])
            {
                shell_lines[0][i] = e[i];
                i++;
            }
            shell_lines[0][i] = 0;
            shell_count = 1;
        }
#endif
    }
    else
        win[n] = (Win){80 + d, 80 + d, 420, 220, 1, id, 0, 0, -1};
    raise_window(n);
}
static int hit_icons(const Icon *a, u32 count, int ox, int oy)
{
    for (u32 i = 0; i < count; i++)
        if (inside(mx, my, a[i].x + ox, a[i].y + oy, a[i].w, a[i].h))
            return a[i].id;
    return -1;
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
        return hit_icons(diskicons, 2, 0, screen_offset());
    Win *v = win + n;
    int y = v->y + screen_offset();
    if (!inside(mx, my, v->x + 15, y + 23, v->w - 37, v->h - 45))
        return -1;
    u32 count;
    const Icon *a = drawer_icons(v->kind, &count);
    return hit_icons(a, count, v->x - v->sx, y - v->sy);
}
static int scrollbar_press(int n)
{
    Win *v = win + n;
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
    if (x >= v->w - 21 && y >= v->h - 21)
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
    if (!resize_edges)
    {
        o.x = clamp(o.x + dx, WB_LEFT - o.w + 24, WB_RIGHT - 24);
        o.y = clamp(o.y + dy, WB_MARGIN + WB_BAR - 16, WB_BOTTOM - 24);
    }
    else
    {
        if (resize_edges & EDGE_L)
        {
            int r = o.x + o.w;
            o.x = clamp(o.x + dx, r - W, r - WB_MIN_W);
            o.w = r - o.x;
        }
        if (resize_edges & EDGE_R)
            o.w = clamp(o.w + dx, WB_MIN_W, W);
        if (resize_edges & EDGE_T)
        {
            int b = o.y + o.h;
            o.y = clamp(o.y + dy, b - H, b - WB_MIN_H);
            o.h = b - o.y;
        }
        if (resize_edges & EDGE_B)
            o.h = clamp(o.h + dy, WB_MIN_H, H);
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
            close_window(front);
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
            defaults();
    }
}
#endif
static void format_memory(u32 pages)
{
    char digits[10];
    u32 n = 0, value = pages * 4096u;
    do
    {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    u32 p = 0;
    while (n)
        memory_text[p++] = digits[--n];
    const char *s = " free memory";
    while (*s)
        memory_text[p++] = *s++;
    memory_text[p] = 0;
}
#ifndef REDE_FREESTANDING
static void shell_append(const char *str)
{
    if (shell_count == SHELL_ROWS)
    {
        for (int i = 1; i < SHELL_ROWS; i++)
            for (int j = 0; j <= SHELL_COLS; j++)
                shell_lines[i - 1][j] = shell_lines[i][j];
        shell_count--;
    }
    int i = 0;
    while (str[i] && i < SHELL_COLS)
    {
        shell_lines[shell_count][i] = str[i];
        i++;
    }
    shell_lines[shell_count++][i] = 0;
}
static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}
static int command_is(const char *s, const char *cmd)
{
    while (*cmd && lower((u8)*s) == *cmd)
    {
        s++;
        cmd++;
    }
    return !*cmd && (!*s || *s == ' ');
}
static void shell_execute(void)
{
    char line[SHELL_COLS + 1];
    const char *prompt = "1.SYS:> ";
    int i = 0;
    while (prompt[i])
    {
        line[i] = prompt[i];
        i++;
    }
    for (int j = 0; j < shell_len && i < SHELL_COLS; j++)
        line[i++] = shell_input[j];
    line[i] = 0;
    shell_append(line);
    const char *s = shell_input;
    while (*s == ' ')
        s++;
    if (command_is(s, "clear") || command_is(s, "cls"))
        shell_count = 0;
    else if (command_is(s, "echo"))
    {
        s += 4;
        while (*s == ' ')
            s++;
        shell_append(s);
    }
    else if (command_is(s, "help"))
        shell_append("Commands: HELP ECHO CLEAR VERSION EXIT");
    else if (command_is(s, "version"))
        shell_append("ReactOS DE AmigaShell preview");
    else if (command_is(s, "exit"))
    {
        close_window(shell_slot);
        return;
    }
    else if (*s)
        shell_append("Unknown command. Type HELP.");
    shell_len = 0;
    shell_input[0] = 0;
}
#endif
void retro_wb_key(u32 scan, u32 ascii, u32 flags)
{
    if (!scene || !screen)
        return;
    if (c64_active)
    {
        c64_key185(scan, ascii, flags);
        return;
    }
    if ((flags & 1) && (scan & 255) != 0x1d) return;
    if(external174&&request174.format_progress){
        if(request174.transfer_progress298&&(ascii==27||(scan&255)==1)){request174.op=A298_TRANSFER_CANCEL;pending174=1;}return;
    }
    if (menu >= 0 || (drag != DRAG_NONE && (scan & 255) != 0x1d))
        return;
    if (!external174 && (shell_slot < 0 || front != shell_slot))
        return;
    if (external174 && !request174.dialog && !request174.ftp_open233 && (scan & 255) != 0x1d)
    {
        int del = (scan & 255) == 0x53 && (!ascii || ascii == 127 || (flags & 2));
        int starter = del && amiga_starter_id181(selection) &&
                      (selected_window < 0 || selected_window == front);
        if (!starter && (front < 0 || (front != shell_slot && win[front].kind != A177_DRAWER &&
                                       win[front].kind != A181_CALC)))
            return;
    }
    if (external174)
    {
        request_shell174(A174_KEY);
        request174.scan = scan;
        request174.ascii = ascii;
        request174.flags = flags;
        return;
    }
#ifndef REDE_FREESTANDING
    if (ascii == 13 || scan == 0x1c)
        shell_execute();
    else if (ascii == 8 || scan == 14)
    {
        if (shell_len)
            shell_input[--shell_len] = 0;
        else
            return;
    }
    else if (((ascii >= 32 && ascii <= 126) || ascii == 0xc4 || ascii == 0xd6 || ascii == 0xdc ||
              ascii == 0xdf || ascii == 0xe4 || ascii == 0xf6 || ascii == 0xfc) &&
             shell_len < SHELL_COLS - 8)
    {
        shell_input[shell_len++] = (char)ascii;
        shell_input[shell_len] = 0;
    }
    else
        return;
    if (shell_slot >= 0)
    {
        Win *v = win + shell_slot;
        v->sy = scroll_max(v, 1);
        v->sx = 0;
    }
    publish();
#endif
}
/* Called on the kernel stack between native input and supervisor invocation. */
void *retro_wb_exchange174(unsigned op)
{
#ifdef REDE_FREESTANDING
    if (op == 7) { pcm187_poll(); return 0; }
    if (op == 8) return (void *)(uintptr_t)pcm187_call;
    if (op == 9) { pcm188_tick(); return 0; }
    if (op == 10) return (void *)(uintptr_t)pcm189_bind;
    if (op == 11) return (void *)(uintptr_t)pcm190_dma;
    if (op == 12) return (void *)(uintptr_t)pcm190_hda_mmio;
#if defined(REDE_RETRO30)
    if (op == 14) return (void *)(uintptr_t)ata_cache_bind291;
    if (op == 15) return (void *)(uintptr_t)ata_legacy_bind370;
#endif
#endif
    if (op == 13)
    {
        if (external174 && !pending174)
        {
            request_shell174(request174.format_progress ? A179_FORMAT_STEP : A232_NET_STEP);
            return &request174;
        }
        return 0;
    }
    if (op == 16 && external174)
    {
        const char notice[] = "Cannot switch environment. Check active jobs and display support.";
        for (unsigned i = 0; i < sizeof notice; ++i) request174.notice[i] = notice[i];
        publish();
        return 0;
    }
    if (op == 5)
    {
        if (c64_active && !directory_paging385 && !c64_graphics191() && (!basic_running || basic_wait))
        {
            c64_cursor_on = !c64_cursor_on;
            c64_mark(c64_cx, c64_cy);
            c64_present();
        }
        return 0;
    }
    if (op == 6)
    {
        if (c64_active)
        {
            c64_chip_tick();
            if (basic_running && !basic_wait)
            {
                c64_mark(c64_cx, c64_cy);
                basic_step();
                c64_mark(c64_cx, c64_cy);
                c64_present();
            }
        }
        return 0;
    }
    if (op == 0)
    {
        external174 = 1;
        request_shell174(A174_WM_INIT);
        return 0;
    }
    if (op == 1)
        return pending174 ? &request174 : 0;
    if (op == 4)
    {
        if (external174 && !pending174 && drag == DRAG_NONE)
        {
            for (int i = 0; i < WB_WINDOWS; i++)
                if (win[i].open && win[i].kind == A181_CLOCK)
                {
                    request_shell174(A181_TICK);
                    request174.utility_slot = -1;
                    break;
                }
        }
        return 0;
    }
    if (op == 3)
    {
        external174 = pending174 = 0;
        const char *t = "WDM.DLL unavailable";
        int i = 0;
        while (t[i])
        {
            memory_text[i] = t[i];
            i++;
        }
        memory_text[i] = 0;
        publish();
        return 0;
    }
    if (!pending174 || op != 2)
        return 0;
    pending174 = 0;
    if (request174.op == A232_NET_STEP)
        return 0; /* no output or only the background service advanced */
    if (request174.total_pages)
    {
        free177 = request174.free_pages;
        total177 = request174.total_pages;
        format_memory(free177);
    }
    amiga_wm174 *m = &request174.wm;
    int ox = mx, oy = my, n = m->dirty_slot;
    unsigned old_edges = cursor_edges;
    cursor_edges = request174.cursor_edges;
    Win old = {0};
    if (n >= 0 && n < WB_WINDOWS)
        old = win[n];
    for (int i = 0; i < WB_WINDOWS; i++)
    {
        win[i] = m->win[i];
        order[i] = m->order[i];
    }
    front = m->front;
    mx = m->mx;
    my = m->my;
    selection = m->selection;
    drag = m->drag;
    menu = m->menu;
    hover = m->hover;
    selected_window = m->selected_window;
    screen_top = m->screen_top;
    shell_slot = m->shell_slot;
    shell_caret = clamp(request174.caret, 0, request174.len);
    shell_len = clamp(request174.len, 0, A174_INPUT);
    for (int j = 0; j <= shell_len; j++)
        shell_input[j] = request174.input[j];
    if ((request174.op != A174_MOUSE && request174.op != A181_TICK) || m->shell_opened)
    {
        shell_count = clamp(request174.count, 0, SHELL_ROWS);
        for (int i = 0; i < shell_count; i++)
            for (int j = 0; j <= SHELL_COLS; j++)
                shell_lines[i][j] = request174.lines[i][j];
    }
    if (m->dirty == 1)
        publish();
    else if (m->dirty == 2 && n >= 0 && n < WB_WINDOWS)
        publish_drag(old, win[n], ox, oy);
    else if (m->dirty == A182_DIRTY_CONTENT && n >= 0 && n < WB_WINDOWS)
        publish_content182(win[n], ox, oy);
    else if (m->dirty == A183_DIRTY_ICON && n >= 0 && n < WB_WINDOWS)
        publish_icon183(n, ox, oy);
    else if (m->dirty == A182_DIRTY_CONTEXT && request174.context_slot >= 0)
    {
        int x = request174.context_x, y = request174.context_y;
        publish_region182(x, y, x + (request174.context_new ? 308 : 210), y + 144, ox, oy);
    }
    else if (m->dirty == A174_DIRTY_EDIT_MENU)
    {
        int x = request174.edit_menu_x, y = request174.edit_menu_y;
        publish_region182(x, y, x + A174_EDIT_MENU_W, y + A174_EDIT_MENU_H, ox, oy);
    }
    else if (m->dirty == A174_DIRTY_FOLDER_EDIT)
    {
        int y = clamp(260, screen_top + WB_BAR, WB_BOTTOM - 112);
        publish_region182(242, y + 26, 554, y + 53, ox, oy);
    }
    else if (mx != ox || my != oy || old_edges != cursor_edges)
    {
        erase_cursor(ox, oy);
        cursor();
    }
    unsigned target = request174.environment_target;
    request174.environment_target = 0;
    return (void *)(uintptr_t)target;
}

int retro_wb_start(u16 *surface, volatile u16 *fb, u32 pitch, const u8 *chars, const u8 *rows,
                   u32 free_pages)
{
    if (!surface || !fb || !chars || !rows || pitch < 1600 || (pitch & 1) || pitch > 65536)
        return -1;
    scene = surface;
    screen = fb;
    stride = pitch / 2;
    font_chars = chars;
    font_rows = rows;
    c64_active = 0;
    cursor_edges = 0;
    format_memory(free_pages);
    free177 = free_pages;
    total177 = 0;
    external174 = pending174 = 0;
    defaults();
    mx = 664;
    my = 236;
    previous = 0;
#ifndef REDE_FREESTANDING
    last_click = 0;
#endif
    publish();
    return 0;
}
void retro_wb_mouse(int dx, int dy, u32 buttons, u32 ticks)
{
    if (!scene || !screen)
        return;
    if (c64_active)
    {
        c64_mouse_event191(dx, dy, !basic_running && !basic_wait && !directory_paging385);
        return;
    }
    if(external174&&request174.format_progress){
        int ox=mx,oy=my,y=clamp(260,screen_top+WB_BAR,WB_BOTTOM-112);
        mx=clamp(mx+clamp(dx,-W,W),WB_LEFT,WB_RIGHT-1);my=clamp(my+clamp(dy,-H,H),screen_top,WB_BOTTOM-1);
        if(request174.transfer_progress298&&(buttons&1)&&!(previous&1)&&mx>=470&&mx<557&&my>=y+84&&my<y+106){request174.op=A298_TRANSFER_CANCEL;pending174=1;}
        request174.wm.mx=mx;request174.wm.my=my;previous=buttons&7;erase_cursor(ox,oy);cursor();return;
    }
    if (external174)
    {
        request_shell174(A174_MOUSE);
        request174.dx = dx;
        request174.dy = dy;
        request174.flags = buttons;
        request174.scan = ticks;
        return;
    }
#ifdef REDE_FREESTANDING
    /* Missing or rejected PE: retain a static, safe Workbench with pointer. */
    int ox = mx, oy = my;
    mx = clamp(mx + clamp(dx, -W, W), WB_LEFT, WB_RIGHT - 1);
    my = clamp(my + clamp(dy, -H, H), screen_top, WB_BOTTOM - 1);
    erase_cursor(ox, oy);
    cursor();
#else
    int oldx = mx, oldy = my, dirty = 0, partial = 0;
    Win oldwin = {0}, newwin = {0};
    mx = clamp(mx + clamp(dx, -W, W), WB_LEFT, WB_RIGHT - 1);
    /* During screen dragging the pointer may pull the title back upward. */
    my = clamp(my + clamp(dy, -H, H), drag == DRAG_SCREEN ? WB_MARGIN : screen_top, WB_BOTTOM - 1);
    int wheel = (int)(signed char)(buttons >> 8);
    buttons &= 7;
    u32 press = buttons & ~previous, release = previous & ~buttons;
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
                    int y = v->y + screen_offset(), e = resize_hit(v);
                    raise_window(n);
                    dirty = 1;
                    if (e)
                    {
                        start_window_drag(n, e);
                        id = -1;
                    }
                    else if (scrollbar_press(n))
                    {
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
                        win[n].selected = id;
                    if (id == 6 ||
                        (id == last_id && n == last_window && (u32)(ticks - last_click) <= 50))
                    {
                        open_icon(id);
                        last_id = -1;
                    }
                    else
                    {
                        last_id = id;
                        last_window = n;
                        last_click = ticks;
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
        else if (((buttons | release) & 1) && drag == DRAG_SCROLL)
            dirty |= scrollbar_drag();
        else if (((buttons | release) & 1) && drag >= 0)
        {
            oldwin = win[drag];
            partial = update_window_drag();
            newwin = win[drag];
        }
        if (release & 1)
        {
            drag = DRAG_NONE;
            resize_edges = 0;
        }
    }
    if (wheel && drag == DRAG_NONE && menu < 0)
    {
        int n = hit_window();
        if (n >= 0)
        {
            Win *v = win + n;
            int old = v->sy;
            v->sy = clamp(old - wheel * STEP, 0, scroll_max(v, 1));
            dirty |= old != v->sy;
        }
    }
    my = clamp(my, screen_top, WB_BOTTOM - 1);
    previous = buttons;
    if (dirty)
        publish();
    else if (partial)
        publish_drag(oldwin, newwin, oldx, oldy);
    else if (mx != oldx || my != oldy)
    {
        erase_cursor(oldx, oldy);
        cursor();
    }
#endif
}
