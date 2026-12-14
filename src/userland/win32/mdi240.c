/* Cooperative PE32 client. A single paint pass builds the drawing list and
 * the matching hit regions in z-order. Only the former crosses Ring 3. */
#include "mdi240.h"
#include "project240.h"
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
        label(x + 25, y + 52, w - 45, "Right-click here to create or add a file.", SHADOW);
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
static void project(int x, int y, int w, int h)
{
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
    append(info, sizeof info,
           w >= 555 ? "   |   Right-click for New, Add, Edit, Delete or Run"
                    : "   |   Right-click for options");
    label(x + 12, y + h - 30, w - 130, info, INK);
    button(x + w - 102, y + h - 34, 94, 26,
           selected < 2    ? "Run"
           : selected == 2 ? "View"
                           : "Open",
           RUN_FILE242, selected);
}
static void designer(int x, int y, int w, int h)
{
    static const char *const names[] = {"Field name", "Type", "Width", "Decimals"};
    static const char *const type_names[] = {"Character", "Numeric", "Float", "Date", "Logical"};
    int a = x + 12, b = y + 12;
    int rows = designRows242 = limit((h - 132) / 21, 4, 21);
    int span = w - 70;
    int columns[] = {0, span * 185 / 522, span * 305 / 522, span * 410 / 522, span};
    table.top = limit(table.top, 0, max(0, table.count - rows));
    if (table.row >= table.top + rows)
        table.top = table.row - rows + 1;
    int extra = (rows - 9) * 21;
    box(a - 2, b - 2, span + 4, 218 + extra, WHITE, 2);
    for (int j = 0; j < 4; j++)
    {
        box(a + columns[j], b, columns[j + 1] - columns[j], 24, FACE, 1);
        label(a + columns[j] + 7, b + 4, 96, names[j], INK);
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
        const char *v[] = {f->name, type_names[type_id(f->type)], len, dec};
        for (int j = 0; j < 4; j++)
        {
            int left = a + columns[j], cw = columns[j + 1] - columns[j];
            int chosen = row == table.row && j == table.col;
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
    label(a, b + 264, w - 24,
          "F2 or double-click: rename    Ctrl+S: Save DBF    Type: C, N, F, D, L", INK);
    char detail[128];
    display_path241(detail, sizeof detail, 2, opened241[2].path, schema242.local);
    append(detail, sizeof detail,
           schema242.total ? "   |   Level 5   |   Rename only" : "   |   Level 5");
    label(a, b + 284, w - 24, detail, TEAL);
}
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
        for (int i = 0; i < r->count; i++)
        {
            int a = x + r->buttons[i].x, b = y + r->buttons[i].y;
            button(a, b, r->buttons[i].w, r->buttons[i].h, r->buttons[i].text, BUTTON,
                   r->buttons[i].id);
        }
        button(x + w - 88, y + h - 35, 76, 26, "Close", RESUME, 0);
        if (r->lines)
            label(x + 9, y + h - 30, w - 104, r->output[r->lines - 1], TEAL);
    }
    else
    {
        box(x + 8, y + 8, w - 16, h - 49, WHITE, 2);
        for (int i = 0; i < r->lines; i++)
            label(x + 17, y + 14 + i * 18, w - 34, r->output[i], INK);
        label(x + 12, y + h - 31, w - 120, "DBASEW.EXE  |  Program finished", TEAL);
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
        int h = id == PROJECT ? 358 : id == VIEWER ? 353 : id == DESIGN ? 348 : 310;
        int pos = 18 + count * 32;
        children[id] = (Child){{pos, pos, w, h}, 1};
    }
    reveal(id);
}
static void received(run240 *r)
{
    int file = r->file;
    if (file < 0 || file > 1)
        return;
    runs[file] = *r;
    run240 *v = runs + file;
    if (v->failed && !v->title[0])
        copy(v->title, 64, "Cannot start DBASEW.EXE");
    int id = FORM + file;
    Rect *a = &children[id].normal;
    a->w = v->form >= 0 && !v->failed ? limit(v->width * 7 + 18, 350, 706) : 464;
    a->h = v->form >= 0 && !v->failed ? limit(v->height * 16 + 66, 174, 484) : 310;
    status(v->failed      ? "Interpreter error"
           : v->form >= 0 ? "DBASEW.EXE   |   Form running"
                          : "DBASEW.EXE   |   Program finished");
}
static void request(unsigned file, unsigned action, unsigned target)
{
    out->run = (run240){.action = action, .file = file, .target = target, .form = -1};
    copy(out->run.path, sizeof out->run.path, opened241[file].path);
#if APP160_ROLE == 18
    if (action != RUN_STOP)
    {
        interpret(&out->run);
        received(&out->run);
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
    if (id == 5)
    {
        paint247(path, 0);
        return;
    }
    if (!*path)
    {
        status("No file selected. Right-click the list for New or Add.");
        return;
    }
#if APP160_ROLE == 18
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
        newTable246 = 0;
    if (document246(id))
    {
        release247(id - DOC246);
        indexed246 = -1;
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
        write_edit241();
        break;
    case EDIT_EXEC:
        run_edit241();
        break;
    case TEXT_BAR243:
    case TEXT_TRACK243:
    case TEXT_THUMB243:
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
        manage241(arg);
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
            edit_field(' ', 0);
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
    if (c == 27)
    {
        close_child(active);
        return;
    }
    if (document246(active))
    {
        if (children[active].state == 2)
            return;
        if (sc == 0x3c || c == 19 || ((cursorFlags & 32) && sc == 0x1f))
            write_edit241();
        else if (sc == 0x3f)
            run_edit241();
        else if (c == 26 || c == 25)
            edit_command246(c);
        else if (!edit241.pixel)
            text_input241(c, sc);
        return;
    }
    if (active == DESIGN || active == VIEWER)
    {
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
        if (sc == 0x53 && icon_selected && catalog[selected].count)
            manage241(3);
        else if (sc == 0x52)
            manage241(0);
        else if (sc == 0x3c && catalog[selected].count)
            manage241(2);
        else if (sc == 0x3f && catalog[selected].count)
            manage241(4);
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
    if (!p || p->version != PANEL159_ABI || p->kind != APP160_ROLE)
        return 1;
    out = (mdi240 *)p;
#if APP160_ROLE == 18
    if (p->op == MDI_SERVICE)
    {
        interpret(&out->run);
        return 0;
    }
#endif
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
    int x = (int16_t)p->a, y = (int16_t)(p->a >> 16);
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
        code243.dragAxis = -1;
        indexed246 = -1;
        status("Ready   |   Right-click the icon list to manage files");
        load_catalog241();
        width = 748;
        height = 522;
        view = (Rect){4, 45, 724, 437};
#if APP160_ROLE == 17
        create(PROJECT);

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
        if (tvPress.held || framePress.held)
        {
            tvPress.armed = framePress.pressed = 0;
            break;
        }
        if (motion243 == GEOMETRY245 && p->a == 27)
        {
            adjust245(MDI_UP, -32768, -32768);
            break;
        }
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
            int u = limit(x - dx, 0, 16384), v = limit(y - dy, 0, 16384);
            if (a->x != u || a->y != v)
                last = -1;
            a->x = u;
            a->y = v;
        }
        if (p->op == MDI_UP)
            drag = -1;
        break;
    case MDI_WHEEL:
        if (menu == WM_WINDOW243)
        {
            windows247((int)p->a < 0 ? 1 : -1);
            break;
        }
        if (motion243 || editorHelp243 || context243 || menu >= 0 || p->b == 0x53415645u ||
            viewerAsk || viewerHelp || sysId >= 0)
            break;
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
            scroll_code243(0, -3 * limit((int)p->a, -20, 20));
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
        received(&out->run);
        out->run.action = 0;
        break;
    default:
        return 1;
    }
publish:
    p->focus = motion243 || code243.dragAxis >= 0 || drag >= 0 || tvPress.held || framePress.held ||
               barGrab >= 0;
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
