/* Cooperative PE32 client. A single paint pass builds the drawing list and
 * the matching hit regions in z-order. Only the former crosses Ring 3. */
#include "mdi240.h"
#include "../dbasec/geometry272.h"
#include "../dbasec/controls275.h"
#include "project240.h"
#include "../../common/dbwire267.h"
#if APP160_ROLE == 18
#include "dbasew240.h"
#endif
static char message[112];
static void status(const char *s)
{
    copy(message, sizeof message, s);
}
#include "catalog241.h"
#include "dbf240.h"

#include "../wdm/menu243.h"
#include "../wdm/geometry245.h"
typedef wdm_rect245 Rect;
typedef struct
{
    Rect normal;
    int state;
} Child;
typedef struct
{
    Rect area;
    int owner, action, arg, kind;
} Hit;
typedef struct
{
    int pos, max, travel, thumb;
} Axis;
static Child children[CHILDREN];
static int order[CHILDREN], count, selected, collapsed, icon_selected;
static int width, height, owner, menu = -1, menurow, active = -1;
static int drag = -1, dx, dy, last = -1, pending_close;
static unsigned last_tick;
static Axis axis[2];
static Rect clip, view, moveOrigin246;
static Hit hits[512];
static int nhits;
static mdi240 *out;
static run240 runs[2];
static run_control293 *run_controls293[2];
static unsigned run_capacity293[2], run_loaded293[2], run_total293[2];
static unsigned delta_last294[2]; /* last changed ID + 1, across pages */
static unsigned char previews[4][4097];
static int sizes[4];
static const char *const groups[] = {"Forms",   "Programs", "Tables", "Queries",
                                     "Reports", "Graphics", "Misc"};
static const char *const titles[] = {
    "Project 1",  "form1.wfm",   "program1.prg", "Table Designer  -  table1.dbf",
    "query1.qry", "report1.rep", "graphic1.bmp", "readme.txt",
    "About dBASE"};
static const int tabs[] = {0, 60, 137, 196, 262, 328, 400, 453};
static int min(int a, int b)
{
    return a < b ? a : b;
}
static int max(int a, int b)
{
    return a > b ? a : b;
}
static Rect intersect(Rect a, Rect b)
{
    int x = max(a.x, b.x), y = max(a.y, b.y);
    return (Rect){x, y, min(a.x + a.w, b.x + b.w) - x, min(a.y + a.h, b.y + b.h) - y};
}
static int contains(Rect a, int x, int y)
{
    return x >= a.x && x < a.x + a.w && y >= a.y && y < a.y + a.h;
}
static void hit(int x, int y, int w, int h, int action, int arg)
{
    Rect a = intersect((Rect){x, y, w, h}, clip);
    if (a.w > 0 && a.h > 0 && nhits < 512)
        hits[nhits++] = (Hit){a, owner, action, arg, 0};
}
/* The presentation packet is bounded. Drop commands that another opaque
   child will completely cover, preserving mouse targets in Z order. */
static int coverStart246 = -1, compact246;
static int covered246(Rect a);
static void box(int x, int y, int w, int h, int color, int style)
{
    Rect a = intersect((Rect){x, y, w, h}, clip);
    if (a.w < 1 || a.h < 1 || out->count >= MDI_COMMANDS || covered246(a))
        return;
    if (a.w < 4 || a.h < 4 || a.w < w || a.h < h)
        style = 0;
    out->items[out->count++] = (draw240){a.x, a.y, a.w, a.h, color, style};
}
static void fill(int x, int y, int w, int h, int color)
{
    box(x, y, w, h, color, 0);
}
static void label(int x, int y, int w, const char *s, int color)
{
    if (y < clip.y || y + 16 > clip.y + clip.h || x >= clip.x + clip.w ||
        out->count >= MDI_COMMANDS)
        return;
    while (*s && x < clip.x)
    {
        s++;
        x += 6;
        w -= 6;
    }
    w = min(w, clip.x + clip.w - x);
    unsigned n = length(s) + 1;
    if (!*s || w <= 0 || out->used + n > MDI_TEXT || covered246((Rect){x, y, w, 16}))
        return;
    out->items[out->count++] = (draw240){x, y, w, 16, color, 4 + out->used};
    copy(out->text + out->used, n, s);
    out->used += n;
}
#include "control242.h"
#include "cells242.h"
static void folder(int x, int y)
{
    fill(x, y, 7, 3, INK);
    fill(x, y + 2, 16, 10, INK);
    fill(x + 1, y + 1, 5, 3, GOLD);
    fill(x + 1, y + 3, 14, 8, GOLD);
    fill(x + 1, y + 4, 14, 1, WHITE);
}
static void file_icon(int x, int y, int id)
{
    static const int colors[] = {BLUE, TEAL, 0x3468, 0x7810, 0x98a0, 0xb0f2, SHADOW};
    fill(x + 2, y + 2, 30, 34, SHADOW);
    fill(x, y, 30, 34, INK);
    fill(x + 1, y + 1, 28, 32, WHITE);
    fill(x + 3, y + 4, 24, 7, colors[id]);
    if (id == 0)
    {
        box(x + 6, y + 16, 18, 11, FACE, 1);
    }
    else if (id == 2)
    {
        for (int i = 0; i < 4; i++)
            fill(x + 3, y + 12 + i * 5, 24, 1, TEAL);
        for (int i = 0; i < 4; i++)
            fill(x + 3 + i * 8, y + 12, 1, 16, TEAL);
    }
    else if (id == 5)
    {
        fill(x + 5, y + 14, 10, 11, GOLD);
        fill(x + 12, y + 20, 12, 10, TEAL);
    }
    else
        for (int i = 0; i < 3; i++)
            fill(x + 5, y + 15 + i * 5, i == 2 ? 12 : 20, 2, colors[id]);
}
static int motion243, treeWidth243 = 147, treeMax243, splitOrigin243;
#include "geometry245.h"
static int covered246(Rect a)
{
    if (coverStart246 < 0)
        return 0;
    for (int k = coverStart246; k < count; k++)
    {
        Rect r = frames246[order[k]];
        if (a.x >= r.x && a.y >= r.y && a.x + a.w <= r.x + r.w && a.y + a.h <= r.y + r.h)
            return 1;
    }
    return 0;
}
static int ICON_PAGE = 8;
static void TTreeList(int x, int y, int h, int w)
{
    box(x, y, w, h, WHITE, 2);
    fill(x + 9, y + 10, 11, 11, INK);
    fill(x + 10, y + 11, 9, 9, WHITE);
    fill(x + 11, y + 15, 7, 1, INK);
    if (collapsed)
        fill(x + 14, y + 12, 1, 7, INK);
    folder(x + 26, y + 9);
    label(x + 48, y + 7, w - 52, projectTitle247, INK);
    hit(x, y, w, 29, TREE, 0);
    if (collapsed)
        return;
    for (int i = 0; i < 7; i++)
    {
        int t = y + 31 + i * 25;
        fill(x + 15, t - 10, 1, 22, SHADOW);
        fill(x + 15, t + 11, 13, 1, SHADOW);
        folder(x + 31, t + 5);
        if (i == selected)
            fill(x + 50, t + 1, w - 55, 20, NAVY);
        label(x + 54, t + 3, w - 57, groups[i], i == selected ? WHITE : INK);
        hit(x + 24, t, w - 28, 24, CATEGORY, i);
    }
}
static int lastIcon241 = -1;
static void TIconList(int x, int y, int w, int h)
{
    Group241 *g = catalog + selected;
    int cols = max(1, (w - 20) / 110);
    ICON_PAGE = cols * max(1, (h - 67) / 89);
    g->page = g->index / ICON_PAGE;
    int total = (g->count + ICON_PAGE - 1) / ICON_PAGE;
    g->page = limit(g->page, 0, max(0, total - 1));
    box(x + 6, y + 30, w - 12, h - 37, WHITE, 2);
    hit(x + 8, y + 32, w - 16, h - 41, LIST_AREA, 0);
    if (!g->count)
        label(x + 25, y + 52, w - 45, "Right-click to add or create a file.", SHADOW);
    for (int k = 0; k < ICON_PAGE; k++)
    {
        int i = g->page * ICON_PAGE + k;
        if (i >= g->count)
            break;
        int a = x + 12 + (k % cols) * 110, b = y + 38 + (k / cols) * 89;
        char name[13];
        short241(name, g->entries[i].path);
        if (equal(g->entries[i].path, fatnames[selected]))
            copy(name, 13, files[selected]);
        file_icon(a + 39, b + 11, selected);
        if (icon_selected && g->index == i)
            fill(a + 2, b + 52, 105, 20, NAVY);
        label(a + 55 - (int)length(name) * 3, b + 54, 99, name,
              icon_selected && g->index == i ? WHITE : INK);
        hit(a, b, 109, 77, ICON, i);
    }
    if (total > 1)
    {
        button(x + w - 113, y + h - 36, 46, 24, "<", LIST_PAGE, -1);
        button(x + w - 63, y + h - 36, 46, 24, ">", LIST_PAGE, 1);
        char pages[32], v[12];
        digits(pages, g->page + 1);
        append(pages, sizeof pages, " / ");
        digits(v, total);
        append(pages, sizeof pages, v);
        label(x + 18, y + h - 32, 100, pages, INK);
    }
}
static void TTabWidget(int x, int y, int w, int h)
{
    int wrap = w < tabs[7] ? 24 : 0;
    box(x, y + 22 + wrap, w, h - 22 - wrap, FACE, 1);
    for (int i = 0; i < 7; i++)
    {
        int second = wrap && i >= 4;
        int a = x + tabs[i] - (second ? tabs[4] : 0), tw = tabs[i + 1] - tabs[i],
            chosen = i == selected;
        int ty = y + (second ? wrap : 0);
        box(a, ty + (chosen ? 0 : 3), tw, chosen ? 26 : 21, chosen ? WHITE : FACE, 1);
        label(a + 6, ty + (chosen ? 4 : 6), tw - 9, groups[i], chosen ? NAVY : INK);
        hit(a, ty, tw, 25, CATEGORY, i);
    }
    TIconList(x, y + wrap, w, h - wrap);
}
#if APP160_ROLE == 17
static void drawProjectPath259(int, int, int);
#endif
static void project(int x, int y, int w, int h)
{
#if APP160_ROLE == 17
    drawProjectPath259(x, y, w);
    y += 31;
    h -= 31;
#endif
    treeMax243 = w - 23 - 272;
    int tw = limit(treeWidth243, 109, treeMax243), sx = x + 8 + tw;

    TTreeList(x + 8, y + 9, h - 48, tw);
    box(sx + 1, y + 9, 5, h - 48, FACE, motion243 == SPLIT243 ? 2 : 1);
    for (int j = -2; j < 3; j++)
        fill(sx + 2, y + h / 2 + j * 4, 2, 2, SHADOW);
    hit(sx, y + 9, 7, h - 48, SPLIT243, 0);
    TTabWidget(sx + 7, y + 9, w - tw - 23, h - 48);
    char info[90];
    digits(info, catalog[selected].count);
    append(info, sizeof info, catalog[selected].count == 1 ? " file" : " files");
#if APP160_ROLE == 17
    int compact = w < 544;
    int bw = compact ? 73 : 109;
    int bx = x + w - 102 - 3 * (bw + 5);
    int by = y + h - 34;
    button(bx, by, bw, 26, compact ? "New" : "New Project", PROJECT_FILE261, 1);
    button(bx + bw + 5, by, bw, 26, compact ? "Open" : "Open Project", PROJECT_FILE261, 0);
    button(bx + 2 * (bw + 5), by, bw, 26, "Save As...", PROJECT_FILE261, 2);
    if (!selected)
    {
        int space = min(112, bx-x-12);
        button(x+7, by, space, 26, space < 92 ? "Design" : catalog[0].count ? "Design F4" : "New Form F4", DESIGN_FORM273, 0);
        label(x+14+space, by+4, bx-x-space-18, info, INK);
    }
    else
    {
        if (bx - x >= 206)
            append(info, sizeof info, "   |   F2 Run   F5 Edit");
        label(x + 10, y + h - 30, bx - x - 13, info, INK);
    }
#else
    append(info, sizeof info,
           w >= 555 ? "   |   F2 Run   F5 Edit   Ins New   Del Delete"
                    : "   |   Right-click for options");
    label(x + 12, y + h - 30, w - 130, info, INK);
#endif
    button(x + w - 102, y + h - 34, 94, 26,
           selected < 2    ? "Run"
           : selected == 2 ? "View"
                           : "Open",
           RUN_FILE242, selected);
}
static const char *const type_names[] = {"Character", "Numeric", "Float", "Date", "Logical", "Memo"};
_Static_assert(sizeof type_names / sizeof *type_names == sizeof types - 1, "DBF type labels");
static TComboBox typeCombo = {.items = type_names, .count = sizeof types - 1};
static void open_type269(void)
{
    if (schema242.total)
    {
        status("Records present. Only names and indexes can be changed.");
        return;
    }
    typeCombo.highlight = type_id(table.fields[table.row].type);
    typeCombo.open = 1;
}
static void accept_type269(int index)
{
    typeCombo.open = 0;
    if (active == DESIGN && table.col == 1 && index >= 0 && index < typeCombo.count)
        edit_field(types[index], 0);
}
static int type_key269(unsigned c, unsigned sc)
{
    if (sc == 0x48 || sc == 0x50)
    {
        int lastItem = typeCombo.count - 1;
        typeCombo.highlight = limit(typeCombo.highlight + (sc == 0x48 ? -1 : 1), 0, lastItem);
        if (typeCombo.highlight == (sc == 0x48 ? 0 : lastItem))
            out->panel.adapter = sc;
    }
    else if (sc == 0x47 || sc == 0x4f)
        typeCombo.highlight = sc == 0x47 ? 0 : typeCombo.count - 1;
    else if (c == 13 || c == ' ' || c == 9)
    {
        accept_type269(typeCombo.highlight);
        if (c == 9)
            select_cell(table.row, (cursorFlags & 8) ? 0 : 2);
    }
    else if (c == 27 || (sc == 0x3e && !(cursorFlags & 32)))
        typeCombo.open = 0;
    else if (c == 19 || c == 15 || sc == 0x44 || sc == 0x3b || sc == 0x3e)
    {
        typeCombo.open = 0;
        return 0; /* Let the application handle Save, Open, menu, help or close. */
    }
    else
    {
        int index = type_id(c >= 'a' && c <= 'z' ? c - 32 : c);
        if (index >= 0)
            accept_type269(index);
    }
    return 1;
}
static void index_field271(int row, int mask)
{
    if (row < 0 || row >= table.count)
        return;
    select_cell(row, table.col);
    if (!(table.indexes[row] & mask))
    {
        Field *f = &table.fields[row];
        if (f->type == 'M' || (f->type == 'C' && f->width > 100))
        {
            status("Use a non-memo field. Character keys may have up to 100 bytes.");
            return;
        }
        int tags = 0;
        for (int j = 0; j < table.count; j++)
            tags += table.indexes[j] & MDX271;
        if (mask == MDX271 && tags >= TAGS271)
        {
            status("The MDX already contains 47 tags.");
            return;
        }
        if (mask == NDX271)
            for (int j = 0; j < table.count; j++)
                table.indexes[j] &= ~NDX271;
    }
    table.indexes[row] ^= mask;
    table.dirty = 1;
    status("Ctrl+S builds the indexes. MDX: multiple tags. NDX: one field per table.");
}
static void designer(int x, int y, int w, int h)
{
    static const char *const names[] = {"Field name", "Type", "Width", "Dec.", "MDX", "NDX"};
    int a = x + 12, b = y + 12;
    int rows = designRows242 = limit((h - 132) / 21, 4, 21);
    int span = w - 70;
    int columns[] = {0, span * 28 / 100, span * 52 / 100, span * 65 / 100,
                     span * 76 / 100, span * 88 / 100, span};
    table.top = limit(table.top, 0, max(0, table.count - rows));
    if (table.row >= table.top + rows)
        table.top = table.row - rows + 1;
    int extra = (rows - 9) * 21;
    box(a - 2, b - 2, span + 4, 218 + extra, WHITE, 2);
    for (int j = 0; j < 6; j++)
    {
        box(a + columns[j], b, columns[j + 1] - columns[j], 24, FACE, 1);
        label(a + columns[j] + 5, b + 4, columns[j + 1] - columns[j] - 6, names[j], INK);
    }
    for (int k = 0; k < rows; k++)
    {
        int row = table.top + k, t = b + 24 + k * 21;
        if (row >= table.count)
            break;
        Field *f = table.fields + row;
        char len[12], dec[12];
        digits(len, f->width);
        digits(dec, f->dec);
        const char *v[] = {f->name, 0, len, dec};
        for (int j = 0; j < 6; j++)
        {
            int left = a + columns[j], cw = columns[j + 1] - columns[j];
            if (j >= 4)
            {
                int flag = j == 4 ? MDX271 : NDX271;
                int arg = 2 * row + j - 4, u = left + (cw - 15) / 2;
                int disabled = f->type == 'M' || (f->type == 'C' && f->width > 100);
                fill(left, t, cw, 21, row == table.row ? 0xdedf : WHITE);
                box(u, t + 2, 15, 16, disabled || pressed(FIELD_INDEX271, arg) ? FACE : WHITE, 2);
                if (table.indexes[row] & flag)
                    label(u + 4, t + 2, 11, "X", NAVY);
                control_hit(left, t, cw, 21, FIELD_INDEX271, arg, 1);
                continue;
            }
            int chosen = row == table.row && j == table.col;
            if (j == 1)
            {
                combo_field269(&typeCombo, (Rect){left, t, cw - 1, 20}, type_id(f->type),
                               chosen, schema242.total, FIELD, row * 4 + j);
                continue;
            }
            fill(left, t, cw - 1, 20, chosen ? NAVY : row == table.row ? 0xdedf : WHITE);
            fill(left + cw - 1, t, 1, 21, FACE);
            fill(left, t + 20, cw, 1, FACE);
            if (!j && cell.mode == DESIGN && row == cell.index)
                draw_cell242(left, t, cw - 1, 21);
            else
                label(left + 6, t + 2, cw - 10, v[j], chosen ? WHITE : INK);
            hit(left, t, cw, 21, FIELD, row * 4 + j);
        }
    }
    table_bar242(a + span + 7, b, 214 + extra, 0, table.top, table.count, rows);
    b += extra;
    button(a, b + 228, 100, 26, "Add field", ADD, 0);
    button(a + 106, b + 228, 100, 26, "Delete field", REMOVE, 0);
    button(a + w - 142, b + 228, 122, 26, "Save DBF", SAVE, 0);
    char n[32];
    digits(n, table.count);
    append(n, 32, table.dirty ? " fields  *" : " fields");
    label(a + 218, b + 234, w - 360, n, INK);
    label(a, b + 264, w - 24, schema242.total
          ? "F2: Rename    F6: MDX    F7: NDX    Ctrl+S: Save DBF"
          : "F2: Rename    F4: Type    F6: MDX    F7: NDX    Ctrl+S: Save", INK);
    char detail[128];
    display_path241(detail, sizeof detail, 2, opened241[2].path, schema242.local);
    append(detail, sizeof detail,
           schema242.total ? "   |   Level 5   |   Rename / indexes" : "   |   Level 5");
    label(a, b + 284, w - 24, detail, TEAL);
    if (active == DESIGN && typeCombo.open)
        combo_popup269(&typeCombo);
}
#include "widgets275.h"
static void runtime_view(int x, int y, int w, int h, int id)
{
    run240 *r = runs + id;
    if (r->failed)
    {
        label(x + 12, y + 18, w - 24, r->title, 0xb800);
        return;
    }
    if (r->form >= 0)
    {
        /* User controls own the full client area. Do not mask a button
           with the optional interpreter footer on a small form. */
        Rect close = {x + w - 88, y + h - 35, 76, 26};
        Rect log = {x + 9, y + h - 30, w - 104, 16};
        int showClose = w >= 88 && h >= 35, showLog = r->lines && h >= 30;
        Rect client = clip;
        control_hit(x,y,w,h,BUTTON,r->form,1);
        unsigned n=run_total293[id]>RUN_PAGE_SIZE293 ? run_loaded293[id] : (unsigned)r->count;
        const run_control293 *controls=run_total293[id]>RUN_PAGE_SIZE293 ? run_controls293[id] : r->buttons;
        for (unsigned i = 0; i < n; i++)
        {
            Rect b = {x + limit(controls[i].x, 0, DB_PIXEL_MAX272),
                      y + limit(controls[i].y, 0, DB_PIXEL_MAX272),
                      limit(controls[i].w, 1, DB_PIXEL_MAX272),
                      limit(controls[i].h, 1, DB_PIXEL_MAX272)};
            Rect overlap = intersect(b, close);
            if (overlap.w > 0 && overlap.h > 0)
                showClose = 0;
            overlap = intersect(b, log);
            if (overlap.w > 0 && overlap.h > 0)
                showLog = 0;
            clip = intersect(client, b);
            if(clip.w<=0 || clip.h<=0) continue;
            widget_face275(b,controls[i].kind,controls[i].text,controls[i].state,
                           pressed(BUTTON,controls[i].id),1,controls[i].id);
        }
        clip = client;
        if (showClose)
            button(close.x, close.y, close.w, close.h, "Close", RESUME, 0);
        if (showLog)
            label(log.x, log.y, log.w, r->output[r->lines - 1], TEAL);
    }
    else
    {
        box(x + 8, y + 8, w - 16, h - 49, WHITE, 2);
        for (int i = 0; i < r->lines; i++)
            label(x + 17, y + 14 + i * 18, w - 34, r->output[i], INK);
        label(x + 12, y + h - 31, w - 120, r->form == ABORTED_FORM263
            ? "DBRUN  |  Stopped by Ctrl+Break"
            : r->target == DB_HIT267 ? "DBRUN  |  Cached bytecode"
            : r->target == DB_SAVED267 ? "DBRUN  |  Bytecode saved"
            : r->target == DB_EXPLICIT267 ? "DBRUN  |  Saved bytecode"
            : "DBRUN  |  Memory only", TEAL);
        button(x + w - 100, y + h - 35, 92, 26, "Run again", RERUN, id);
    }
}
static void preview(int x, int y, int w, int h, int id)
{
    box(x + 8, y + 8, w - 16, h - 16, WHITE, 2);
    unsigned char *p = previews[id];
    if (sizes[id] < 1)
    {
        label(x + 16, y + 18, w - 32, sizes[id] ? "Preview unavailable" : "Empty file", INK);
        return;
    }
    if (id == 2)
    {
        if (sizes[id] != 3126 || p[0] != 'B' || p[1] != 'M' || p[10] != 54 || p[18] != 32 ||
            p[22] != 32 || p[28] != 24)
        {
            label(x + 16, y + 18, w - 32, "Expected a 32 x 32 RGB bitmap.", INK);
            return;
        }
        /* Bound the preview cost even for a noisy replacement bitmap. */
        unsigned start = out->count;
        for (int j = 0; j < 32; j++)
            for (int i = 0; i < 32;)
            {
                if (out->count - start >= 192)
                {
                    out->count = start;
                    label(x + 16, y + 18, w - 32, "Bitmap too complex for preview.", INK);
                    return;
                }
                unsigned char *c = p + 54 + ((31 - j) * 32 + i) * 3;
                int k = i + 1;
                while (k < 32 && c[0] == c[(k - i) * 3] && c[1] == c[(k - i) * 3 + 1] &&
                       c[2] == c[(k - i) * 3 + 2])
                    k++;
                fill(x + 22 + i * 5, y + 20 + j * 5, (k - i) * 5, 5,
                     (c[2] >> 3) * 2048 + (c[1] >> 2) * 32 + (c[0] >> 3));
                i = k;
            }
        return;
    }
    for (int i = 0; i < 12 && *p; i++)
    {
        char line[80];
        int n = 0;
        while (*p && *p != 10)
        {
            if (n < 79 && *p != 13)
                line[n++] = *p;
            p++;
        }
        if (*p)
            p++;
        line[n] = 0;
        label(x + 18, y + 15 + i * 18, w - 36, line, INK);
    }
}
#include "edit241.h"
static int doc_height246(int id)
{
    return docs247[id - DOC246]->editor.pixel ? 268 : SOURCE_H245;
}
static int quit246;
static int ask246(int);
static const char *name246(int);
static void bring(int id)
{
    int i = 0;
    while (i < count && order[i] != id)
        i++;
    if (i < count)
        for (; i < count - 1; i++)
            order[i] = order[i + 1];
    else
        count++;
    order[count - 1] = active = id;
    bind246(id);
}
static void reveal(int id)
{
    if (children[id].state == 2)
        children[id].state = 1;
    bring(id);
    Rect a = children[id].normal;
    axis[0].pos = max(0, a.x + min(a.w, view.w) - view.w);
    axis[1].pos = max(0, a.y + min(a.h, view.h) - view.h);
}
static void create(int id)
{
    if (!children[id].state)
    {
        int w = id == PROJECT ? 662 : (id == DESIGN || id == VIEWER) ? 598 : 464;
        int h = id == PROJECT ? 389 : id == VIEWER ? 353 : id == DESIGN ? 348 : 310;
        int pos = 18 + count * 32;
        children[id] = (Child){{pos, pos, w, h}, 1};
    }
    reveal(id);
}
#if APP160_ROLE == 17
#define COMMAND_HISTORY285 512u
static struct { unsigned file, generation, index; char text[COMMAND_LINE285]; } command285[COMMAND_HISTORY285];
static unsigned command_head285, command_count285, command_seen285[2], command_gen285[2];
static int command_top285=-1, command_left285, command_rows285=1, command_columns285=1;
static Axis command_axis286[2];
static int command_origin286[2];
static int command_maxcol286(void)
{
    int n=0;
    for(unsigned i=0;i<command_count285;i++)
        n=max(n,(int)length(command285[(command_head285+i)%COMMAND_HISTORY285].text));
    return max(0,n-command_columns285);
}
static void command_pos286(int v,int pos)
{
    int last=v?max(0,(int)command_count285-command_rows285):command_maxcol286();
    pos=limit(pos,0,last);
    if(v)command_top285=pos==last?-1:pos;else command_left285=pos;
}
static void command_bar286(int v,int x,int y,int n,int page,int last,int pos)
{
    Axis *s=command_axis286+v;
    s->max=last;s->pos=pos;s->travel=0;
    if(n<36)return;
    fill(x,y,v?18:n,v?n:18,PAPER);
    arrow243(x,y,COMMAND_SCROLL285,v?0:2,!v,-1);
    arrow243(x+(v?0:n-18),y+(v?n-18:0),COMMAND_SCROLL285,v?1:3,!v,1);
    int track=n-36;
    int size=last?min(track,max(12,track*page/(page+last))):track;
    s->travel=track-size;
    command_origin286[v]=(v?y:x)+18;
    int offset=last?pos*s->travel/last:0;
    s->thumb=command_origin286[v]+offset;
    hit(x+(v?0:18),y+(v?18:0),v?18:track,v?track:18,COMMAND_SCROLL285,4+v);
    int a=x+(v?0:18+offset),b=y+(v?18+offset:0);
    box(a,b,v?18:size,v?size:18,FACE,1);
    if(last&&s->travel)hit(a,b,v?18:size,v?size:18,COMMAND_THUMB286,v);
}
static void command_add285(unsigned file,unsigned index,const char *text)
{
    for(unsigned i=0;i<command_count285;i++){
        unsigned at=(command_head285+i)%COMMAND_HISTORY285;
        if(command285[at].file==file && command285[at].generation==command_gen285[file] && command285[at].index==index){
            copy(command285[at].text,COMMAND_LINE285,text); return;
        }
    }
    if(index<command_seen285[file])return; /* Cleared/evicted lines stay cleared. */
    unsigned at=(command_head285+command_count285)%COMMAND_HISTORY285;
    if(command_count285==COMMAND_HISTORY285){command_head285=(command_head285+1)%COMMAND_HISTORY285;if(command_top285>0)command_top285--;}
    else command_count285++;
    command285[at].file=file;command285[at].generation=command_gen285[file];command285[at].index=index;
    copy(command285[at].text,COMMAND_LINE285,text);
}
static void command_scroll285(int rows,int cols)
{
    int last=max(0,(int)command_count285-command_rows285);
    if(rows){command_top285=limit((command_top285<0?last:command_top285)+rows,0,last);if(command_top285==last)command_top285=-1;}
    command_left285=limit(command_left285+cols,0,command_maxcol286());
}
static void command_fetch285(unsigned file,unsigned start,unsigned total)
{
    if(start>=total || total>COMMAND_MAX285)return;
    out->run=(run240){.action=RUN_LOG285,.file=file,.target=start,.form=-1};
}
static void command_reply285(run240 *r)
{
    unsigned file=r->file, total=r->position.log_total, start=r->target;
    if(file>1||r->failed||total>COMMAND_MAX285||start>total||r->lines<1||
       (unsigned)r->lines>COMMAND_PAGE285||(unsigned)r->lines>total-start)return;
    for(unsigned i=0;i<(unsigned)r->lines;i++)
        command_add285(file,start+i,(const char *)r->output+i*COMMAND_LINE285);
    unsigned end=start+(unsigned)r->lines;
    if(end>command_seen285[file])command_seen285[file]=end;
    command_fetch285(file,end,total);
}
#endif
static void page_fetch293(unsigned file,unsigned next)
{
    out->run=(run240){.action=RUN_PAGE293,.file=file,.target=next,.form=runs[file].form};
    out->run.position.generation=runs[file].position.generation;
    out->run.position.revision294=runs[file].position.revision294;
    out->run.position.base294=runs[file].position.base294;
    out->run.position.delta294=runs[file].position.delta294;
}
static void finish_fetch293(unsigned file)
{
#if APP160_ROLE == 17
    run240 *v=runs+file;
    if(v->position.log_total && v->position.log_total<=COMMAND_MAX285){
        unsigned first=command_seen285[file]?command_seen285[file]-1:0;
        command_fetch285(file,first,v->position.log_total);
    }
#else
    (void)file;
#endif
}
static void clear_controls293(unsigned file)
{
    free261(run_controls293[file]);run_controls293[file]=0;
    run_capacity293[file]=run_loaded293[file]=run_total293[file]=0;
    delta_last294[file]=0;
    runs[file].position.revision294=0;
}
static void page_error293(unsigned file)
{
    clear_controls293(file);
    runs[file].failed=1;runs[file].count=0;
    copy(runs[file].title,64,"Cannot load all form components");
    status(runs[file].title);
}
/* A delta only replaces existing IDs. Topology changes use a full snapshot.
 * Check all records before writing; no intermediate page is painted. */
static int apply_delta294(unsigned f,const run240 *r)
{
    run240 *v=runs+f;
    unsigned total=v->position.control_total293;
    run_control293 *controls=total>RUN_PAGE_SIZE293?run_controls293[f]:v->buttons;
    unsigned positions[RUN_PAGE_SIZE293],last=delta_last294[f];
    if((total>RUN_PAGE_SIZE293 && (!controls || run_loaded293[f]!=total)) ||
       (total<=RUN_PAGE_SIZE293 && (unsigned)v->count!=total) ||
       (unsigned)r->count>RUN_PAGE_SIZE293)return 0;
    for(int i=0;i<r->count;i++){
        unsigned id=r->buttons[i].id,lo=0,hi=total;
        if(id<last || id>=DB_GUI_OBJECTS293 || r->buttons[i].kind>=TYPES275)return 0;
        while(lo<hi){unsigned mid=lo+(hi-lo)/2;if(controls[mid].id<id)lo=mid+1;else hi=mid;}
        if(lo==total || controls[lo].id!=id)return 0;
        positions[i]=lo;last=id+1;
    }
    for(int i=0;i<r->count;i++){controls[positions[i]]=r->buttons[i];controls[positions[i]].text[47]=0;}
    delta_last294[f]=last;
    return 1;
}
static int delta_header294(const run240 *r,unsigned start)
{
    unsigned changes=r->position.changes294;
    return r->position.delta294==1 && r->position.revision294 && r->position.base294 &&
        r->position.revision294!=r->position.base294 && changes<=r->position.control_total293 &&
        r->position.control_total293<=DB_FORM_COMPONENTS293 && start<=changes &&
        (unsigned)r->count==(unsigned)min(RUN_PAGE_SIZE293,changes-start) &&
        r->position.control_next293==start+(unsigned)r->count;
}
static void page_reply293(const run240 *r)
{
    unsigned f=r->file;
    if(f>1)return;
    run240 *v=runs+f;
    if(v->position.delta294 || r->position.delta294){
        unsigned start=v->position.control_next293;
        if(r->failed || v->failed || !v->position.delta294 || r->form!=v->form ||
           r->position.generation!=v->position.generation || r->position.revision294!=v->position.revision294 ||
           r->position.base294!=v->position.base294 || r->position.changes294!=v->position.changes294 ||
           r->position.control_total293!=v->position.control_total293 || r->target!=start ||
           start>=v->position.changes294 || !delta_header294(r,start) || !apply_delta294(f,r)){
            page_error293(f);return;
        }
        v->position.control_next293=r->position.control_next293;
        if(v->position.control_next293<v->position.changes294)page_fetch293(f,v->position.control_next293);
        else finish_fetch293(f);
        return;
    }
    if(r->failed || r->form!=v->form || r->position.generation!=v->position.generation ||
       r->position.control_total293!=run_total293[f] || r->target!=v->position.control_next293 ||
       r->position.revision294!=v->position.revision294 || r->position.base294 || r->position.changes294 ||
       !run_controls293[f] || run_loaded293[f]>=run_total293[f] ||
       r->count<=0 || (unsigned)r->count!= (unsigned)min(RUN_PAGE_SIZE293,run_total293[f]-run_loaded293[f]) ||
       r->position.control_next293<=r->target || r->position.control_next293>DB_GUI_OBJECTS293) {
        page_error293(f);return;
    }
    for(int i=0;i<r->count;i++) {
        unsigned id=r->buttons[i].id;
        if(id<r->target || id>=r->position.control_next293 || (i && id<=r->buttons[i-1].id) || r->buttons[i].kind>=TYPES275) {
            page_error293(f);return;
        }
    }
    for(int i=0;i<r->count;i++)run_controls293[f][run_loaded293[f]++]=r->buttons[i];
    v->position.control_next293=r->position.control_next293;
    if(run_loaded293[f]<run_total293[f])page_fetch293(f,v->position.control_next293);
    else finish_fetch293(f);
}
static void received(run240 *r)
{
    int file = r->file;
    if (file < 0 || file > 1)
        return;
    run240 *v = runs + file;
    int fresh = v->failed || v->form != r->form ||
                v->position.generation != r->position.generation;
    int setLeft = fresh || v->position.left != r->position.left;
    int setTop = fresh || v->position.top != r->position.top;
    if(r->position.delta294){
        delta_last294[file]=0;
        if(fresh || r->failed || r->form<0 || r->position.base294!=v->position.revision294 ||
           r->position.control_total293!=v->position.control_total293 || !delta_header294(r,0) ||
           (v->position.delta294 && v->position.control_next293!=v->position.changes294) ||
           !apply_delta294(file,r)) {page_error293(file);return;}
        /* Keep the complete small-form model instead of replacing it by a patch. */
        run_control293 saved[RUN_PAGE_SIZE293];
        int oldcount=v->count;
        for(int i=0;i<oldcount;i++)saved[i]=v->buttons[i];
        *v=*r;v->count=oldcount;
        for(int i=0;i<oldcount;i++)v->buttons[i]=saved[i];
    }else *v = *r;
    if (v->failed && !v->title[0])
        copy(v->title, 64, "Cannot start compiler or DBRUN.EXE");
    int id = FORM + file;
    Rect *a = &children[id].normal;
    if (v->form >= 0 && !v->failed)
    {
        /* Outer frame in desktop pixels. Keep a user's drag on each axis
           until the VM actually changes that property. */
        if (setLeft)
            a->x = limit(v->position.left, 0, DB_PIXEL_MAX272);
        if (setTop)
            a->y = limit(v->position.top, 0, DB_PIXEL_MAX272);
        a->w = limit(v->width, 1, DB_PIXEL_MAX272);
        a->h = limit(v->height, 1, DB_PIXEL_MAX272);
        if (fresh && children[id].state == 1)
            reveal(id);
    }
    else
    {
        a->w = 464;
        a->h = 310;
    }
    status(v->form == ABORTED_FORM263 ? "DBRUN.EXE   |   Stopped by Ctrl+Break"
           : v->failed      ? "Interpreter error"
           : v->form >= 0 ? "DBRUN.EXE   |   Form running"
                          : "DBRUN.EXE   |   Program finished");
    if(v->position.delta294){
        if(v->position.control_next293<v->position.changes294)page_fetch293(file,v->position.control_next293);
        else finish_fetch293(file);
        return;
    }
    unsigned total=v->position.control_total293;
    if(!total && v->count>0)total=(unsigned)v->count; /* older small replies */
    if(v->failed || v->form<0) {clear_controls293(file);finish_fetch293(file);return;}
    if(v->count<0 || (unsigned)v->count>RUN_PAGE_SIZE293 || total>DB_FORM_COMPONENTS293 || total<(unsigned)v->count) {
        page_error293(file);return;
    }
    if(v->position.base294 || v->position.changes294){page_error293(file);return;}
    for(int i=0;i<v->count;i++){
        unsigned id=v->buttons[i].id;
        if(id>=DB_GUI_OBJECTS293 || v->buttons[i].kind>=TYPES275 ||
           (i && id<=v->buttons[i-1].id) ||
           (total>RUN_PAGE_SIZE293 && id>=v->position.control_next293)){
            page_error293(file);return;
        }
        v->buttons[i].text[47]=0;
    }
    if(total<=RUN_PAGE_SIZE293) {
        if(total!=(unsigned)v->count){page_error293(file);return;}
        unsigned rev=v->position.revision294;
        clear_controls293(file);v->position.revision294=rev;finish_fetch293(file);return;
    }
    if((unsigned)v->count!=RUN_PAGE_SIZE293 || !v->position.control_next293 || v->position.control_next293>DB_GUI_OBJECTS293) {page_error293(file);return;}
    if(total>run_capacity293[file]) {
        run_control293 *a=resize261(run_controls293[file],total*sizeof *a);
        if(!a){page_error293(file);return;}
        run_controls293[file]=a;run_capacity293[file]=total;
    }
    run_total293[file]=total;run_loaded293[file]=0;
    for(int i=0;i<v->count;i++)run_controls293[file][run_loaded293[file]++]=v->buttons[i];
    page_fetch293(file,v->position.control_next293);
}
static void request(unsigned file, unsigned action, unsigned target)
{
    if (action == RUN_STOP || action == RUN_OPEN) clear_controls293(file);
    if (action == RUN_OPEN){
        runs[file].form = -1; /* A restarted VM can reuse object generations. */
#if APP160_ROLE == 17
        command_gen285[file]++; command_seen285[file]=0;
#endif
    }
    out->run = (run240){.action = action, .file = file, .target = target, .form = -1};
    if(action==RUN_OPEN)copy(out->run.path, sizeof out->run.path, opened241[file].path);
    else if(action==RUN_CLICK || action==RUN_RESUME){
        run240 *v=runs+file;
        if(!v->failed && (run_total293[file]<=RUN_PAGE_SIZE293 || run_loaded293[file]==run_total293[file]) &&
           (!v->position.delta294 || v->position.control_next293==v->position.changes294))
            out->run.position.revision294=v->position.revision294;
    }
#if APP160_ROLE == 18 && (!defined(REDE_BC267) || defined(REDE_DBRUN267))
    if (action != RUN_STOP)
    {
        interpret(&out->run);
        received(&out->run);
        while(out->run.action==RUN_PAGE293){
            interpret(&out->run);
            run240 reply=out->run;out->run.action=0;page_reply293(&reply);
        }
    }
    out->run.action = 0;
#endif
}
static void close_child(int id);
static void paint247(const char *path, int fresh)
{
    if (!valid241(5, path))
    {
        status("Select an image.");
        return;
    }
    out->run.action = RUN_PAINT247;
    out->run.file = fresh;
    copy(out->run.path, PATH241, path);
    copy((char *)out->run.output, sizeof out->run.output, projectName241);
    status("Opening Paint ...");
}
static void open_path241(int id, const char *path)
{
#ifdef REDE_DBRUN267
    if (id == 0 || id == 1)
    {
        if (path != opened241[id].path)
            copy(opened241[id].path, PATH241, path);
        const char *name = path;
        for (const char *p = path; *p; p++)
            if (*p == '/') name = p + 1;
        copy(fileTitles241[id], 48, name);
        create(id + FORM);
        request(id, RUN_OPEN, COMMAND268);
        return;
    }
#endif
    if (id == 5)
    {
        paint247(path, 0);
        return;
    }
    if (!*path)
    {
        status("No file selected. Use File > New or right-click to add.");
        return;
    }
#if APP160_ROLE == 18 && !defined(REDE_BC267)
    /* The directly launched interpreter owns one VM. DBIDE starts a fresh
       process per document instead. */
    if (id < 2)
        close_child(id ? FORM : PROGRAM);
#endif
    if (id == 2)
    {
        if (children[VIEWER].state && equal(viewer.path, path))
        {
            if (viewer.dirty)
            {
                reveal(VIEWER);
                status("Apply or discard the record first.");
                return;
            }
            close_child(VIEWER);
        }
        if (children[DESIGN].state)
        {
            if (equal(opened241[2].path, path))
            {
                reveal(DESIGN);
                return;
            }
            if (table.dirty)
            {
                status("Save or close the current table first.");
                reveal(DESIGN);
                return;
            }
            close_child(DESIGN);
        }
        if (!load_table(path))
            return;
    }
    if (path != opened241[id].path)
        copy(opened241[id].path, PATH241, path);
    char name[13];
    short241(name, path);
    copy(fileTitles241[id], 48, id == 2 ? "Table Designer  -  " : "");
    append(fileTitles241[id], 48, name);
    if (id > 2)
    {
        int local;
        int n = read_data241(id, path, previews[id - 3], sizeof previews[0] - 1, &local, id != 5);
        sizes[id - 3] = n;
        previews[id - 3][max(n, 0)] = 0;
        status(n < 0 ? "Preview unavailable." : "Read-only preview");
    }
    create(id + 1);
    if (id < 2)
        request(id, RUN_OPEN, 0);
}
static void open_file(int id)
{
    open_path241(id, chosen241(id));
}
static void close_child(int id)
{
    if (id < 0 || !children[id].state)
        return;
    if (document246(id) && ask246(id))
        return;
    if (id == VIEWER && viewer.dirty)
    {
        viewerAsk = 1;
        viewerAfter = 7;
        return;
    }
    if (id == DESIGN && table.dirty)
    {
        pending_close = CLOSE;
        return;
    }
    if (id == FORM || id == PROGRAM)
        request(id - FORM, RUN_STOP, 0);
    if (id == DESIGN)
    {
        newTable246 = 0;
        release_files271(&schema242);
    }
    if (id == VIEWER)
    {
        discard_memos270();
        clear_order271();
        release_files271(&db242);
    }
    if (document246(id))
    {
        release247(id - DOC246);
    }
    children[id].state = 0;
    int j = 0;
    for (int i = 0; i < count; i++)
        if (order[i] != id)
            order[j++] = order[i];
    count = j;
    active = count ? order[count - 1] : -1;
    for (int k = count - 1; k >= 0; k--)
        if (children[order[k]].state != 2)
        {
            active = order[k];
            break;
        }
    bind246(active);
    status("Ready");
}
static const char *caption(int id)
{
    if (id == COMMAND285) return "Command Window";
    if (id == PROJECT)
        return projectTitle247;
    if (document246(id))
        return name246(id);
    if ((id == FORM || id == PROGRAM) && runs[id - FORM].form >= 0 && !runs[id - FORM].failed &&
        runs[id - FORM].title[0])
        return runs[id - FORM].title;
    if (id >= FORM && id <= MISC)
        return fileTitles241[id - FORM];
    return id == VIEWER ? viewer.title : titles[id];
}
static void draw_child(int id, Rect a)
{
    owner = id;
    clip = view;
    int x = a.x, y = a.y, w = a.w, h = a.h;
    fill(x + 3, y + 3, w, h, 0x4208);
    box(x, y, w, h, FACE, 1);
    hit(x, y, w, h, ACTIVATE, 0);
    if (id != PROJECT && resizable246(id) && children[id].state == 1)
        grip245(a);
    if (id == PROJECT && children[id].state == 1)
    {
        projectFrame245 = a;
        grip245(a);
    }
    /* Even a very small pixel form must not paint or receive title-bar
       hits beyond its frame. */
    clip = intersect(view, a);
    fill(x + 3, y + 3, w - 6, 21, id == active ? NAVY : SHADOW);
    label(x + 26, y + 5, w - 98, caption(id), WHITE);
    hit(x + 3, y + 3, w - 68, 21, TITLE, 0);
    title_items242(id, a);
    if (children[id].state == 2)
        return;
    x += 3;
    y += 24;
    w -= 6;
    h -= 27;
    clip = intersect(view, (Rect){x, y, w, h});
    if (clip.w <= 0 || clip.h <= 0)
        return;
    if (compact246 && active != id && (compact246 == 2 || document246(id)))
    {
        label(x + 12, y + 10, w - 24, "Click to activate", SHADOW);
        return;
    }
    if (document246(id))
    {
        bind246(id);
        draw_edit241(a.x, a.y, a.w, a.h);
    }
#if APP160_ROLE == 17
    else if (id == COMMAND285)
    {
        int tw=max(1,w-28),th=max(1,h-57);
        box(x+5,y+5,tw,th,WHITE,2);
        command_rows285=max(1,(th-8)/17);
        command_columns285=max(1,(tw-12)/7);
        int last=max(0,(int)command_count285-command_rows285);
        int top=command_top285<0?last:limit(command_top285,0,last);
        command_left285=limit(command_left285,0,command_maxcol286());
        Rect saved=clip;
        clip=intersect(clip,(Rect){x+8,y+7,tw-6,th-4});
        for(int i=0;i<command_rows285 && top+i<(int)command_count285;i++){
            const char *s=command285[(command_head285+top+i)%COMMAND_HISTORY285].text;
            label(x+11,y+9+i*17,tw-12,s+min(command_left285,(int)length(s)),INK);
        }
        if(!command_count285)label(x+11,y+9,tw-12,"Program output appears here.",SHADOW);
        clip=saved;
        command_bar286(0,x+5,y+5+th,tw,command_columns285,command_maxcol286(),command_left285);
        command_bar286(1,x+5+tw,y+5,th,command_rows285,last,top);
        box(x+5+tw,y+5+th,18,18,FACE,1);
        button(x+6,y+h-30,55,24,"Clear",COMMAND_CLEAR285,0);
    }
#endif
    else if (id == PROJECT)
        project(x, y, w, h);
    else if (id == VIEWER)
        draw_viewer242(x, y, w, h);
    else if (id == DESIGN)
        designer(x, y, w, h);
    else if (id == FORM || id == PROGRAM)
        runtime_view(x, y, w, h, id - FORM);
    else if (id == HELP)
    {
        label(x + 18, y + 20, w - 36, "dBASE Project Manager   |   ReactOS DE 254", NAVY);
        label(x + 18, y + 56, w - 36,
              "Tables: Run to view, Edit to design. F2 renames. Ctrl+S saves.", INK);
        label(x + 18, y + 82, w - 36, "Drag a title to move a child. Double-click to maximize.",
              INK);
        label(x + 18, y + 108, w - 36, "Use the wheel or drag the scrollbars to pan the desktop.",
              INK);
        label(x + 18, y + 134, w - 36,
              "Project files on C:/ override the samples on D:/WIN32/PROJECT.", INK);
        button(x + w - 100, y + h - 40, 85, 27, "OK", CLOSE, 0);
    }
    else
        preview(x, y, w, h, id - QUERY);
}
static void scrollbar(int v)
{
    Axis *s = axis + v;
    int x = view.x + (v ? view.w : 0), y = view.y + (v ? 0 : view.h), n = v ? view.h : view.w;
    if (n < 50)
        return;
    fill(x, y, v ? 16 : n, v ? n : 16, PAPER);
    button(x, y, 16, 16, v ? "^" : "<", SCROLL, 2 * v);
    button(x + (v ? 0 : n - 16), y + (v ? n - 16 : 0), 16, 16, v ? "v" : ">", SCROLL, 2 * v + 1);
    int size = max(14, (n - 32) * n / (n + s->max));
    s->travel = n - 32 - size;
    int pos = s->max ? s->pos * s->travel / s->max : 0;
    s->thumb = (v ? y : x) + 16 + pos;
    hit(x + (v ? 0 : 16), y + (v ? 16 : 0), v ? 16 : n - 32, v ? n - 32 : 16, SCROLL, 4 + v);
    if (s->max)
    {
        int a = x + (v ? 0 : 16 + pos), b = y + (v ? 16 + pos : 0);
        box(a, b, v ? 16 : size, v ? size : 16, FACE, 1);
        hit(a, b, v ? 16 : size, v ? size : 16, THUMB, v);
    }
}
#include "menus243.h"
#include "viewer242.h"
#include "manage241.h"
#include "documents246.h"
#include "input243.h"
static void paint(void)
{
    out->count = out->used = 0;
    nhits = 0;
    view = (Rect){4, 45, max(1, width - 24), max(1, height - 85)};
    Rect full = {4, 23, width - 8, height - 27};
    owner = -1;
    clip = full;
    fill(4, 23, full.w, full.h, FACE);
    fill(4, 45, view.w, view.h, DESK);
    int right = 0, bottom = 0;
    for (int i = 0; i < count; i++)
    {
        Child c = children[order[i]];
        if (c.state == 3)
        {
            right = max(right, min_width246(order[i]));
            bottom = max(bottom, min_height246(order[i]));
        }
        if (c.state == 1)
        {
            right = max(right, c.normal.x + c.normal.w + 3);
            bottom = max(bottom, c.normal.y + c.normal.h + 3);
        }
    }
    axis[0].max = max(0, right - view.w);
    axis[1].max = max(0, bottom - view.h);
    for (int i = 0; i < 2; i++)
        axis[i].pos = limit(axis[i].pos, 0, axis[i].max);
    int mini = 0;
    projectFrame245 = (Rect){0};
    for (int i = 0; i < count; i++)
    {
        int id = order[i];
        Child c = children[id];
        Rect a = c.normal;
        a.x += view.x - axis[0].pos;
        a.y += view.y - axis[1].pos;
        if (c.state == 3)
        {
            a = view;
            a.w = max(view.w, min_width246(id));
            a.h = max(view.h, min_height246(id));
            a.x -= min(axis[0].pos, a.w - view.w);
            a.y -= min(axis[1].pos, a.h - view.h);
        }
        if (c.state == 2)
        {
            int per = max(1, view.w / 180);
            a = (Rect){view.x + (mini % per) * 180, view.y + view.h - 28 * (1 + mini / per), 178,
                       27};
            mini++;
        }
        frames246[id] = a;
    }
    /* A pathological set of dense source files or noisy bitmaps must
       never displace the active window, its menus or an unsaved prompt. */
    unsigned baseCount = out->count, baseUsed = out->used;
    for (compact246 = 0; compact246 <= 2; compact246++)
    {
        out->count = baseCount;
        out->used = baseUsed;
        nhits = 0;
        for (int i = 0; i < count; i++)
        {
            int id = order[i];
            coverStart246 = i + 1;
            Rect a = intersect(view, frames246[id]);
            if (a.w <= 0 || a.h <= 0 || covered246(a))
                continue;
            /* Reserve capacity for the foreground and menus even with
               dozens of thin slivers of background windows. */
            if (compact246 == 2 && i < count - 18 && id != active)
            {
                clip = view;
                owner = id;
                box(a.x, a.y, a.w, a.h, FACE, 0);
                hit(a.x, a.y, a.w, a.h, ACTIVATE, 0);
                continue;
            }
            draw_child(id, frames246[id]);
        }
        coverStart246 = -1;
        /* Leave room for the file picker, its tree, file icons and popup. */
        int picker = dialog241 == EDITOR_SAVE252;
        if (out->count < MDI_COMMANDS - (picker ? 680u : 175u) &&
            out->used < MDI_TEXT - (picker ? 2500u : 1300u) && nhits < 440)
            break;
    }
    bind246(active);
    clip = full;
    owner = -1;
    scrollbar(0);
    scrollbar(1);
    box(5, height - 23, width - 10, 19, FACE, 2);
    label(11, height - 22, width - 22, message, INK);
    draw_menu243(WM_HEAD243, 0, 0, menu, 1);
    if (menu != WM_WINDOW243)
        first247 = 0;
    if (menu >= 0)
    {
        draw_menu243(menu, 0, 0, menurow, 1);
        if (menu == 0 && newMenu246)
            draw_menu243(WM_NEW246, popup243.x + popup243.w - 4, popup243.y, newRow246, 1);
    }
    if (menu != 0)
        newMenu246 = 0;
    if (pending_close)
    {
        nhits = 0;
        int a = max(5, (width - 338) / 2), b = max(24, (height - 102) / 2);
        fill(a + 4, b + 4, 338, 102, SHADOW);
        box(a, b, 338, 102, FACE, 1);
        fill(a + 3, b + 3, 332, 20, NAVY);
        label(a + 10, b + 5, 300, "Table Designer", WHITE);
        char prompt[64];
        copy(prompt, 64, "Save changes to ");
        append(prompt, 64, fileTitles241[2]);
        append(prompt, 64, "?");
        label(a + 14, b + 34, 310, prompt, INK);
        button(a + 15, b + 63, 94, 27, "Save", CONFIRM, 1);
        button(a + 122, b + 63, 94, 27, "Discard", CONFIRM, 2);
        button(a + 229, b + 63, 94, 27, "Cancel", CONFIRM, 0);
    }
#if APP160_ROLE == 17
    if (dialog241 == EDITOR_SAVE252)
    {
        /* Even a dense syntax view must leave space for the modal controls. */
        if (out->count > MDI_COMMANDS - 590 || out->used > MDI_TEXT - 1600)
        {
            out->count = out->used = 0;
            fill(4, 23, full.w, full.h, DESK);
        }
        editorDialog252();
        return;
    }
#endif
    if (!pending_close)
        draw_manage241(full);
    if (sysId >= 0)
        system_menu242(full);
    if (viewerHelp || viewerAsk)
        viewer_dialog242(full);
    draw_text_overlays243(full);
}
static void dispatch(int action, int arg, int x, int y, unsigned tick)
{
    int id = active;
    int tag = (id + 1) * 64 + action;
    int dbl = last == tag && tick - last_tick <= 50;
    last = -1;

    switch (action)
    {
#if APP160_ROLE == 17
    case DOCK_SIZE276: case DOCK_ARROW276: case DOCK_PAGE276: case DOCK_THUMB276:
    case DOCK275: case ROLL275: case TREE275: case EXPAND275: case TREESTEP275:
    case INSPECT275: case PALETTE275: case CHOOSE275: case FIELD275_EDIT:
    case PANEL275: case DOCKSTEP275: case CATEGORY292: case FIELD_DIALOG292:
        dock_action275(action,arg,x,y,dbl,tag,tick);
        break;
    case DESIGN_FORM273:
        design_file273();
        break;
    case DELETE_BUTTON273:
        delete273(edit241.design);
        break;
    case SWITCH273:
        toggle273();
        break;
    case TOOL273:
        tool273(edit241.design, arg);
        break;
    case CANVAS273:
    case WIDGET273:
    case HANDLE273:
        begin273(action, arg, x, y);
        break;
    case PROJECT_FILE261:
        project_dialog247(arg);
        break;
    case PROJECT_PATH259:
        focusPath259(x);
        break;
    case PROJECT_BROWSE259:
        beginFolder259();
        break;
#endif
    case NEW_MENU246:
        menu = 0;
        menurow = 0;
        newMenu246 = 1;
        newRow246 = 0;
        break;
    case NEW_DOC246:
        new_doc246(arg);
        break;
    case OPEN_DOC246:
        open_dialog246();
        break;
    case SAVE_DOC246:
        save_active246();
        break;
    case SAVE_AS246:
        save_as246();
        break;
    case ABOUT246:
        dialog241 = INFO246;
        break;
    case TEXT_ITEM243:
        edit_command246(arg);
        break;
    case EDIT_POS:
        editor_pointer241(x, y, arg);
        break;
    case EDIT_PALETTE:
        edit241.ink = arg;
        break;
    case EDIT_WRITE:
        save_active246();
        break;
    case EDIT_EXEC:
        run_edit241();
        break;
    case TEXT_BAR243:
    case TEXT_TRACK243:
    case TEXT_THUMB243:
#if APP160_ROLE == 17
        if (edit241.design)
            scroll_event273(edit241.design, action, arg, x, y);
        else
#endif
            code_scroll_event243(action, arg, x, y);
        break;
    case DLG_CANCEL:
        close_child(id);
        break;
    case SPLIT243:
        motion243 = SPLIT243;
        splitOrigin243 = x - limit(treeWidth243, 109, treeMax243);
        break;
    case TITLE:
        if (children[id].state == 2)
        {
            if (dbl)
                reveal(id);
            else
            {
                last = tag;
                last_tick = tick;
            }
            break;
        }
        if (dbl)
        {
            children[id].state = children[id].state == 3 ? 1 : 3;
            break;
        }
        last = tag;
        last_tick = tick;
        if (children[id].state == 1)
        {
            drag = id;
            moveOrigin246 = children[id].normal;
            dx = x - children[id].normal.x;
            dy = y - children[id].normal.y;
        }
        break;
    case MINIMIZE:
        if (children[id].state == 2)
        {
            reveal(id);
            break;
        }
        children[id].state = 2;
        for (int i = count - 1; i >= 0; i--)
            if (children[order[i]].state != 2)
            {
                active = order[i];
                bind246(active);
                break;
            }
        break;
    case ZOOM:
        if (children[id].state == 2)
            reveal(id);
        else
            children[id].state = children[id].state == 3 ? 1 : 3;
        break;
    case CLOSE:
        close_child(id);
        break;
    case TREE:
        collapsed = !collapsed;
        break;
    case CATEGORY:
        if (active != PROJECT)
            create(PROJECT);
        collapsed = 0;
        selected = arg;
        icon_selected = 0;
        status(label241(arg));
        break;
    case CTX_ITEM:
        projectAction260(arg);
        break;
    case LIST_AREA:
        icon_selected = 0;
        break;
    case LIST_PAGE:
    {
        Group241 *g = catalog + selected;
        g->page = limit(g->page + arg, 0, max(0, (g->count - 1) / ICON_PAGE));
        g->index = g->page * ICON_PAGE;
        icon_selected = 1;
        break;
    }
    case ICON:
        catalog[selected].index = arg;
        icon_selected = 1;
        if (dbl && lastIcon241 == arg)
            run_file242(selected);
        else
        {
            last = tag;
            lastIcon241 = arg;
            last_tick = tick;
            show_path241(selected);
        }
        break;
    case RERUN:
        open_path241(arg, opened241[arg].path);
        break;
    case OPEN:
        open_file(arg);
        break;
    case HEADER:
        menu = menu == arg ? -1 : arg;
        menurow = -1;
        break;
    case FRAME242:
    case SYSTEM_ITEM242:
        sysId = -1;
        if (arg == WDM_SYSTEM242)
        {
            sysId = id;
            sysAnchor = pressed242.area;
            sysX = limit(sysAnchor.x, 4, max(4, width - 195));
            sysY = sysAnchor.y + sysAnchor.h + 1;
            if (sysY + 102 > height)
                sysY = max(24, sysAnchor.y - 100);
            hot = -1;
            menu = -1;
            break;
        }
        if (arg == WDM_RESTORE242)
        {
            children[id].state = 1;
            reveal(id);
        }
        else if (arg == WDM_MIN242)
            dispatch(MINIMIZE, 0, x, y, tick);
        else if (arg == WDM_MAX242)
            children[id].state = 3;
        else if (arg == WDM_CLOSE242)
            close_child(id);
        break;
    case RUN_FILE242:
        run_file242(arg);
        break;
    case VCONF242:
        record_confirm242(arg);
        break;
    case RECORD242:
        record_action242(arg);
        break;
    case BAR_STEP242:
    case BAR_PAGE242:
    {
        int v = id == VIEWER, top = v ? viewer.top : table.top;
        int n = action == BAR_STEP242
                    ? arg
                    : (y < bars242[v].thumb ? -1 : 1) * (v ? viewer.rows : designRows242);
        scroll_table242(v, top + n);
        break;
    }
    case BAR_GRAB242:
        barGrab = arg;
        barOffset = y - bars242[arg].thumb;
        break;
    case VALUE242:
    {
        static int priorField = -1;
        if (cell.mode != VIEWER || cell.index != arg)
            begin_cell242(VIEWER, arg);
        else if (dbl && priorField == arg)
            edit_key242(1, 0);
        else
            position_cell242(x);
        priorField = arg;
        last = tag;
        last_tick = tick;
    }
    break;
    case FIELD_INDEX271:
        index_field271(arg / 2, arg % 2 ? NDX271 : MDX271);
        break;
    case ORDER271:
        record_action242(10);
        break;
    case FIELD:
        if (cell.mode == DESIGN && cell.index == arg / 4 && !(arg % 4))
        {
            position_cell242(x);
            break;
        }
        if (dbl && arg / 4 == table.row && !table.col && !(arg % 4))
        {
            begin_cell242(DESIGN, arg / 4);
            break;
        }
        last = tag;
        last_tick = tick;
        select_cell(arg / 4, arg % 4);
        if (table.col == 1)
            open_type269();
        break;
    case COMBO_ITEM269:
        if (typeCombo.open)
            accept_type269(arg);
        break;
    case JUMP:
        select_cell(table.row + arg, table.col);
        break;
    case ADD:
        add_field();
        break;
    case REMOVE:
        delete_field();
        break;
    case SAVE:
        save_table();
        break;
    case BUTTON:
        request(id - FORM, RUN_CLICK, arg);
        break;
    case RESUME:
        request(id - FORM, RUN_RESUME, runs[id - FORM].form);
        break;
    case SCROLL:
    {
        int v = arg < 4 ? arg / 2 : arg - 4;
        axis[v].pos += arg < 4 ? (arg % 2 ? 32 : -32)
                               : ((v ? y : x) < axis[v].thumb ? -1 : 1) * (v ? view.h : view.w);
        break;
    }
    case THUMB:
        drag = CHILDREN + arg;
        dx = (arg ? y : x) - axis[arg].thumb;
        break;
#if APP160_ROLE == 17
    case COMMAND_CLEAR285:
        command_head285=command_count285=0;command_top285=-1;command_left285=0;break;
    case COMMAND_SCROLL285:
        if(arg<4)command_scroll285(arg==0?-1:arg==1?1:0,arg==2?-1:arg==3?1:0);
        else if(arg<6){int v=arg-4;Axis *s=command_axis286+v;
            command_pos286(v,s->pos+((v?y:x)<s->thumb?-1:1)*(v?command_rows285:command_columns285));}
        break;
    case COMMAND_THUMB286:
        if(arg>=0&&arg<2){drag=CHILDREN+2+arg;dx=(arg?y:x)-command_axis286[arg].thumb;}
        break;
#endif
    case FOCUS:
        create(arg);
        break;
    case WINDOWS_PAGE247:
        windows247(arg);
        break;
    case TILE246:
        arrange246(1);
        break;
    case CASCADE:
        arrange246(0);
        break;
    case RESTORE:
        for (int i = 0; i < count; i++)
        {
            Child *c = children + order[i];
            c->state = 1;
        }
        axis[0].pos = axis[1].pos = 0;
        break;
    case CONFIRM:
    {
        int intent = pending_close;
        pending_close = 0;
        if (!arg)
        {
            status("Close cancelled");
            break;
        }
        if (arg == 1)
        {
            save_table();
            if (save242.phase)
            {
                save242.after = intent;
                break;
            }
            if (table.dirty)
                break;
        }
        if (intent == EXIT)
        {
            table.dirty = 0;
            dispatch(EXIT, 0, 0, 0, 0);
        }
        else
        {
            table.dirty = 0;
            close_child(DESIGN);
        }
        break;
    }
    case EXIT:
        for (int i = count - 1; i >= 0; i--)
        {
            int d = order[i];
            if (document246(d) && docs247[d - DOC246]->editor.dirty)
            {
                quit246 = 1;
                reveal(d);
                ask246(d);
                return;
            }
        }
        quit246 = 0;
        if (children[VIEWER].state && viewer.dirty)
        {
            reveal(VIEWER);
            viewerAfter = 9;
            viewerAsk = 1;
            break;
        }
        if (children[DESIGN].state && table.dirty)
        {
            pending_close = EXIT;
            reveal(DESIGN);
            break;
        }
        out->panel.mode = 1;
        break;
    }
}
static void down(int x, int y, unsigned ticks)
{
    drag = -1;
    if (dialog241)
    {
        dialog_click241(x, y, ticks);
        return;
    }
    for (int i = nhits - 1; i >= 0; i--)
    {
        Hit t = hits[i];
        if (!contains(t.area, x, y))
            continue;
        if (t.action == MENUITEM || t.action == SUBITEM246)
        {
            if (t.arg < 0)
                return;
            WdmRow243 a = (t.action == MENUITEM ? &popup243 : &submenu246)->rows[t.arg];
            if (!a.enabled)
                return;
            menu = -1;
            newMenu246 = 0;
            dispatch(a.action, a.arg, x, y, ticks);
            return;
        }
        if (menu >= 0 && t.action != HEADER)
        {
            menu = -1;
            return;
        }
        if (t.action == TITLE && t.owner >= 0 && children[t.owner].state == 2)
        {
            int tag = (t.owner + 1) * 64 + TITLE;
            if (last == tag && ticks - last_tick <= 50)
            {
                last = -1;
                reveal(t.owner);
            }
            else
            {
                last = tag;
                last_tick = ticks;
            }
            return;
        }
        if (t.owner >= 0)
            bring(t.owner);
        dispatch(t.action, t.arg, x, y, ticks);
        return;
    }
    menu = -1;
    last = -1;
}
static void key(unsigned c, unsigned sc)
{
    last = -1;
    if (typeCombo.open && type_key269(c, sc))
        return;
    if (sc == 0x52 && (cursorFlags & (32 | 8)) && document246(active))
        c = (cursorFlags & 32) ? 3 : 22;
    if (context243)
    {
        context_key243(c, sc);
        return;
    }
    if (editorHelp243)
    {
        if (c == 13 || c == 27)
            editorHelp243 = 0;
        return;
    }
    if (dialog241)
    {
        dialog_key241(c, sc);
        return;
    }
    if (pending_close)
    {
        if (c == 27 || c == 13 || sc == 0x3c)
            dispatch(CONFIRM, c == 27 ? 0 : 1, 0, 0, 0);
        return;
    }
    if (viewerAsk || viewerHelp)
    {
        if (c == 27 || c == 13)
            record_confirm242(c == 27 || viewerAsk == 2 ? 0 : 1);
        return;
    }
#if APP160_ROLE == 17
    if (pathFocus259 && pathKey259(c, sc))
        return;
#endif
    if (sc == 0x3e && (cursorFlags & 32) && active >= 0)
    {
        if (finish_cell242())
        {
            menu = -1;
            sysId = -1;
            dispatch(FRAME242, WdmMdiEvent242(&framePress, 3, active, 0, 1, 0), 0, 0, 0);
        }
        return;
    }
    if (sysId >= 0)
    {
        if (c == 27)
            sysId = -1;
        else if (sc == 0x48 || sc == 0x50)
        {
            for (int k = 0; k < 4; k++)
            {
                hot = hot < 0 ? (sc == 0x48 ? 3 : 0) : (hot + (sc == 0x48 ? 3 : 1)) % 4;
                wdm_item242 it;
                WdmMdiItem242(&it, sysX, sysY, 0, children[sysId].state, hot, 1);
                if (it.enabled)
                    break;
            }
        }
        else if (c == 13 && hot >= 0)
            dispatch(SYSTEM_ITEM242, hot + 1, 0, 0, 0);
        return;
    }
    if (sc == 0x44)
    {
        menu = menu < 0 ? 0 : -1;
        newMenu246 = menurow = 0;
        return;
    }
    if (menu >= 0)
    {
        if (menu == WM_WINDOW243 && (sc == 0x49 || sc == 0x51))
        {
            windows247(sc == 0x49 ? -1 : 1);
            return;
        }
        int sub = menu == 0 && newMenu246;
        WdmMenu243 *m = sub ? &submenu246 : &popup243;
        int *row = sub ? &newRow246 : &menurow;
        if (c == 27 || (sub && sc == 0x4b))
        {
            if (sub)
                newMenu246 = 0;
            else
                menu = -1;
        }
        else if (!sub && sc == 0x4d && menu == 0 && menurow == 0 && APP160_ROLE == 17)
        {
            newMenu246 = 1;
            newRow246 = 0;
        }
        else if (sc == 0x4b || sc == 0x4d)
        {
            menu = (menu + (sc == 0x4b ? 3 : 1)) % 4;
            newMenu246 = 0;
            build_menu243(&popup243, menu, 0, 0, -1, 1);
            menurow = WdmMenuNext243(&popup243, -1, 1);
        }
        else if (sc == 0x48 || sc == 0x50)
            *row = WdmMenuNext243(m, *row, sc == 0x48 ? -1 : 1);
        else if (c == 13 && *row >= 0 && *row < m->count && m->rows[*row].enabled)
        {
            WdmRow243 a = m->rows[*row];
            menu = -1;
            newMenu246 = 0;
            if (a.action == TEXT_ITEM243 || finish_cell242())
                dispatch(a.action, a.arg, 0, 0, 0);
        }
        return;
    }
    if (APP160_ROLE == 17 && (c == 15 || ((cursorFlags & 32) && sc == 0x18)))
    {
        if (finish_cell242())
            open_dialog246();
        return;
    }
    if (active == VIEWER && sc == 0x3b)
    {
        viewerHelp = 1;
        return;
    }
    if (cell.mode && sc != 0x3b)
    {
        table_key242(c, sc);
        return;
    }
    if (!finish_cell242())
        return;
    if (sc == 0x3b)
    {
        if (document246(active))
            editorHelp243 = 1;
        else if (APP160_ROLE == 17)
            dialog241 = INFO246;
        else
            create(HELP);
        return;
    }
#if APP160_ROLE == 17
    if (document246(active) && edit241.design && edit241.design->field>=0 &&
        field_key275(edit241.design,c,sc))
        return;
    if (sc == 0x3e && active == FORM)
    {
        /* The running form can differ from the current project selection. */
        design_path274(opened241[0].path);
        return;
    }
    if (document246(active) && !edit241.cat && sc == 0x3e)
    {
        if (children[active].state == 2)
        {
            reveal(active);
            if (edit241.design)
                return;
        }
        toggle273();
        return;
    }
    if (document246(active) && children[active].state != 2 && !edit241.cat)
    {
        Form273 *d = edit241.design;
        if (d && sc != 0x3c && (c != 27 || d->adding))
        {
            if (c == 27)
                tool273(d, 0);
            else if (c == 19 || ((cursorFlags & 32) && sc == 0x1f))
                save_active246();
            else if (c == 26 || c == 25)
                edit_command246(c);
            else if (sc == 0x53)
                delete273(d);
            else if (sc == 0x52)
                tool273(d, 1);
            else if (c == 9 && d->count)
                cycle273(d, cursorFlags & 8);
            return;
        }
    }
#endif
#if APP160_ROLE == 17
    if(active==COMMAND285 && children[active].state!=2 && c!=27){
        if(sc==0x48)command_scroll285(-1,0);
        else if(sc==0x50)command_scroll285(1,0);
        else if(sc==0x49)command_scroll285(-command_rows285,0);
        else if(sc==0x51)command_scroll285(command_rows285,0);
        else if(sc==0x4b)command_scroll285(0,-8);
        else if(sc==0x4d)command_scroll285(0,8);
        else if(sc==0x47){command_top285=0;command_left285=0;}
        else if(sc==0x4f)command_top285=-1;
        return;
    }
#endif
    if (c == 27)
    {
        close_child(active);
        return;
    }
    if ((active == PROGRAM || active == FORM) && c == 13 && children[active].state != 2 &&
        !runs[active - FORM].failed && runs[active - FORM].form >= 0)
    {
        /* Keyboard equivalent of Close, also available on very small forms. */
        request(active - FORM, RUN_RESUME, runs[active - FORM].form);
        return;
    }
    if ((active==PROGRAM || active==FORM) && sc==0x3c)
    {
        int kind=active-FORM;
        open_path241(kind,opened241[kind].path);
        if((cursorFlags&32)&&out->run.action==RUN_OPEN)out->run.target=DIRECT267;
        return;
    }
    if (document246(active))
    {
        if (children[active].state == 2)
            return;
        if ((c == 18 || ((cursorFlags & 32) && sc == 0x13)) && edit241.cat < 2)
        {
            clear_includes266(&edit241.sources);
            index243(0);
        }
        else if (c == 19 || ((cursorFlags & 32) && sc == 0x1f))
            dispatch(SAVE_DOC246, 0, 0, 0, 0);
        else if (sc == 0x3c) {
            if((cursorFlags&32) && edit241.cat<2){
                open_path241(edit241.cat,edit241.path);
                if(out->run.action==RUN_OPEN)out->run.target=DIRECT267;
            }else run_edit241();
        }
        else if (c == 26 || c == 25)
            edit_command246(c);
        else if (!edit241.pixel)
            text_input241(c, sc);
        return;
    }
    if (active == DESIGN || active == VIEWER)
    {
        if (active == DESIGN && children[DESIGN].state != 2 && table.count && table.col == 1 &&
            (c == ' ' || c == 13 || sc == 0x3e))
        {
            open_type269();
            return;
        }
        table_key242(c, sc);
        return;
    }
    if (active == PROJECT)
    {
        if (c == 19)
        {
            save_active246();
            return;
        }
#if APP160_ROLE == 17
        if (sc == 0x3e && selected == 0)
        {
            design_file273();
            return;
        }
#endif
        if (sc == 0x53 && icon_selected && catalog[selected].count)
            manage241(3);
        else if (sc == 0x52 && !(cursorFlags & (32 | 8)))
            projectAction260(0);
        else if (sc == 0x3c && catalog[selected].count) {
            manage241(4);
            if((cursorFlags&32)&&out->run.action==RUN_OPEN)out->run.target=DIRECT267;
        }
        else if (sc == 0x3f && catalog[selected].count)
            manage241(2);
        else if (c == 13)
            run_file242(selected);
        else if (sc == 0x48 || sc == 0x4b || sc == 0x50 || sc == 0x4d || c == 9)
        {
            selected = (selected + ((sc == 0x48 || sc == 0x4b) ? 6 : 1)) % 7;
            icon_selected = 0;
            collapsed = 0;
            status(label241(selected));
        }
    }
}
#include "events242.h"
uint32_t panel_entry159(panel159_wire *p)
{
#ifdef REDE_DBRUN267
    if(p && p->version==DB_RESERVE267)return reserve267((db_wire267 *)p);
#endif
    if (!p || p->version != PANEL159_ABI || p->kind != APP160_ROLE)
        return 1;
    out = (mdi240 *)p;
#if APP160_ROLE == 18
    if (p->op == MDI_SERVICE)
    {
        interpret(&out->run);
#if defined(REDE_BC267) && !defined(REDE_DBRUN267)
        if(image267.data && !out->run.failed)return handoff267();
#endif
        return 0;
    }
#endif
    int x = (int16_t)p->a, y = (int16_t)(p->a >> 16);
    p->mode = 0;
    p->adapter = p->automatic = p->selected = 0;
    if (save242.phase && p->op > 1)
    {
        if (p->op == MDI_WHEEL && p->b == 0x53415645u)
            finish_save242();
        if (save242.phase)
        {
            /* The previous snapshot is still live. The supervisor only needs
             * the header during intermediate file service calls. */
            p->help = 2;
            p->focus = 0;
            out->run.action = 0;
            out->count = priorFrame242.count;
            out->used = priorFrame242.used;
            p->mode = 2;
            return 0;
        }
        goto publish;
    }
    if (p->op != MDI_REPLY)
        out->run.action = 0;
#if APP160_ROLE == 17
    if (dialog241 == EDITOR_SAVE252 && p->op >= MDI_DOWN && p->op <= MDI_WHEEL)
    {
        wire=out;
        dialogInput252(p);
        goto publish;
    }
#endif
    switch (p->op)
    {
    case 0:
        typeCombo.open = 0;
        code243.dragAxis = -1;
#ifndef REDE_DBRUN267
        status("Ready   |   Right-click the icon list to manage files");
        load_catalog241();
#endif
        width = 748;
        height = 522;
        view = (Rect){4, 45, 724, 437};
#if APP160_ROLE == 17
        create(PROJECT);
#elif defined(REDE_DBRUN267)
        out->run.path[PATH241-1] = 0;
        open_path241(db_kind268(out->run.path) == 2 ? 0 : 1, out->run.path);
#else
        open_file(0);
#endif
        break;
    case 1:
        if (p->a && p->b)
        {
            width = limit(p->a, 32, 800);
            height = limit(p->b, 48, 600);
        }
        break;
    case MDI_DOWN:
        selecting259 = 0;
#if APP160_ROLE == 17
        if ((motion243 == DRAG_FORM273 || motion243 == DRAG_DOCK275 ||
             motion243 == SIZE_DOCK276 || motion243 == SLIDE_DOCK276) && p->a != ~0u)
            break;
        if (!dialog241 && document246(active) && edit241.design && edit241.design->field>=0)
        {
            Hit *dest=target242(x,y);
            if ((!dest || dest->owner!=active || (dest->action!=FIELD275_EDIT && dest->action!=FIELD_DIALOG292) ||
                 dest->arg!=edit241.design->field) && !finish275(edit241.design))
                break;
        }
        if (pathFocus259 && (p->a == ~0u || p->b == ~0u) && !commitPath259())
            break;
#endif
        if (typeCombo.open)
        {
            Hit *item = target242(x, y);
            if (p->a == ~0u || p->b == ~0u || !item || item->action != COMBO_ITEM269)
            {
                typeCombo.open = 0;
                if (p->a != ~0u)
                    break;
            }
            else if (item->arg >= 0)
                typeCombo.highlight = item->arg;
        }
        if (p->a == 0xffffffffu)
        {
            menu = -1;
            drag = -1;
            sysId = -1;
            tvPress.held = tvPress.armed = framePress.held = framePress.pressed = 0;
            barGrab = code243.dragAxis = -1;
            motion243 = 0;
            if (context243 || editorHelp243)
            {
                context243 = editorHelp243 = 0;
                break;
            }
            if (!finish_cell242())
                break;
            if (viewerHelp || viewerAsk)
                record_confirm242(0);
            else if (pending_close)
                dispatch(CONFIRM, 0, 0, 0, 0);
            else if (dialog241)
                cancel241();
            else
                dispatch(EXIT, 0, 0, 0, 0);
        }
        else if (p->b == 0xffffffffu)
        {
            if (!right_text243(x, y) && finish_cell242())
            {
                sysId = -1;
                right241(x, y);
            }
        }
        else
            press242(x, y, p->b);
        break;
    case MDI_KEY:
        cursorFlags = p->b >> 8;
        /* ReadModal has returned to the desktop, so no interpreter loop
           is polling. Abort the focused, suspended VM without resuming it. */
        if ((p->b & 255) == 0x46 && (cursorFlags & 0x23) == 0x22 &&
            (active == FORM || active == PROGRAM) && runs[active - FORM].form >= 0)
        {
            tvPress = (tv_press242){0};
            menu = -1;
            request(active - FORM, RUN_ABORT263, 0);
            break;
        }
        if (selecting259)
        {
            /* Copy is safe while the mouse is held. Defer text changes
               until release so the fixed anchor stays valid. */
            if (selecting259 == active && (p->a == 3 ||
                ((p->b & 255) == 0x52 && (cursorFlags & 32))))
                text_input241(3, 0);
            else if (p->a == 27)
            {
                selecting259 = 0;
                edit241.pos = code243.anchor;
                code243.show = 1;
            }
            break;
        }
        if (tvPress.held || framePress.held)
        {
            tvPress.armed = framePress.pressed = 0;
            break;
        }
#if APP160_ROLE == 17
        if ((motion243 == SIZE_DOCK276 || motion243 == SLIDE_DOCK276) && p->a == 27)
        {
            motion_dock276(MDI_UP,-32768,-32768);
            break;
        }
        if (motion243 == DRAG_DOCK275 && p->a == 27)
        {
            dock_move275(MDI_UP,-32768,-32768);
            break;
        }
        if (motion243 == DRAG_FORM273 && p->a == 27)
        {
            motion273(MDI_UP, -32768, -32768);
            break;
        }
#endif
        if (motion243 == GEOMETRY245 && p->a == 27)
        {
            adjust245(MDI_UP, -32768, -32768);
            break;
        }
#if APP160_ROLE == 17
        if(drag>=CHILDREN+2&&drag<CHILDREN+4&&p->a==27){drag=-1;break;}
#endif
        if (drag >= 0 && drag < CHILDREN && p->a == 27)
        {
            children[drag].normal = moveOrigin246;
            drag = -1;
            last = -1;
            break;
        }
        if (!motion243 && code243.dragAxis < 0 && barGrab < 0 && drag < 0)
            key(p->a, p->b & 255);
        break;
    case MDI_MOVE:
    case MDI_UP:
        if (selecting259)
        {
            selectionEvent259(p->op, x, y);
            break;
        }
        if (motion243)
        {
            move_ui243(p->op, x, y);
            break;
        }
        if (code243.dragAxis >= 0)
        {
            code_drag243(p->op, x, y);
            break;
        }
        if (p->op == MDI_MOVE && typeCombo.open && !tvPress.held)
        {
            Hit *item = target242(x, y);
            if (item && item->action == COMBO_ITEM269 && item->arg >= 0)
                typeCombo.highlight = item->arg;
            break;
        }
        if (p->op == MDI_MOVE && (context243 || menu >= 0 || dialog241 == POP241))
        {
            hover_menu243(x, y);
            break;
        }
        if (tvPress.held || framePress.held || barGrab >= 0 || sysId >= 0)
        {
            pointer242(p->op, x, y, p->b);
            break;
        }
        if (p->op == MDI_MOVE && drag < 0)
        {
            /* Hover changes the cursor only. Keep the last display list. */
            p->focus = 0;
            p->mode = 2;
            p->available = 0;
            p->help = cursor245(x, y);
            out->count = priorFrame242.count;
            out->used = priorFrame242.used;
            return 0;
        }
#if APP160_ROLE == 17
        if(drag>=CHILDREN+2 && drag<CHILDREN+4){
            int v=drag-CHILDREN-2;Axis *s=command_axis286+v;
            if(!(p->op==MDI_UP&&x==-32768&&y==-32768)&&s->travel>0){
                int at=limit((v?y:x)-command_origin286[v]-dx,0,s->travel);
                command_pos286(v,(at*s->max+s->travel/2)/s->travel);
            }
            if(p->op==MDI_UP)drag=-1;
            break;
        }
#endif
        if (drag >= CHILDREN)
        {
            int v = drag - CHILDREN;
            Axis *s = axis + v;
            int at = (v ? y - view.y : x - view.x) - 16 - dx;
            if (s->travel > 0)
                s->pos = (limit(at, 0, s->travel) * s->max + s->travel / 2) / s->travel;
        }
        else if (drag >= 0)
        {
            Rect *a = &children[drag].normal;
            if (p->op == MDI_UP && x == -32768 && y == -32768)
            {
                *a = moveOrigin246;
                drag = last = -1;
                break;
            }
            int u = limit(x - dx, 0, DB_PIXEL_MAX272), v = limit(y - dy, 0, DB_PIXEL_MAX272);
            if (a->x != u || a->y != v)
                last = -1;
            a->x = u;
            a->y = v;
        }
        if (p->op == MDI_UP)
            drag = -1;
        break;
    case MDI_WHEEL:
        if (p->b == 0x53454c39u && !selecting259)
            break;
        if (menu == WM_WINDOW243)
        {
            windows247((int)p->a < 0 ? 1 : -1);
            break;
        }
        if (motion243 || editorHelp243 || context243 || menu >= 0 || p->b == 0x53415645u ||
            viewerAsk || viewerHelp || sysId >= 0)
            break;
        if (typeCombo.open)
        {
            if (!tvPress.held)
                typeCombo.highlight = limit(typeCombo.highlight - limit((int)p->a, -127, 127),
                                            0, typeCombo.count - 1);
            break;
        }
#if APP160_ROLE == 17
        if(!dialog241 && !pending_close && active==COMMAND285 && children[active].state!=2){
            command_scroll285(-3*limit((int)p->a,-127,127),0);break;
        }
#endif
        if (!dialog241 && !pending_close && (active == DESIGN || active == VIEWER) &&
            children[active].state != 2)
        {
            if (finish_cell242())
                scroll_table242(active == VIEWER, (active == VIEWER ? viewer.top : table.top) -
                                                      3 * limit((int)p->a, -127, 127));
            break;
        }
        if (dialog241)
        {
            dialog_wheel241((int)p->a);
            break;
        }
        if (document246(active) && children[active].state != 2 && !edit241.pixel && !pending_close)
        {
#if APP160_ROLE == 17
            if (edit241.design)
            {
                int delta=limit((int)p->a,-20,20);
                if (!wheel_dock276(edit241.design,p->b,delta))
                    scroll273(edit241.design,0,-32*delta);
                break;
            }
#endif
            scroll_code243(0, -3 * limit((int)p->a, -20, 20));
            if (selecting259 == active)
                selectPoint259(selectX259, selectY259, 1);
            break;
        }
        if (!pending_close)
            axis[1].pos -= limit((int)p->a, -127, 127) * 36;
        break;
    case MDI_LINK247:
        if (!dialog241 && !pending_close && equal(projectName241, (char *)out->run.output) &&
            valid241(5, out->run.path) && fat_call(R54_OPEN, out->run.path, 0, 0, 0) >= 0)
        {
            if (link246(5, out->run.path))
                status("Picture saved and linked to this project.");
        }
        else
            status("Picture saved. Use Add to include it in this project.");
        break;
    case MDI_REPLY:
        if(out->run.action==RUN_PAGE293){
            run240 reply=out->run;out->run.action=0;page_reply293(&reply);
            if(out->run.action==RUN_PAGE293){p->mode=2;return 0;}
            break;
        }
#if APP160_ROLE == 17
        if(out->run.action==RUN_LOG285){
            run240 reply=out->run;out->run.action=0;command_reply285(&reply);break;
        }
#endif
        out->run.action=0;
        received(&out->run);
        if(out->run.action==RUN_PAGE293){p->mode=2;return 0;}
        break;
    default:
        return 1;
    }
publish:
    p->focus = selecting259 || motion243 || code243.dragAxis >= 0 || drag >= 0 ||
               tvPress.held || framePress.held || barGrab >= 0;
    paint();
    p->help = cursor245(p->op == MDI_DOWN || p->op == MDI_MOVE || p->op == MDI_UP ? x : -1,
                        p->op == MDI_DOWN || p->op == MDI_MOVE || p->op == MDI_UP ? y : -1);
#if APP160_ROLE == 17
    if (dialog241 == EDITOR_SAVE252)
    {
        p->focus = sf.grab != 0;
        p->help = (sf.menuOpen ? 5 : 8) | ((sf.hover || sf.grab == GRIP250) ? 16 : 0);
    }
#endif
    if (!out->run.action || out->run.action == RUN_STOP)
        damage242();
    return 0;
}
