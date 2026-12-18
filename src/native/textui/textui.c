/* Native 80x25 text desktop; no BIOS, libc or graphics compositor. DOS console owns FAT I/O.
 * Editor documents use UTF-8 bytes; legacy dialogs/input use CP1252. */
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
#include "mo.h"
#include "../../common/clock152.h"
#include "../../userland/tvision/utf8.h"
#ifdef REDE_SHELL54
#define UTF59_CUSTOM editor_custom59
static int editor_custom59 = 0;
#ifndef REDE_GUI_CHILD
static u32 menu_clock152;
static int menu_clock_dirty152;
#endif
#else
#define UTF59_CUSTOM 0
#endif
#ifdef REDE_SHELL54
#include "../../userland/shell32/fsproxy.h"
#include "../../common/dos21_288.h"
#include "../../userland/tvision/tvision.h"
#endif
#ifdef REDE_EMBEDDED_HELP
#include <help_catalog.inc>
#else
#include "help_default.inc"
#endif
#if defined(REDE_GUI_EXTERNAL) || defined(REDE_GUI_CHILD)
#include "../../userland/shell32/display213.h"
static int display_cols213 = 80;
#define W display_cols213
#define MAX_W213 132
static int display_rows211 = 25;
#define H display_rows211
#define MAX_H211 60
#else
#define W 80
#define MAX_W213 80
#define H 25
#define MAX_H211 25
#endif
#define CAP 8192 /* legacy recovery and bounded help text, not EDIT.EXE */
#if defined(REDE_DYNAMIC_EDITOR)
#include "../../userland/edit/document.h"
#elif defined(REDE_DYNAMIC_CLIP)
#include "../../userland/shell32/heap.h"
#endif
#ifdef REDE_DYNAMIC_EDITOR
#define MINW 36
#else
#define MINW 24
#endif
#define MINH 5
#define NONE (-1)
#if defined(REDE_GUI_CHILD) || defined(REDE_EDIT_EXTERNAL)
#define MAX_WINDOWS 1
#else
#define MAX_WINDOWS 32
#endif
#define DIALOG_W 56
#define DIALOG_H 10
#define CTX_W 16
#define CTX_H 6
#define WHEEL_LINES 3
#define DIALOG_ATTR 0x87
#define BUTTON_ATTR 0x70
#define BUTTON_SHADOW 0x80
#ifdef REDE_DYNAMIC_EDITOR
#define POSITION_CELLS 28
#else
#define POSITION_CELLS 16
#endif
#define SHADOW_ATTR 0x07
#define MOUSE_ATTR 0x78
#define HELP_LINKS 64
#define HELP_ANCHORS 64
#define HELP_HISTORY 16
#define HELP_ATTR 0x30
#define HELP_BOLD 0x3f
#define HELP_LINK 0x31
enum
{
    F_EDITOR,
    F_MENU,
    F_STATUS
};
enum
{
    DR_NONE,
    DR_MOVE,
    DR_SIZE,
    DR_SELECT,
    DR_VSCROLL,
    DR_HSCROLL,
    DR_DIALOG
};
enum
{
    A_NEW = 1,
    A_CLOSE,
    A_CUT,
    A_COPY,
    A_PASTE,
    A_ALL,
    A_MOVE,
    A_SIZE,
    A_HELP,
    A_ABOUT,
    A_NEXT,
    A_DOS,
    A_TABLE,
    A_OPEN,
    A_ASCII,
    A_CALC,
    A_CALENDAR,
    A_PUZZLE,
    A_DNS114,
    A_NETWORK121,
    A_NICA121,
    A_NICB121,
    A_FTP122,
    A_NEW_MENU,
    A_SEARCH140,
    A_SAVE142,
    A_SAVE_AS142,
    A_UNDO143,
    A_REDO143,
    A_RUN144,
    A_PRINT207,
    A_PRINTSET209,
    A_DISPLAY211, A_DISPLAY25_211, A_DISPLAY50_211, A_DISPLAY60_212, A_DISPLAY13225_213, A_DISPLAY13243_213, A_DISPLAY13250_213, A_DISPLAY13260_213, A_START_GUI219, A_POWER228, A_POWER_CONFIRM228
};
enum
{
    M_NONE,
    M_HELP,
    M_ABOUT,
    M_FULL,
    M_CLOSE,
    M_GUI_ERROR,
    M_SEARCH_TEXT,
    M_SEARCH_RECORD,
    M_SEARCH_TARGET,
    M_SEARCH_IO,
    M_SEARCH_EMPTY,
    M_SAVE_ERROR142,
    M_MEMORY143,
    M_PRINT_ERROR207,
    M_PRINT_QUEUED207,
    M_DISPLAY_UNSUPPORTED213, M_DISPLAY_SAVE213, M_GUI_BUSY219, M_GUI_UNSUPPORTED219, M_GUI_RESOURCES219, M_POWER_CONFIRM228, M_POWER_ERROR228, M_DBASE_RUN229
};
/* Each editor owns its document, caret, selection, viewport and geometry.
 * Order is back-to-front, with the active editor always on top. */
struct editor_state
{
    u8 doc[CAP];
#ifdef REDE_DYNAMIC_EDITOR
    text143 large;
#endif
    int len, pos, anchor, top, left, preferred, show_eol;
    int open, x, y, w, h, prg;
};
struct help_link
{
    struct mo_string id, anchor;
    int pos;
};
struct help_anchor
{
    struct mo_string id;
    int pos;
};
struct help_content
{
    u8 doc[CAP], style[CAP];
    int len, nlinks, nanchors;
    struct help_link links[HELP_LINKS];
    struct help_anchor anchors[HELP_ANCHORS];
};
struct help_history
{
    struct mo_string topic;
    int top, left;
};
struct state
{
    struct editor_state windows[MAX_WINDOWS];
    int order[MAX_WINDOWS], count, active;
#ifdef REDE_SHELL54
    int editor_front;
#if defined(REDE_NETWORK70)
    int network_menu121, network_row121;
    int new_menu140, new_row140;
    int float_focus123,
        help_modeless123; /* 0 desktop, 1 FTP, 2 Help, 3 DNS, 4 NIC A, 5 NIC B, 6 DBF */
#endif
#endif
    u8 clip[CAP];
    u16 frame[MAX_W213 * MAX_H211];
    int cliplen, focus, tab, menu, row, status, modal;
    int context, ctxx, ctxy, ctxrow, modalx, modaly, modalbutton;
    int drag, dragx, dragy, kmode;
    int mx, my, buttons, dirty, caret;
    struct mo_catalog catalog;
    struct editor_state help_view;
    struct help_content help_content[2];
    struct mo_string help_topic;
    struct help_history help_history[HELP_HISTORY];
    const char *help_error;
    int help_open, help_slot, help_selected, help_depth, button_capture;
};
static struct state s;
static struct editor_state *ed;
struct item
{
    const char *label;
    int action;
};
#ifdef REDE_GUI_EXTERNAL
static const struct item file_items[] = {{"New", A_NEW_MENU},
                                         {"Open  Ctrl+O", A_OPEN},
                                         {"Save  Ctrl+S", A_SAVE142},
                                         {"Save As ...", A_SAVE_AS142},
#ifdef REDE_PRINT207
                                         {"Print  Ctrl+P", A_PRINT207},
#endif
                                         {"", 0},
                                         {"Close     F4", A_CLOSE}};
static const struct item new_items140[] = {{"Table Designer", A_TABLE}, {"Program", A_NEW}};
#else
static const struct item file_items[] = {
    {"New       F2", A_NEW}, {"Open", A_OPEN}, {"Close     F4", A_CLOSE}, {"DOS Prompt F8", A_DOS}};
#endif
static const struct item table_items[] = {
#ifdef REDE_GUI_EXTERNAL
    {"Run F2", A_RUN144},
#endif
    {"Table Designer", A_TABLE}};
static const struct item edit_items[] = {
#ifdef REDE_GUI_EXTERNAL
    {"Undo  Ctrl+Z", A_UNDO143},
    {"Redo  Ctrl+Y", A_REDO143},
    {"", 0},
#endif
    {"Cut   Ctrl+X", A_CUT},
    {"Copy  Ctrl+C", A_COPY},
    {"Paste Ctrl+V", A_PASTE},
    {"Select All", A_ALL}
#ifdef REDE_GUI_EXTERNAL
    ,
    {"", 0},
    {"Search", A_SEARCH140}
#endif
};
static const struct item context_items[] = {
    {"Cut", A_CUT}, {"Copy", A_COPY}, {"Paste", A_PASTE}, {"Select All", A_ALL}};
static const struct item window_items[] = {{"Move      F5", A_MOVE},
                                           {"Size      F6", A_SIZE},
                                           {"Close     F4", A_CLOSE},
                                           {"Next      F7", A_NEXT}};
static const struct item help_items[] = {{"Controls  F1", A_HELP}, {"About", A_ABOUT}};
struct menu
{
    const char *title;
    int x;
    const struct item *items;
    int count;
};
#ifdef REDE_SHELL54
static const struct item gadget_items[] = {{"ASCII Table", A_ASCII},
                                           {"Calculator", A_CALC},
                                           {"Calendar", A_CALENDAR},
                                           {"Puzzle", A_PUZZLE}
#ifdef REDE_NETWORK70
                                           ,
                                           {"", 0},
                                           {"Network", A_NETWORK121}
#ifdef REDE_GUI_EXTERNAL
                                           ,
                                           {"", 0},
                                           {"Display Settings", A_DISPLAY211},
                                           {"DOS-Prompt", A_DOS}
#endif
#endif
};
#ifdef REDE_NETWORK70
static const struct item network_items121[] = {
    {"DNS Settings", A_DNS114},    {"", 0}, {"NIC A Settings", A_NICA121},
    {"NIC B Settings", A_NICB121}, {"", 0}, {"FTP Settings", A_FTP122}
#if defined(REDE_GUI_EXTERNAL) && defined(REDE_PRINT207)
    , {"Print Manager", A_PRINTSET209}
#endif
};
static const struct item display_items211[] = {
    {"80 x 25 Display", A_DISPLAY25_211}, {"80 x 50 Display", A_DISPLAY50_211},
    {"80 x 60 Display", A_DISPLAY60_212}, {"", 0},
    {"132 x 25 Display", A_DISPLAY13225_213}, {"132 x 43 Display", A_DISPLAY13243_213},
    {"132 x 50 Display", A_DISPLAY13250_213}, {"132 x 60 Display", A_DISPLAY13260_213},
#ifdef REDE_GUI_EXTERNAL
    {"", 0}, {"Start GUI Desktop", A_START_GUI219}, {"Power Off ...", A_POWER228}
#endif
};
#ifdef REDE_GUI_EXTERNAL
#define NETWORK_TAB121 5
#else
#define NETWORK_TAB121 6
#endif
#define NETWORK_ROW121 5
#define NETWORK_X121 (menu_width144(&menus[NETWORK_TAB121]))
#define NETWORK_Y121 6
#define NETWORK_W121 20
#define DISPLAY_ROW211 7
#define SUB_COUNT211 (s.network_menu121 == 2 ? (int)(sizeof(display_items211)/sizeof(display_items211[0])) : NETWORK_COUNT121)
#define SUB_Y211 (s.network_menu121 == 2 ? DISPLAY_ROW211 + 1 : NETWORK_Y121)
#define SUB_ITEMS211 (s.network_menu121 == 2 ? display_items211 : network_items121)
#define NETWORK_COUNT121 ((int)(sizeof(network_items121)/sizeof(network_items121[0])))
#endif
static const struct menu menus[] = {
    {"File", 4, file_items, sizeof(file_items) / sizeof(file_items[0])},
    {"Edit", 11, edit_items, sizeof(edit_items) / sizeof(edit_items[0])},
#ifdef REDE_GUI_EXTERNAL
    {"Run", 18, table_items, 2},
    {"Window", 24, window_items, 4},
    {"Help", 33, help_items, 2},
#else
    {"Search", 18, 0, 0},
    {"Run", 27, table_items, 1},
    {"Window", 33, window_items, 4},
    {"Help", 42, help_items, 2},
#endif
    {"=", 1, gadget_items, sizeof(gadget_items) / sizeof(gadget_items[0])}};
#else
static const struct menu menus[] = {
    {"File", 1, file_items, 4},  {"Edit", 8, edit_items, 4},      {"Search", 15, 0, 0},
    {"Run", 24, table_items, 1}, {"Window", 30, window_items, 4}, {"Help", 39, help_items, 2}};
#endif
struct status
{
    const char *label;
    int x, action;
};
static const struct status statuses[] = {{"F1 Help", 1, A_HELP},
#ifdef REDE_GUI_EXTERNAL
                                         {"F2 Run", 10, A_RUN144},
#else
                                         {"F2 New", 10, A_NEW},
#endif
                                         {"F4 Close", 18, A_CLOSE}, {"F5 Move", 28, A_MOVE},
                                         {"F6 Size", 37, A_SIZE},   {"F10 Menu", 46, 0}};
#define NTABS ((int)(sizeof(menus)/sizeof(menus[0])))
#define NSTATS 6
static int min(int a, int b)
{
    return a < b ? a : b;
}
static int max(int a, int b)
{
    return a > b ? a : b;
}
static int clamp(int a, int lo, int hi)
{
    return min(max(a, lo), hi);
}
static int length(const char *p)
{
    int n = 0;
    while (p[n])
        n++;
    return n;
}
#ifdef REDE_GUI_EXTERNAL
/* Measure the visible caption separately from the accelerator. All shortcuts
 * share a column two cells after the longest caption in that menu. */
static const char *menu_shortcut144(const char *p)
{
    const char *q = p + length(p);
    while (q > p && q[-1] != ' ')
        q--;
    if (q > p && ((q[0] == 'F' && q[1] >= '0' && q[1] <= '9') ||
                  (q[0] == 'C' && q[1] == 't' && q[2] == 'r' && q[3] == 'l' && q[4] == '+')))
        return q;
    return p + length(p);
}
static int menu_caption144(const char *p)
{
    const char *q = menu_shortcut144(p);
    while (q > p && q[-1] == ' ')
        q--;
    return (int)(q - p);
}
static int menu_longest144(const struct menu *m)
{
    int n = 0;
    for (int i = 0; i < m->count; i++)
        n = max(n, menu_caption144(m->items[i].label));
    return n;
}
static int menu_width144(const struct menu *m)
{
    int k = 0;
    for (int i = 0; i < m->count; i++)
        k = max(k, length(menu_shortcut144(m->items[i].label)));
    return max(19, menu_longest144(m) + (k ? 2 + k : 1) + 3) + (m->title[0] == '=' ? 3 : 0);
}
#else
static int menu_width144(const struct menu *m)
{
    (void)m;
    return 19;
}
#endif

static u8 vga_char(u8 c)
{
    switch (c)
    {
    case 0xe4:
        return 0x84;
    case 0xf6:
        return 0x94;
    case 0xfc:
        return 0x81;
    case 0xc4:
        return 0x8e;
    case 0xd6:
        return 0x99;
    case 0xdc:
        return 0x9a;
    case 0xdf:
        return 0xe1;
    default:
        return c >= 32 && c <= 126 ? c : '?';
    }
}
static int printable(u32 c)
{
    return (c >= 32 && c <= 126) || c == 0xe4 || c == 0xf6 || c == 0xfc || c == 0xc4 || c == 0xd6 ||
           c == 0xdc || c == 0xdf;
}
static int work_clip;
#ifndef REDE_SHELL54
static void cell(int x, int y, int c, int attr)
{
    if (work_clip && (y < 1 || y >= H - 1))
        return;
    if (x >= 0 && x < W && y >= 0 && y < H)
        s.frame[y * W + x] = (u16)((attr << 8) | c);
}
static void fill(int x, int y, int w, int h, int c, int a)
{
    for (int j = max(y, 0); j < min(y + h, H); j++)
        for (int i = max(x, 0); i < min(x + w, W); i++)
            cell(i, j, c, a);
}
static void text(int x, int y, const char *p, int a, int end)
{
    while (*p && x < end)
        cell(x++, y, vga_char((u8)*p++), a);
}
#else
static void cell(int x, int y, int c, int attr)
{
    if (W == 80 && H == 25) TCell(s.frame, x, y, c, attr, work_clip);
    else if (x >= 0 && x < W && y >= 0 && y < H && (!work_clip || (y >= 1 && y < H-1)))
        s.frame[y*W+x]=(u16)((attr<<8)|c);
}
static void fill(int x, int y, int w, int h, int c, int a)
{
    if (W == 80 && H == 25) TFill(s.frame, x, y, w, h, c, a, work_clip);
    else for (int j=max(y,0);j<min(y+h,H);j++)
        for (int i=max(x,0);i<min(x+w,W);i++) cell(i,j,c,a);
}
static void text(int x, int y, const char *p, int a, int end)
{
    if (W == 80 && H == 25) TText(s.frame, x, y, p, a, end, work_clip);
    else while (*p && x<end) cell(x++,y,vga_char((u8)*p++),a);
}
#endif
#ifdef REDE_DYNAMIC_EDITOR
static int large143(void)
{
    return ed != &s.help_view;
}
#endif
static u8 doc_byte143(int p)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
        return text_at143(&ed->large, p);
#endif
    return ed->doc[p];
}
static unsigned doc_decode143(int p, int *q)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
        return text_decode143(&ed->large, p, q);
#endif
    return utf59_decode(ed->doc, ed->len, p, q);
}
static int doc_next(int p)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
        return text_next143(&ed->large, p);
#endif
    return ed == &s.help_view ? min(p + 1, ed->len) : utf59_next(ed->doc, ed->len, p);
}
static int doc_prev(int p)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
        return text_prev143(&ed->large, p);
#endif
    return ed == &s.help_view ? max(0, p - 1) : utf59_prev(ed->doc, ed->len, p);
}
static int line_start(int p)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143() && ed->large.rows)
        return ed->large.lines[text_row143(&ed->large, p)].start;
#endif
    while (p > 0)
    {
        int q = doc_prev(p);
        if (doc_byte143(q) == '\n' || (ed != &s.help_view && doc_byte143(q) == '\r'))
            break;
        p = q;
    }
    return p;
}
static int line_end(int p)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143() && ed->large.rows)
    {
        int r = text_row143(&ed->large, p);
        if (r + 1 == ed->large.rows)
            return ed->len;
        return text_prev143(&ed->large, ed->large.lines[r + 1].start);
    }
#endif
    while (p < ed->len && doc_byte143(p) != '\n' && (ed == &s.help_view || doc_byte143(p) != '\r'))
    {
        p = doc_next(p);
    }
    return p;
}
static int line_index(int row)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143() && ed->large.rows)
        return row >= 0 && row < ed->large.rows ? ed->large.lines[row].start : NONE;
#endif
    int p = 0;
    while (row > 0 && p < ed->len)
    {
        p = line_end(p);
        if (p == ed->len)
            return NONE;
        p = doc_next(p);
        row--;
    }
    return row == 0 ? p : NONE;
}
static int column_pos(int p, int col)
{
    int end = line_end(p), c = 0;
    while (p < end)
    {
        int q;
        unsigned u = doc_decode143(p, &q);
        int w = utf59_width(u, UTF59_CUSTOM);
        if (c + w > col)
            break;
        c += w;
        p = q;
    }
    return p;
}
static void coords(int p, int *row, int *col)
{
    if (ed == &s.help_view)
    {
        int r = 0, c = 0;
        for (int i = 0; i < p; i++)
        {
            if (ed->doc[i] == '\n')
            {
                r++;
                c = 0;
            }
            else
                c++;
        }
        *row = r;
        *col = c;
        return;
    }
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
    {
        int r = 0, c = 0, i = 0;
        if (ed->large.rows)
        {
            r = text_row143(&ed->large, p);
            i = ed->large.lines[r].start;
        }
        while (i < p)
        {
            int q;
            unsigned u = doc_decode143(i, &q);
            if (u == '\n')
            {
                r++;
                c = 0;
            }
            else
                c += utf59_width(u, UTF59_CUSTOM);
            i = q;
        }
        *row = r;
        *col = c;
        return;
    }
#endif
#ifdef REDE_SHELL54
    if (UTF59_CUSTOM)
        TEditorCoords(ed->doc, p, row, col);
    else
        utf59_coords(ed->doc, p, 0, row, col);
#else
    utf59_coords(ed->doc, p, UTF59_CUSTOM, row, col);
#endif
}
static int eol59_width(int p)
{
    return ed != &s.help_view && ed->show_eol && p < ed->len
               ? (doc_byte143(p) == '\r' && p + 1 < ed->len && doc_byte143(p + 1) == '\n' ? 8 : 4)
               : 0;
}
static int selection(void)
{
    return ed->anchor != ed->pos;
}
static int lo(void)
{
    return min(ed->anchor, ed->pos);
}
static int hi(void)
{
    return max(ed->anchor, ed->pos);
}
/* Extent includes the insertion cell after the final character on each line. */
static void document_extent(int *rows, int *cols)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143() && ed->large.rows)
    {
        *rows = ed->large.rows;
        *cols = ed->large.width + 1 + (ed->show_eol ? 8 : 0);
        return;
    }
#endif
    int r = 1, c = 0, longest = 0;
    for (int i = 0; i < ed->len;)
    {
        int q;
        unsigned u;
        if (ed == &s.help_view)
        {
            u = ed->doc[i];
            q = i + 1;
        }
        else
            u = doc_decode143(i, &q);
        if (u == '\n')
        {
            r++;
            longest = max(longest, c + eol59_width(i));
            c = 0;
        }
        else
            c += ed == &s.help_view ? 1 : utf59_width(u, UTF59_CUSTOM);
        i = q;
    }
    *rows = r;
    *cols = max(longest, c) + 1;
}
static int view_rows(void)
{
    return ed == &s.help_view ? ed->h - 4 : ed->h - 2;
}
static void scroll_limits(int *v, int *h)
{
    int rows, cols;
    document_extent(&rows, &cols);
    *v = max(0, rows - view_rows());
    *h = max(0, cols - (ed->w - 2));
}
static void clamp_scroll(void)
{
    int v, h;
    scroll_limits(&v, &h);
    ed->top = clamp(ed->top, 0, v);
    ed->left = clamp(ed->left, 0, h);
}
static void visible(void)
{
    int r, c;
    coords(ed->pos, &r, &c);
    int rows = ed->h - 2, cols = ed->w - 2;
    if (r < ed->top)
        ed->top = r;
    if (r >= ed->top + rows)
        ed->top = r - rows + 1;
    if (c < ed->left)
        ed->left = c;
    if (c >= ed->left + cols)
        ed->left = c - cols + 1;
    clamp_scroll();
}
static void setpos(int p, int extend)
{
    ed->pos = clamp(p, 0, ed->len);
    if (!extend)
        ed->anchor = ed->pos;
    ed->preferred = NONE;
    visible();
}
static int boundary59(int p)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
    {
        for (int i = max(0, p - 3); i < p; i++)
        {
            int q;
            unsigned c = doc_decode143(i, &q);
            if (q > p && c <= 0x10ffffu)
                return q;
        }
        return p;
    }
#endif
    int q = 0;
    while (q < p)
        q = doc_next(q);
    return q;
}
static void open_modal(int kind);
#ifdef REDE_DYNAMIC_EDITOR
static void replace143(int a, int b, const u8 *p, int n)
{
    if (a == b && !n)
        return;
    if (!text_replace143(&ed->large, a, b, p, n, ed->pos, ed->anchor, UTF59_CUSTOM))
    {
        open_modal(M_MEMORY143);
        return;
    }
    ed->len = ed->large.len;
    ed->pos = ed->anchor = boundary59(a + n);
    ed->preferred = NONE;
    visible();
}
static void undo143(int redo)
{
    int rc = text_undo143(&ed->large, redo, &ed->pos, &ed->anchor, UTF59_CUSTOM);
    if (rc < 0)
    {
        open_modal(M_MEMORY143);
        return;
    }
    if (rc)
    {
        ed->len = ed->large.len;
        ed->pos = boundary59(ed->pos);
        ed->anchor = boundary59(ed->anchor);
        ed->preferred = NONE;
        visible();
    }
}
#endif
static void remove_range(int a, int b)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
    {
        replace143(a, b, 0, 0);
        return;
    }
#endif
#ifdef REDE_SHELL54
    TEditorErase(ed->doc, ed->len, a, b);
#else
    for (int i = b; i < ed->len; i++)
        ed->doc[a + i - b] = ed->doc[i];
#endif
    ed->len -= b - a;
    ed->pos = ed->anchor = boundary59(a);
    ed->preferred = NONE;
    visible();
}
static void erase(void)
{
    if (selection())
        remove_range(lo(), hi());
}
static void insert(const u8 *p, int n)
{
    int a = lo(), b = hi();
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
    {
        replace143(a, b, p, n);
        return;
    }
#endif
    if (n < 0 || ed->len - (b - a) + n > CAP)
        return;
#ifdef REDE_SHELL54
    if (b > a)
        TEditorErase(ed->doc, ed->len, a, b);
    ed->len -= b - a;
    TEditorInsert(ed->doc, ed->len, a, p, n);
#else
    if (b > a)
        for (int i = b; i < ed->len; i++)
            ed->doc[a + i - b] = ed->doc[i];
    ed->len -= b - a;
    for (int i = ed->len; i > a; i--)
        ed->doc[i + n - 1] = ed->doc[i - 1];
    for (int i = 0; i < n; i++)
        ed->doc[a + i] = p[i];
#endif
    ed->len += n;
    ed->pos = boundary59(a + n);
    ed->anchor = ed->pos;
    ed->preferred = NONE;
    visible();
}
static void insert_char(unsigned c)
{
    u8 b[4];
    int n = utf59_encode(c, b);
    if (n)
        insert(b, n);
}
static void vertical(int delta, int extend)
{
    int r, c;
    coords(ed->pos, &r, &c);
    if (ed->preferred < 0)
        ed->preferred = c;
    int p = line_index(max(0, r + delta));
    if (p < 0)
        p = line_start(ed->len);
    ed->pos = column_pos(p, ed->preferred);
    if (!extend) ed->anchor = ed->pos;
    visible();
}
/* A native character-cell TScrollBar. The two arrow cells bound the track.
 * Thumb and hit testing use the same integer geometry. */
typedef struct TScrollBar
{
    int vertical, fixed, first, last, page, limit, offset, track, thumb, thumb_len;
} TScrollBar;
static int scroll_fraction143(int value, int total, int extent)
{
    if (total <= 0 || extent <= 0 || value <= 0)
        return 0;
    if (value >= total)
        return extent; /* scale down only if multiplication would overflow */
    while ((u32)value > 0x7fffffffu / (u32)extent)
    {
        value >>= 1;
        total >>= 1;
    }
    return (int)(((u32)value * (u32)extent + (u32)total / 2) / (u32)total);
}
static int scroll_expand143(int value, int total, int extent)
{
    if (total <= 0)
        return 0;
    return (extent / total) * value + ((extent % total) * value + total / 2) / total;
}
static TScrollBar scrollbar(int vertical)
{
    TScrollBar b;
    int v, h;
    scroll_limits(&v, &h);
    b.vertical = vertical;
    b.fixed = vertical ? ed->x + ed->w - 1 : ed->y + ed->h - 1;
    b.first = vertical ? ed->y + 1 : ed->x + 1 + (ed == &s.help_view ? 0 : POSITION_CELLS);
    b.last = vertical ? ed->y + ed->h - 2 : ed->x + ed->w - 2;
    b.page = vertical ? view_rows() : ed->w - 2;
    b.limit = vertical ? v : h;
    b.offset = vertical ? ed->top : ed->left;
    b.track = b.last - b.first - 1;
    b.thumb_len = max(1, b.track * b.page / (b.page + b.limit));
    if (b.limit && b.track > 1)
        b.thumb_len = min(b.thumb_len, b.track - 1);
    b.thumb = b.first + 1;
    if (b.limit)
        b.thumb += scroll_fraction143(b.offset, b.limit, b.track - b.thumb_len);
    return b;
}
static void scroll_to(const TScrollBar *b, int p)
{
    if (b->vertical)
        ed->top = clamp(p, 0, b->limit);
    else
        ed->left = clamp(p, 0, b->limit);
}
static void scroll_cell(const TScrollBar *b, int p, int c, int attr)
{
    if (b->vertical)
        cell(b->fixed, p, c, attr);
    else
        cell(p, b->fixed, c, attr);
}
static void draw_scrollbar(int vertical)
{
    TScrollBar b = scrollbar(vertical);
    int attr = ed == &s.help_view ? (b.limit ? 0x3f : 0x37) : (b.limit ? 0x1f : 0x17);
    scroll_cell(&b, b.first, vertical ? 24 : 27, attr);
    for (int i = 0; i < b.track; i++)
    {
        int p = b.first + 1 + i;
        scroll_cell(&b, p, p >= b.thumb && p < b.thumb + b.thumb_len ? 219 : 176, attr);
    }
    scroll_cell(&b, b.last, vertical ? 25 : 26, attr);
}
static int scrollbar_press(int x, int y, int vertical)
{
    TScrollBar b = scrollbar(vertical);
    int p = vertical ? y : x;
    if ((vertical ? x : y) != b.fixed || p < b.first || p > b.last)
        return 0;
    if (!b.limit)
        return 1;
    if (p == b.first)
        scroll_to(&b, b.offset - 1);
    else if (p == b.last)
        scroll_to(&b, b.offset + 1);
    else if (p < b.thumb)
        scroll_to(&b, b.offset - b.page);
    else if (p >= b.thumb + b.thumb_len)
        scroll_to(&b, b.offset + b.page);
    else
    {
        s.drag = vertical ? DR_VSCROLL : DR_HSCROLL;
        s.dragx = p - b.thumb;
        s.dragy = vertical ? s.my : s.mx;
    }
    return 1;
}
static void scrollbar_drag(int x, int y)
{
    TScrollBar b = scrollbar(s.drag == DR_VSCROLL);
    int travel = b.track - b.thumb_len;
    if (travel > 0)
    {
        int pos = b.vertical ? y : x, unit = b.vertical ? 16 : 8;
        /* A stationary pointer or a sub-cell motion must not quantize the offset. */
        if (pos != s.dragy / unit)
        {
            int p = clamp(pos - b.first - 1 - s.dragx, 0, travel);
            scroll_to(&b, scroll_expand143(p, travel, b.limit));
            s.dragy = b.vertical ? s.my : s.mx;
        }
    }
    else
    { /* At minimum height the one-cell thumb can still be dragged. */
        int pixel = b.vertical ? s.my : s.mx, unit = b.vertical ? 16 : 8,
            delta = (pixel - s.dragy) / unit;
        if (delta)
        {
            scroll_to(&b, b.offset + delta);
            s.dragy += delta * unit;
        }
    }
}
#include "dos.inc"
static void rectangle_shadow(int, int, int, int);
static void box_frame(int, int, int, int, int);
#ifdef REDE_GUI_EXTERNAL
#include "gui_shell.inc"
#include "search_dialog.inc"
static int display_pending213, start_gui219, gui_available220, power_pending228;
static void display_change213(unsigned mode)
{
    int cols=(int)display213_cols(mode),rows=(int)display213_rows(mode);
    if(!rows)return;
    s.mx=s.mx*cols/W;s.my=s.my*rows/H;
    display_cols213=cols;display_rows211=rows;
    s.drag=DR_NONE;s.button_capture=NONE;
    if(s.help_open){s.help_view.x=clamp(s.help_view.x,0,W-2);s.help_view.y=clamp(s.help_view.y,1,H-2);s.help_view.w=min(s.help_view.w,W);s.help_view.h=min(s.help_view.h,H-2);}
    if(search140.open){search140.x=clamp(search140.x,0,max(0,W-SEARCH_W));search140.y=clamp(search140.y,1,max(1,H-1-SEARCH_H));search140.drag=search140.drop=0;search140.capture=NONE;}
    gui_display211();s.dirty=1;
}
#else
#include "table.inc"
#endif
static char *number(char *, int);
#if defined(REDE_SHELL54) || defined(REDE_DOS_HOST)
#include "open_dialog.inc"
#else
#include "open_dialog_legacy.inc"
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70) && !defined(REDE_GUI_EXTERNAL)
#include "dns_settings.inc"
#include "nic_settings.inc"
#include "ftp_settings.inc"
#endif
static int enabled(int action)
{
#ifdef REDE_GUI_EXTERNAL
    if (action == A_START_GUI219) return gui_available220;
#endif
#ifdef REDE_EDIT_EXTERNAL
    if (action == A_RUN144)
        return gui_run_target144() >= 0 || gui_log145() >= 0;
    int slot = gui_target141();
    if ((action == A_UNDO143 || action == A_REDO143) && slot < 0)
        return 0;
    if (action == A_SAVE142 || action == A_SAVE_AS142 || action == A_PRINT207)
        return slot >= 0 && gui_views[slot].kind == GUI_EDIT;
    if (action == A_NEXT)
        return gui_count > 1;
    if (slot >= 0)
    {
        int edit = gui_views[slot].kind == GUI_EDIT;
        switch (action)
        {
        case A_CLOSE:
            return 1;
        case A_MOVE:
        case A_SIZE:
        case A_ALL:
            return edit;
        case A_UNDO143:
            return edit && (gui_views[slot].editor_flags & GUI_EDIT_UNDO);
        case A_REDO143:
            return edit && (gui_views[slot].editor_flags & GUI_EDIT_REDO);
        case A_CUT:
        case A_COPY:
            return edit && (gui_views[slot].editor_flags & GUI_EDIT_SELECTED);
        case A_PASTE:
            return edit &&
#ifdef REDE_DYNAMIC_CLIP
                   RedeClipboardSize() > 0;
#else
                   s.cliplen > 0;
#endif
        default:
            break;
        }
    }
#endif
    switch (action)
    {
    case A_CLOSE:
    case A_MOVE:
    case A_SIZE:
    case A_ALL:
        return ed->open;
    case A_CUT:
    case A_COPY:
        return ed->open && selection();
    case A_PASTE:
        return ed->open && s.cliplen > 0;
    case A_NEXT:
        return s.count > 1;
    default:
        return 1;
    }
}
static void raise_editor(int slot)
{
    int at = 0;
    while (at < s.count && s.order[at] != slot)
        at++;
    if (at == s.count)
        return;
    for (int i = at; i + 1 < s.count; i++)
        s.order[i] = s.order[i + 1];
    s.order[s.count - 1] = slot;
    s.active = slot;
    ed = &s.windows[slot];
    s.focus = F_EDITOR;
    s.drag = s.kmode = 0;
#ifdef REDE_SHELL54
    TGadgetBlur();
    s.editor_front = 1;
#ifdef REDE_GUI_EXTERNAL
    gui_focus = NONE;
#endif
#endif
}
static void open_modal(int kind)
{
    s.modal = kind;
    s.modalx = 12;
    s.modaly = 8;
    s.modalbutton = (kind == M_CLOSE || kind == M_POWER_CONFIRM228) ? 1 : 0;
    s.drag = s.kmode = s.context = 0;
    s.button_capture = NONE;
}
static void new_doc(void)
{
    if (s.count >= MAX_WINDOWS)
    {
        open_modal(M_FULL);
        return;
    }
    int slot = 0;
    while (slot < MAX_WINDOWS && s.windows[slot].open)
        slot++;
    ed = &s.windows[slot];
#ifdef REDE_GUI_EXTERNAL
    editor_generation140[slot]++;
#endif
    ed->open = 1;
    ed->x = 12 + 4 * (s.count % 6);
    ed->y = 4 + 2 * (s.count % 6);
    ed->w = 56;
    ed->h = 16;
    ed->len = ed->pos = ed->anchor = ed->top = ed->left = 0;
    ed->preferred = NONE;
    ed->show_eol = 0;
    ed->prg = 0;
    s.order[s.count++] = slot;
    raise_editor(slot);
}
static void close_doc(void)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (large143())
        text_dispose143(&ed->large);
#endif
    ed->open = 0;
    ed->len = ed->pos = ed->anchor = 0;
    s.count--;
    s.drag = s.kmode = 0;
    if (s.count)
        raise_editor(s.order[s.count - 1]);
    else
    {
        s.active = NONE;
        ed = &s.windows[0];
        s.focus = F_MENU;
    }
}
static void focus_editor(void)
{
#ifdef REDE_GUI_EXTERNAL
    gui_focus = NONE;
#endif
    s.menu = NONE;
    s.context = 0;
    s.focus = ed->open ? F_EDITOR : F_MENU;
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    s.network_menu121 = 0;
    s.new_menu140 = 0;
    s.float_focus123 = 0;
#endif
#ifdef REDE_SHELL54
    if (TGadgetActive())
        s.focus = F_EDITOR;
#endif
}
static void help_show(void);
static void action(int a)
{
#ifdef REDE_GUI_EXTERNAL
    if (gui_modal149() >= 0)
        return;
#endif
    if (!enabled(a))
        return;
#ifdef REDE_EDIT_EXTERNAL
    int target141 = gui_target141();
#ifdef REDE_PRINT207
    if (a == A_PRINT207)
    {
        focus_editor();
        gui_raise(target141);
        int rc=gui_print207(target141);
        if(rc<0)open_modal(rc==-2?M_PRINT_QUEUED207:M_PRINT_ERROR207);
        return;
    }
#endif
    if (a == A_RUN144)
    {
        int run = gui_run_target144();
        focus_editor();
        if (!gui_run144(run))
            open_modal(M_DBASE_RUN229);
        return;
    }
    if (a == A_NEXT)
    {
        focus_editor();
        gui_next141(target141);
        return;
    }
    if (a == A_SAVE142 || a == A_SAVE_AS142)
    {
        focus_editor();
        gui_raise(target141);
        if (a == A_SAVE_AS142)
        {
            of_editor_save_show142(target141);
            return;
        }
        int rc = gui_save142(target141, GUI_SAVE, 0, 0, 0, 0);
        if (rc == 2)
            of_editor_save_show142(target141);
        else if (rc < 0)
            open_modal(M_SAVE_ERROR142);
        return;
    }
    if (target141 >= 0)
    {
        int op = 0;
        switch (a)
        {
        case A_CLOSE:
            op = GUI_ED_CLOSE;
            break;
        case A_UNDO143:
            op = GUI_ED_UNDO;
            break;
        case A_REDO143:
            op = GUI_ED_REDO;
            break;
        case A_CUT:
            op = GUI_ED_CUT;
            break;
        case A_COPY:
            op = GUI_ED_COPY;
            break;
        case A_PASTE:
            op = GUI_ED_PASTE;
            break;
        case A_ALL:
            op = GUI_ED_ALL;
            break;
        case A_MOVE:
            op = GUI_ED_MOVE;
            break;
        case A_SIZE:
            op = GUI_ED_SIZE;
            break;
        default:
            break;
        }
        if (op)
        {
            focus_editor();
            gui_raise(target141);
            if (gui_views[target141].kind == GUI_EDIT)
                gui_edit_action141(target141, op);
            else if (a == A_CLOSE)
            {
                gui_begin(target141, GUI_CLOSE);
                gui_finish(target141);
            }
            return;
        }
    }
#endif
#ifdef REDE_GUI_EXTERNAL
    if (a == A_NEW_MENU)
    {
        s.menu = s.tab = 0;
        s.row = 0;
        s.focus = F_MENU;
        s.new_menu140 = 1;
        s.new_row140 = 0;
        return;
    }
    if (a == A_SEARCH140)
    {
        u32 target = gui_focus >= 0 ? gui_views[gui_focus].id : gui_menu_target;
        focus_editor();
        search_show140(target);
        return;
    }
    search140.focus = 0;
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    if (a == A_NETWORK121 || a == A_DISPLAY211)
    {
        s.menu = s.tab = NETWORK_TAB121;
        s.row = a == A_DISPLAY211 ? DISPLAY_ROW211 : NETWORK_ROW121;
        s.focus = F_MENU;
        s.network_menu121 = a == A_DISPLAY211 ? 2 : 1;
        s.network_row121 = 0;
        return;
    }
#endif
#ifdef REDE_SHELL54
    if (a < A_ASCII || a > A_PUZZLE)
        TGadgetBlur();
#endif
    focus_editor();
    switch (a)
    {
#ifdef REDE_SHELL54
    case A_ASCII:
    case A_CALC:
    case A_CALENDAR:
    case A_PUZZLE:
        TGadgetOpen(a - A_ASCII + 1, RedeGetDate());
        s.editor_front = 0;
        s.focus = F_EDITOR;
        break;
#endif
#ifdef REDE_EDIT_EXTERNAL
    case A_NEW:
        if (!gui_launch(GUI_EDIT, 0, 0, ""))
            open_modal(gui_open_oom143() ? M_MEMORY143 : M_GUI_ERROR);
        break;
#else
    case A_NEW:
        new_doc();
        if (ed->open)
            ed->prg = 1;
        break;
    case A_CLOSE:
        if (ed->len)
            open_modal(M_CLOSE);
        else
            close_doc();
        break;
    case A_CUT:
    case A_COPY:
        s.cliplen = hi() - lo();
        for (int i = 0; i < s.cliplen; i++)
            s.clip[i] = ed->doc[lo() + i];
        if (a == A_CUT)
            erase();
        break;
    case A_PASTE:
        insert(s.clip, s.cliplen);
        break;
    case A_ALL:
        ed->anchor = 0;
        ed->pos = ed->len;
        visible();
        break;
    case A_MOVE:
        s.kmode = DR_MOVE;
        break;
    case A_SIZE:
        s.kmode = DR_SIZE;
        break;
    case A_NEXT:
        raise_editor(s.order[0]);
        break;
#endif
    case A_OPEN:
        of_show();
        break;
 #if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
 #ifdef REDE_GUI_EXTERNAL
    case A_DISPLAY25_211:
    case A_DISPLAY50_211:
    case A_DISPLAY60_212:
    case A_DISPLAY13225_213:
    case A_DISPLAY13243_213:
    case A_DISPLAY13250_213:
    case A_DISPLAY13260_213:
        display_change213((unsigned)(a-A_DISPLAY25_211));
        display_pending213=1;
        break;
    case A_POWER228:
        open_modal(M_POWER_CONFIRM228);
        break;
    case A_POWER_CONFIRM228:
    case A_START_GUI219:
        /* Save all modified editors before closing any. Other child programs
         * must be closed normally (they may own their own unsaved state). */
        if(s.count){open_modal(M_GUI_BUSY219);break;}
        for(unsigned i=0;i<GUI_LIMIT;i++)if(gui_views[i].id &&
            (gui_views[i].kind!=GUI_EDIT || (gui_views[i].editor_flags&GUI_EDIT_MODAL))){
            open_modal(M_GUI_BUSY219);return;
        }
        for(unsigned i=0;i<GUI_LIMIT;i++)if(gui_views[i].id &&
            (gui_views[i].editor_flags&GUI_EDIT_DIRTY220)){
            int rc=gui_save142((int)i,GUI_SAVE,0,0,0,GUI_SAVE_SWITCH220);
            if(rc==2){gui_raise((int)i);of_editor_save_show142((int)i);return;}
            if(rc!=1 && rc!=0){open_modal(M_SAVE_ERROR142);return;}
            if(!gui_views[i].id || (gui_views[i].editor_flags&GUI_EDIT_DIRTY220)){
                open_modal(M_SAVE_ERROR142);return;
            }
        }
        for(unsigned i=0;i<GUI_LIMIT;i++)if(gui_views[i].id){
            gui_begin((int)i,GUI_CLOSE);gui_finish((int)i);
        }
        if(gui_count)open_modal(M_GUI_BUSY219);
        else if(a==A_POWER_CONFIRM228)power_pending228=1;
        else start_gui219=1;
        break;
    case A_PRINTSET209:
        if (!gui_launch(GUI_PRINTSET209,0,0,"")) open_modal(M_GUI_ERROR);
        break;
    case A_FTP122:
    case A_DNS114:
    case A_NICA121:
    case A_NICB121:
    {
        u32 k = a == A_FTP122    ? GUI_FTP
                : a == A_DNS114  ? GUI_DNS
                : a == A_NICA121 ? GUI_NIC_A
                                 : GUI_NIC_B;
        if (!gui_launch(k, 0, 0, ""))
            open_modal(M_GUI_ERROR);
        break;
    }
#else
    case A_FTP122:
        ftp_show122();
        break;
    case A_DNS114:
        dns_show114();
        break;
    case A_NICA121:
    case A_NICB121:
        nic_show121(a == A_NICB121);
        break;
#endif
#endif
    case A_DOS:
#ifdef REDE_GUI_EXTERNAL
        if (!gui_launch(GUI_CONSOLE, 0, 0, ""))
            open_modal(M_GUI_ERROR);
#else
        dos_show();
#endif
        break;
#ifdef REDE_GUI_EXTERNAL
    case A_TABLE:
        if (!gui_launch(GUI_DESIGN,
                        dos_usb_active69 ? 'E'
                        : cd_active56    ? 'D'
                                         : 'C',
                        dos_usb_active69 ? dos_usb69.fat : 0,
                        dos_usb_active69 ? dos_usb_cwd69
                        : cd_active56    ? cd_cwd56
                                         : dos.cwd))
            open_modal(M_GUI_ERROR);
        break;
#else
    case A_TABLE:
        td_show();
        break;
#endif
    case A_HELP:
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
        if (s.help_open && s.help_modeless123)
        {
            s.float_focus123 = 2;
            break;
        }
#endif
        help_show();
        break;
    case A_ABOUT:
        open_modal(M_ABOUT);
        break;
    default:
        s.focus = F_MENU;
        break;
    }
}
static void popup(int tab)
{
#ifdef REDE_GUI_EXTERNAL
    if (s.menu < 0)
        gui_menu_target = gui_focus >= 0 ? gui_views[gui_focus].id : 0;
    search_cancel140();
    search140.drop = 0;
    search140.focus = 0;
    gui_focus = NONE;
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    s.float_focus123 = 0;
#endif
    s.context = 0;
    s.tab = tab;
    s.focus = F_MENU;
    s.menu = menus[tab].count ? tab : NONE;
    s.row = 0;
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    s.network_menu121 = 0;
    s.new_menu140 = 0;
#endif
}
static void menu_step(int delta)
{
    do
    {
        s.tab = (s.tab + delta + NTABS) % NTABS;
    } while (!menus[s.tab].count);
    if (s.menu >= 0)
        popup(s.tab);
}
static int menu_x(int x)
{
    for (int i = 0; i < NTABS; i++)
        if (x >= menus[i].x - 1 && x < menus[i].x + length(menus[i].title) + 1)
            return i;
    return NONE;
}
static int status_x(int x)
{
    for (int i = 0; i < NSTATS; i++)
        if (x >= statuses[i].x - 1 && x < statuses[i].x + length(statuses[i].label) + 1)
            return i;
    return NONE;
}
static void geometry(int x, int y, int w, int h)
{
    int nw = clamp(w, MINW, W), nh = clamp(h, MINH, H-2), keep_caret = 0;
    if (nw != ed->w || nh != ed->h)
    {
        int r, c;
        coords(ed->pos, &r, &c);
        keep_caret =
            r >= ed->top && r < ed->top + ed->h - 2 && c >= ed->left && c < ed->left + ed->w - 2;
    }
    ed->x = clamp(x, 0, W-2);
    ed->y = clamp(y, 1, H-2);
    ed->w = nw;
    ed->h = nh;
    /* Do not jump to the caret when dragging a manually scrolled window. */
    if (keep_caret)
        visible();
    else
        clamp_scroll();
}
static int mouse_pos(int x, int y)
{
    int rr = ed->top + clamp(y - ed->y - 1, 0, ed->h - 3);
    int p = line_index(rr);
    if (p < 0)
        return ed->len;
    return column_pos(p, ed->left + clamp(x - ed->x - 1, 0, ed->w - 3));
}
/* Hit testing uses the real window rectangle, never its shadow. */
static int editor_at(int x, int y)
{
    if (y < 1 || y >= H - 1)
        return NONE;
    for (int i = s.count - 1; i >= 0; i--)
    {
        struct editor_state *w = &s.windows[s.order[i]];
        if (x >= w->x && x < w->x + w->w && y >= w->y && y < w->y + w->h)
            return s.order[i];
    }
    return NONE;
}
static void context_open(int x, int y)
{
    s.menu = NONE;
    s.context = 1;
    s.ctxx = clamp(x, 0, W - CTX_W);
    s.ctxy = clamp(y, 1, H - 1 - CTX_H);
    s.ctxrow = 0;
    s.drag = s.kmode = 0;
    s.focus = F_EDITOR;
}
static void modal_accept(int button)
{
    int kind = s.modal;
    s.modal = 0;
    s.drag = DR_NONE;
    s.button_capture = NONE;
    if (kind == M_CLOSE && button == 0)
        close_doc();
#if defined(REDE_GUI_EXTERNAL) && !defined(REDE_GUI_CHILD)
    if(kind==M_POWER_CONFIRM228 && button==0) action(A_POWER_CONFIRM228);
#endif
}
#include "help.inc"
#if defined(REDE_SHELL54) || defined(REDE_DOS_HOST)
static void of_help130(void)
{
    help_show();
    (void)help_load(literal("file130"), (struct mo_string){0, 0});
}
#endif
#if defined(REDE_GUI_EXTERNAL)
static void gui_help(int topic)
{
    gui_focus = NONE;
    help_show();
    s.help_modeless123 = topic!=7;
    s.float_focus123 = 2;
    (void)help_load(literal(topic == 1   ? "ftp"
                            : topic == 2 ? "network"
                            : topic == 4 ? "search140"
                            : topic == 7 ? "preprocessor218"
                            : topic == 6 ? "print211"
                            : topic == 5 ? "index"
                                         : "file130"),
                    (struct mo_string){0, 0});
}
#elif defined(REDE_GUI_CHILD)
static int gui_child_topic;
static void ftp_help122(void)
{
    gui_child_topic = 1;
}
static void dns_help126(void)
{
    gui_child_topic = 2;
}
static void nic_help121(void)
{
    gui_child_topic = 2;
}
#elif defined(REDE_SHELL54) && defined(REDE_NETWORK70)
static void ftp_help122(void)
{
    if (!s.help_open || !s.help_modeless123)
        help_show();
    s.help_modeless123 = 1;
    s.float_focus123 = 2;
    if (!help_load(literal("ftp"), (struct mo_string){0, 0}))
    {
        help_close();
        s.float_focus123 = 1;
        ftpui122.msg =
            "Apply saves settings; /public is read-only. Apply saves and restarts the server.";
    }
}
static void dns_help126(void)
{
    help_show();
    s.help_modeless123 = 1;
    s.float_focus123 = 2;
    if (!help_load(literal("network"), (struct mo_string){0, 0}))
    {
        help_close();
        s.float_focus123 = 3;
        dnsui114.msg = "Enter primary and optional secondary DNS; Apply or Use DHCP.";
    }
}
static void nic_help121(void)
{
    help_show();
    s.help_modeless123 = 1;
    s.float_focus123 = 2;
    if (!help_load(literal("network"), (struct mo_string){0, 0}))
    {
        help_close();
        s.float_focus123 = 4 + nic_selected126;
        nicui121.msg = "Help: use a local IPv4 mask; one gateway only. Del clears.";
    }
}
#endif
static void mouse(int dx, int dy, int buttons, int wheel)
{
    /* Accumulate relative motion at character-cell resolution. Clamp before adding. */
    s.mx = clamp(s.mx + clamp(dx, -640, 640), 0, W*8-1);
    dy = clamp(dy, -400, 400) * H / 25;
    s.my = clamp(s.my + dy, 0, H * 16 - 1);
    int x = s.mx / 8, y = s.my / 16, pressed = (buttons & 1) && !(s.buttons & 1),
        held = buttons & 1;
    int right = (buttons & 2) && !(s.buttons & 2);
#if defined(REDE_GUI_EXTERNAL)
    if (pressed || right)
        gui_mouse_sequence++;
#endif
    s.buttons = buttons;
#ifdef REDE_GUI_EXTERNAL
    int modal149 = gui_modal149();
    if (modal149 >= 0 && !(s.help_open && !s.help_modeless123))
    {
        if (gui_focus != modal149)
            gui_raise(modal149);
        gui_begin(modal149, GUI_MOUSE);
        gui_request.x = x;
        gui_request.y = y;
        gui_request.pressed = pressed;
        gui_request.held = held;
        gui_request.wheel = wheel;
        gui_request.right = right;
        gui_request.field = (int)gui_mouse_sequence;
        gui_finish(modal149);
        return;
    }
#endif
    if (s.modal)
    {
        if (s.drag == DR_DIALOG)
        {
            if (!held)
            {
                s.drag = DR_NONE;
                return;
            }
            s.dragx = clamp(s.dragx + clamp(dx, -640, 640), 0, (W - DIALOG_W) * 8);
            s.dragy = clamp(s.dragy + clamp(dy, -400, 400), 16, (H - 1 - DIALOG_H) * 16);
            s.modalx = s.dragx / 8;
            s.modaly = s.dragy / 16;
            return;
        }
        int result = button_mouse(modal_hit(x, y), pressed, held);
        if (result >= 0)
        {
            modal_accept(result);
            return;
        }
        if (pressed && y == s.modaly && x >= s.modalx && x < s.modalx + DIALOG_W)
        {
            s.drag = DR_DIALOG;
            s.dragx = s.modalx * 8;
            s.dragy = s.modaly * 16;
        }
        return;
    }
#if defined(REDE_GUI_EXTERNAL)
    if (s.help_open && !s.help_modeless123)
    {
        help_mouse(x, y, dx, dy, pressed, held, wheel);
        return;
    }
    if (gui_capture >= 0)
    {
        (void)gui_mouse(x, y, pressed, held, wheel, right);
        return;
    }
    if (!of.open && !(s.help_open && s.float_focus123 == 2 && !search140.focus) && s.menu < 0 &&
        search_mouse140(x, y, pressed, held, wheel))
        return;
    if (!of.open && !dos.open && s.menu < 0 && !s.context && !s.drag)
    {
        if (TGadgetActive() && gui_focus < 0 && s.float_focus123 != 2 &&
            TGadgetMouse(x, y, pressed, held))
        {
            s.editor_front = 0;
            s.focus = F_EDITOR;
            return;
        }
        int hithelp = s.help_open && y >= 1 && y < H - 1 && x >= s.help_view.x &&
                      x < s.help_view.x + s.help_view.w && y >= s.help_view.y &&
                      y < s.help_view.y + s.help_view.h;
        int hiteditor = s.editor_front && ed->open && x >= ed->x && x < ed->x + ed->w &&
                        y >= ed->y && y < ed->y + ed->h;
        if (s.help_open && s.float_focus123 == 2 && (hithelp || s.drag || s.button_capture >= 0))
        {
            help_mouse(x, y, dx, dy, pressed, held, wheel);
            return;
        }
        if (y > 0 && y < H - 1 && (gui_focus >= 0 || (!hiteditor && !hithelp)))
            if (gui_mouse(x, y, pressed, held, wheel, right))
                return;
        if (hithelp)
        {
            if (pressed)
            {
                gui_focus = NONE;
                s.float_focus123 = 2;
            }
            help_mouse(x, y, dx, dy, pressed, held, wheel);
            return;
        }
        if ((pressed || right) && y > 0 && y < H - 1)
        {
            gui_focus = NONE;
            s.float_focus123 = 0;
        }
    }
    if (s.help_open && s.float_focus123 == 2 && (s.drag || s.button_capture >= 0))
    {
        help_mouse(x, y, dx, dy, pressed, held, wheel);
        return;
    }
#elif defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    if (s.help_open && !s.help_modeless123)
    {
        help_mouse(x, y, dx, dy, pressed, held, wheel);
        return;
    }
    if ((db.open || nic_windows126[0].open || nic_windows126[1].open || ftpui122.open ||
         dnsui114.open || (s.help_open && s.help_modeless123)) &&
        !of.open && !td.open && !dos.open)
    {
        int hdb = db.open && y >= 1 && y < H - 1 && x >= db.x && x < db.x + db.w && y >= db.y &&
                  y < db.y + db.h;
        if (db.open && db.drag)
        {
            db_mouse(x, y, pressed, held, wheel);
            if (!db.open)
                s.float_focus123 = 0;
            return;
        }
        int hithelp = s.help_open && y >= 1 && y < H - 1 && x >= s.help_view.x &&
                      x < s.help_view.x + s.help_view.w && y >= s.help_view.y &&
                      y < s.help_view.y + s.help_view.h;
        int hftp = ftp_inside123(x, y), hdns = dns_inside125(x, y);
        int editor_top = y >= 1 && y < H - 1 && s.float_focus123 == 0 && s.editor_front &&
                         ed->open && x >= ed->x && x < ed->x + ed->w && y >= ed->y &&
                         y < ed->y + ed->h;
        for (int i = 0; i < 2; i++)
            if (nic_windows126[i].open &&
                (nic_windows126[i].drag || nic_windows126[i].capture != NONE))
            {
                nic_selected126 = i;
                nic_mouse121(x, y, pressed, held);
                return;
            }
        if (dnsui114.open && (dnsui114.drag || dnsui114.capture))
        {
            dns_mouse114(x, y, pressed, held);
            return;
        }
        if (ftpui122.open && (ftpui122.drag || ftpui122.scroll || ftpui122.capture != NONE))
        {
            ftp_mouse122(x, y, pressed, held, wheel);
            return;
        }
        if (s.help_open && s.float_focus123 == 2 && (s.drag || s.button_capture >= 0))
        {
            help_mouse(x, y, dx, dy, pressed, held, wheel);
            return;
        }
        /* If a desktop gadget is in front, route its mouse capture before the floating panels. */
        if (!s.float_focus123 && TGadgetActive() && !editor_top && s.menu < 0 && !s.context &&
            !s.drag && TGadgetMouse(x, y, pressed, held))
        {
            s.editor_front = 0;
            s.focus = F_EDITOR;
            return;
        }
        if (s.menu < 0 && !s.context && !s.drag && !editor_top)
        {
            if (hdb && s.float_focus123 == 6)
            {
                db_mouse(x, y, pressed, held, wheel);
                if (!db.open)
                    s.float_focus123 = 0;
                return;
            }
            if (s.float_focus123 >= 4 && s.float_focus123 <= 5 &&
                nic_inside126(s.float_focus123 - 4, x, y))
            {
                nic_selected126 = s.float_focus123 - 4;
                nic_mouse121(x, y, pressed, held);
                return;
            }
            if (hdns && s.float_focus123 == 3)
            {
                dns_mouse114(x, y, pressed, held);
                return;
            }
            if (hftp && s.float_focus123 == 1)
            {
                ftp_mouse122(x, y, pressed, held, wheel);
                return;
            }
            if (hithelp)
            {
                if (pressed)
                    s.float_focus123 = 2;
                help_mouse(x, y, dx, dy, pressed, held, wheel);
                return;
            }
            if (hftp)
            {
                if (pressed)
                    s.float_focus123 = 1;
                ftp_mouse122(x, y, pressed, held, wheel);
                return;
            }
            if (hdns)
            {
                if (pressed)
                    s.float_focus123 = 3;
                dns_mouse114(x, y, pressed, held);
                return;
            }
            for (int i = 1; i >= 0; i--)
                if (nic_inside126(i, x, y))
                {
                    nic_selected126 = i;
                    if (pressed)
                        s.float_focus123 = 4 + i;
                    nic_mouse121(x, y, pressed, held);
                    return;
                }
            if (hdb)
            {
                if (pressed)
                    s.float_focus123 = 6;
                db_mouse(x, y, pressed, held, wheel);
                if (!db.open)
                    s.float_focus123 = 0;
                return;
            }
        }
        if (pressed || right)
            s.float_focus123 = 0;
    }
#else
    if (s.help_open)
    {
        help_mouse(x, y, clamp(dx, -640, 640), clamp(dy, -400, 400), pressed, held, wheel);
        return;
    }
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)

#endif
    if (of.open)
    {
#if defined(REDE_SHELL54) || defined(REDE_DOS_HOST)
        if (right)
        {
            of_right130(x, y);
            return;
        }
#endif
        of_mouse(x, y, pressed, held, wheel);
        return;
    }
 #if !defined(REDE_SHELL54) || !defined(REDE_NETWORK70)
    if (db.open)
    {
        db_mouse(x, y, pressed, held, wheel);
        return;
    }
#endif
 #ifndef REDE_GUI_EXTERNAL
    if (td.open)
    {
        td_mouse(x, y, pressed, held, wheel);
        return;
    }
#endif
#ifndef REDE_GUI_EXTERNAL
    if (dos.open)
    {
        if (wheel)
            dos.scroll =
                clamp(dos.scroll + clamp(wheel, -127, 127) * 3, 0, max(0, dos.count - DOS_VIEW));
        if (pressed && y == 1 && x >= 45 && x <= 48 && !dos.confirm)
        {
#ifdef REDE_NETWORK70
            dos_app_stop70();
            for (unsigned i = 0; i < sizeof dos.input; i++)
                dos.input[i] = 0;
            dos_clear_input();
#endif
            dos.open = 0;
        }
        return;
    }
#endif
#ifdef REDE_SHELL54
    if (s.menu < 0 && !s.context && !s.drag &&
        !(s.editor_front && ed->open && x >= ed->x && x < ed->x + ed->w && y >= ed->y &&
          y < ed->y + ed->h && y > 0 && y < H-1) &&
        TGadgetMouse(x, y, pressed, held))
    {
        s.editor_front = 0;
        s.focus = F_EDITOR;
        return;
    }
#endif
    if (s.context)
    {
        int rx = x - s.ctxx, ry = y - s.ctxy;
        if (rx >= 1 && rx < CTX_W - 1 && ry >= 1 && ry <= 4)
        {
            s.ctxrow = ry - 1;
            if (pressed)
            {
                int a = context_items[s.ctxrow].action;
                if (enabled(a))
                    action(a);
            }
            if (!right)
                return;
        }
        if (pressed || right)
        {
            s.context = 0;
            if (!right)
                return;
        }
        else
            return;
    }
    if (wheel && !s.drag && s.menu < 0 && !pressed && !right)
    {
        int slot = editor_at(x, y);
        if (slot >= 0)
        {
            struct editor_state *saved = ed;
            ed = &s.windows[slot];
            TScrollBar b = scrollbar(1);
            scroll_to(&b, b.offset - clamp(wheel, -127, 127) * WHEEL_LINES);
            ed = saved;
        }
    }
    if (s.drag)
    {
        if (!held)
        {
            s.drag = 0;
            return;
        }
        if (s.drag == DR_VSCROLL || s.drag == DR_HSCROLL)
        {
            scrollbar_drag(x, y);
            return;
        }
        if (s.drag == DR_MOVE)
        {
            /* Relative motion continues after the pointer reaches a screen edge. */
            s.dragx = clamp(s.dragx + clamp(dx, -640, 640), 0, (W-2) * 8);
            s.dragy = clamp(s.dragy + clamp(dy, -400, 400), 16, (H - 2) * 16);
            geometry(s.dragx / 8, s.dragy / 16, ed->w, ed->h);
        }
        else if (s.drag == DR_SIZE)
        {
            s.dragx = clamp(s.dragx + clamp(dx, -640, 640), MINW * 8, W * 8);
            s.dragy = clamp(s.dragy + clamp(dy, -400, 400), MINH * 16, (H - 2) * 16);
            geometry(ed->x, ed->y, s.dragx / 8, s.dragy / 16);
        }
        else
        {
            if (y <= ed->y && ed->top > 0)
                ed->top--;
            if (y >= ed->y + ed->h - 1 && line_index(ed->top + ed->h - 2) >= 0)
                ed->top++;
            if (x <= ed->x && ed->left > 0)
                ed->left--;
            if (x >= ed->x + ed->w - 1 && ed->left < CAP)
                ed->left++;
            setpos(mouse_pos(x, y), 1);
        }
        return;
    }
    if (s.menu >= 0)
    {
        int t = menu_x(x);
        if (y == 0 && t >= 0)
        {
            if (t != s.menu && menus[t].count)
                popup(t);
            else if (pressed)
                focus_editor();
            return;
        }
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
        if (s.menu == NETWORK_TAB121 && s.network_menu121 && x >= NETWORK_X121 &&
            x < NETWORK_X121 + NETWORK_W121 && y >= SUB_Y211 &&
            y < SUB_Y211 + SUB_COUNT211 + 2)
        {
            if (y > SUB_Y211 && y <= SUB_Y211 + SUB_COUNT211)
            {
                int row = y - SUB_Y211 - 1;
                if (SUB_ITEMS211[row].action && enabled(SUB_ITEMS211[row].action))
                {
                    s.network_row121 = row;
                    if (pressed)
                        action(SUB_ITEMS211[row].action);
                }
            }
            return;
        }
#endif
#ifdef REDE_GUI_EXTERNAL
        if (s.menu == 0 && s.new_menu140 && x >= menus[0].x - 1 + menu_width144(&menus[0]) &&
            x < menus[0].x - 1 + menu_width144(&menus[0]) + 19 && y >= 1 && y < 5)
        {
            if (y == 2 || y == 3)
            {
                s.new_row140 = y - 2;
                if (pressed)
                    action(new_items140[s.new_row140].action);
            }
            return;
        }
#endif
        const struct menu *m = &menus[s.menu];
        if (x >= m->x - 1 && x < m->x - 1 + menu_width144(m) && y >= 2 && y < 2 + m->count)
        {
            int row = y - 2, a = m->items[row].action;
            if (!a)
                return;
            s.row = row;
#ifdef REDE_GUI_EXTERNAL
            if (a == A_NEW_MENU)
            {
                if (!s.new_menu140)
                    action(a);
                return;
            }
            s.new_menu140 = 0;
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
            if (a == A_NETWORK121 || a == A_DISPLAY211)
            {
                if (s.network_menu121 != (a == A_DISPLAY211 ? 2 : 1))
                    action(a);
                return;
            }
            s.network_menu121 = 0;
#endif
            if (pressed)
            {
                action(a);
            }
            return;
        }
        if (pressed)
        {
            focus_editor();
            return;
        }
    }
    if (right)
    {
        int slot = editor_at(x, y);
        if (slot >= 0)
        {
            raise_editor(slot);
            context_open(x, y);
        }
        return;
    }
    if (!pressed)
        return;
    s.kmode = 0;
    if (y == 0)
    {
        int t = menu_x(x);
        if (t >= 0 && menus[t].count)
            popup(t);
        return;
    }
    if (y == H - 1)
    {
        int t = status_x(x);
        if (t >= 0)
        {
            s.status = t;
            action(statuses[t].action);
        }
        return;
    }
    /* Shadows are not hit targets. Find the topmost actual frame/cell. */
    int slot = editor_at(x, y);
    if (slot < 0)
        return;
    raise_editor(slot);
    s.focus = F_EDITOR;
    if (y == ed->y)
    {
        if (x >= ed->x + 1 && x <= ed->x + 3)
            action(A_CLOSE);
        else
        {
            s.drag = DR_MOVE;
            s.dragx = ed->x * 8;
            s.dragy = ed->y * 16;
        }
    }
    else if (x == ed->x + ed->w - 1 && y == ed->y + ed->h - 1)
    {
        s.drag = DR_SIZE;
        s.dragx = ed->w * 8;
        s.dragy = ed->h * 16;
    }
    else if (scrollbar_press(x, y, 1) || scrollbar_press(x, y, 0))
        return;
    else if (x > ed->x && x < ed->x + ed->w - 1 && y > ed->y && y < ed->y + ed->h - 1)
    {
        setpos(mouse_pos(x, y), 0);
        s.drag = DR_SELECT;
    }
}
#ifdef REDE_GUI_EXTERNAL
/* Stable round robin by live slot, not by the Z order changed by raising.
 * DBASEC is a group with its own FORM and log windows; help and gadgets
 * are shell-owned modeless windows, not additional processes. */
static int gui_task147(int slot, int direction, int enter)
{
    gui_begin(slot, GUI_TASK_SWITCH);
    gui_request.field = direction;
    gui_request.pressed = enter;
    return gui_reply(slot) && gui_request.search_result == 1;
}
static void switch_task147(int direction)
{
    enum
    {
        GADGET_BASE = GUI_LIMIT,
        HELP_SLOT = GUI_LIMIT + 4,
        TASK_COUNT = GUI_LIMIT + 5
    };
    if (s.modal || of.open || dos.open || (s.help_open && !s.help_modeless123) || s.buttons ||
        gui_capture >= 0 || search140.focus || search140.drag || search140.capture >= 0)
        return;
    if (gui_focus >= 0 && (gui_views[gui_focus].editor_flags & GUI_EDIT_MODAL))
        return;
    int current = gui_focus;
    if (current < 0)
    {
        if (s.help_open && s.float_focus123 == 2)
            current = HELP_SLOT;
        else if (TGadgetActive())
            current = GADGET_BASE + TGadgetActive() - 1;
    }
    if (current >= 0 && current < (int)GUI_LIMIT && gui_views[current].kind == GUI_DBASEC &&
        gui_task147(current, direction, 0))
    {
        focus_editor();
        gui_raise(current);
        return;
    }
    int base = current < 0 ? (direction > 0 ? TASK_COUNT - 1 : 0) : current;
    for (int step = 1; step <= TASK_COUNT; step++)
    {
        int next = (base + TASK_COUNT + step * direction) % TASK_COUNT;
        if (next < (int)GUI_LIMIT)
        {
            if (!gui_views[next].id)
                continue;
            if (gui_views[next].kind == GUI_DBASEC && !gui_task147(next, direction, 1))
                continue;
            focus_editor();
            gui_raise(next);
            return;
        }
        if (next == HELP_SLOT)
        {
            if (!s.help_open || !s.help_modeless123)
                continue;
            focus_editor();
            TGadgetBlur();
            s.float_focus123 = 2;
            s.editor_front = 0;
            s.focus = F_EDITOR;
            return;
        }
        if (TGadgetFocus(next - GADGET_BASE + 1))
        {
            focus_editor();
            s.editor_front = 0;
            s.focus = F_EDITOR;
            return;
        }
    }
}
#endif
static void key(u32 scan, u32 ch, u32 flags)
{
    if (flags & 1)
        return;
#ifdef REDE_GUI_EXTERNAL
    int modal149 = gui_modal149();
    if (modal149 >= 0 && !(s.help_open && !s.help_modeless123))
    {
        if (gui_focus != modal149)
            gui_raise(modal149);
        if ((scan == 0x0f && (flags & 4)) || scan == 0x3c)
            return;
        gui_key_flags198(scan, ch, flags);
        return;
    }

    if (scan == 0x0f && (flags & 4))
    {
        switch_task147(flags & 8 ? -1 : 1);
        return;
    }
#endif
    if (s.modal)
    {
        if (ch == 27 || ch == 'n' || ch == 'N')
        {
            modal_accept(1);
            return;
        }
        if (s.modal == M_CLOSE || s.modal == M_POWER_CONFIRM228)
        {
            if (ch == 'y' || ch == 'Y' || ch == 'j' || ch == 'J')
            {
                modal_accept(0);
                return;
            }
            if (ch == 9 || scan == 0x4b || scan == 0x4d)
                s.modalbutton ^= 1;
            else if (ch == 13 || ch == ' ')
                modal_accept(s.modalbutton);
        }
        else if (ch == 13 || ch == ' ')
            modal_accept(0);
        return;
    }
#if defined(REDE_GUI_EXTERNAL)
    if (s.help_open && !s.help_modeless123)
    {
        help_key(scan, ch);
        return;
    }
    if (scan == 0x3c && !of.open && !dos.open &&
        !(gui_focus >= 0 && (gui_views[gui_focus].editor_flags & GUI_EDIT_MODAL)))
    {
        direct267 = !!(flags & 32);
        action(A_RUN144);
        direct267 = 0;
        return;
    }
    if (!of.open && !dos.open && s.menu < 0)
    {
#ifdef REDE_EDIT_EXTERNAL
        if (gui_focus >= 0 && (gui_views[gui_focus].editor_flags & GUI_EDIT_MODAL))
        {
            gui_key_flags198(scan, ch, flags);
            return;
        }
#endif
        if (scan == 0x44 && (gui_focus >= 0 || search140.focus || s.float_focus123 == 2))
        {
            popup(s.tab);
            return;
        }
        if (search140.open && search140.focus)
        {
            search_key140(scan, ch);
            return;
        }
        if (ch == 15)
        {
            action(A_OPEN);
            return;
        }
        if (gui_focus >= 0)
        {
#ifdef REDE_EDIT_EXTERNAL
#ifdef REDE_PRINT207
            if ((ch == 16 || ((flags & 32u) && scan == 0x19)) && gui_views[gui_focus].kind == GUI_EDIT)
            {
                action(A_PRINT207);
                return;
            }
#endif
            if (ch == 19 && gui_views[gui_focus].kind == GUI_EDIT)
            {
                action(A_SAVE142);
                return;
            }
            if ((ch == 26 || ch == 25) && gui_views[gui_focus].kind == GUI_EDIT)
            {
                action(ch == 26 ? A_UNDO143 : A_REDO143);
                return;
            }
            if (ch == 14)
            {
                action(A_NEW);
                return;
            }
            if (scan == 0x41)
            {
                action(A_NEXT);
                return;
            }
            if (scan == 0x42)
            {
                action(A_DOS);
                return;
            }
            if (scan == 0x43)
            {
                action(A_TABLE);
                return;
            }
#endif
            gui_key_flags198(scan, ch, flags);
            return;
        }
        if (s.help_open && s.float_focus123 == 2)
        {
            help_key(scan, ch);
            return;
        }
    }
#elif defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    if (s.help_open && !s.help_modeless123)
    {
        help_key(scan, ch);
        return;
    }
    if (!of.open && !td.open && !dos.open && s.menu < 0)
    {
        if (db.open && s.float_focus123 == 6 && scan != 0x44)
        {
            db_key(scan, ch);
            if (!db.open)
                s.float_focus123 = 0;
            return;
        }
        if (s.float_focus123 && scan == 0x44)
        {
            s.float_focus123 = 0;
            popup(s.tab);
            return;
        }
        if (s.float_focus123 >= 4 && s.float_focus123 <= 5 &&
            nic_windows126[s.float_focus123 - 4].open)
        {
            nic_selected126 = s.float_focus123 - 4;
            nic_key121(scan, ch);
            return;
        }
        if (dnsui114.open && s.float_focus123 == 3)
        {
            dns_key114(scan, ch);
            return;
        }
        if (ftpui122.open && s.float_focus123 == 1)
        {
            ftp_key122(scan, ch);
            return;
        }
        if (s.help_open && s.help_modeless123 && s.float_focus123 == 2)
        {
            help_key(scan, ch);
            return;
        }
    }
#else
    if (s.help_open)
    {
        help_key(scan, ch);
        return;
    }
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)

#endif
    if (of.open)
    {
        of_key(scan, ch);
        return;
    }
 #if !defined(REDE_SHELL54) || !defined(REDE_NETWORK70)
    if (db.open)
    {
        db_key(scan, ch);
        return;
    }
#endif
 #ifndef REDE_GUI_EXTERNAL
    if (td.open)
    {
        td_key(scan, ch);
        return;
    }
#endif
#ifndef REDE_GUI_EXTERNAL
    if (dos.open)
    {
        if (scan == 0x3b && !dos.confirm)
            help_show();
        else
            dos_key(scan, ch);
        return;
    }
#endif
#ifdef REDE_SHELL54
    if (ch == '=' && s.focus == F_MENU)
    {
        popup(NTABS - 1);
        return;
    }
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    if (s.menu == NETWORK_TAB121 && s.network_menu121)
    {
        if (ch == 27 || scan == 0x4b)
        {
            s.network_menu121 = 0;
            return;
        }
        if (scan == 0x44)
        {
            focus_editor();
            return;
        }
        if (scan == 0x48 || scan == 0x50)
        {
            do
            {
                s.network_row121 = (s.network_row121 + SUB_COUNT211 + (scan == 0x48 ? -1 : 1)) %
                                   SUB_COUNT211;
            } while (!SUB_ITEMS211[s.network_row121].action || !enabled(SUB_ITEMS211[s.network_row121].action));
            return;
        }
        if (ch == 13 || ch == ' ')
        {
            action(SUB_ITEMS211[s.network_row121].action);
            return;
        }
        return;
    }
    if (s.menu == NETWORK_TAB121 && (s.row == NETWORK_ROW121 || (menus[s.menu].items[s.row].action == A_DISPLAY211)) && scan == 0x4d)
    {
        action(menus[s.menu].items[s.row].action);
        return;
    }
#endif
#ifdef REDE_GUI_EXTERNAL
    if (s.menu == 0 && s.new_menu140)
    {
        if (scan == 0x44)
        {
            focus_editor();
            return;
        }
        if (ch == 27 || scan == 0x4b)
        {
            s.new_menu140 = 0;
            return;
        }
        if (scan == 0x48 || scan == 0x50)
        {
            s.new_row140 ^= 1;
            return;
        }
        if (ch == 13 || ch == ' ')
        {
            action(new_items140[s.new_row140].action);
            return;
        }
        return;
    }
    if (s.menu == 0 && s.row == 0 && scan == 0x4d)
    {
        action(A_NEW_MENU);
        return;
    }
#endif
    if (scan == 0x43)
    {
        action(A_TABLE);
        return;
    }
    if (scan == 0x42)
    {
        action(A_DOS);
        return;
    }
#ifdef REDE_SHELL54
    if (scan != 0x44 && s.focus == F_EDITOR && s.menu < 0 && !s.context && TGadgetKey(scan, ch))
    {
        if (!TGadgetActive())
            focus_editor();
        return;
    }
#endif

    if (s.context)
    {
        if (ch == 27 || scan == 0x44)
        {
            s.context = 0;
            return;
        }
        if (scan == 0x48 || scan == 0x50)
        {
            s.ctxrow = (s.ctxrow + (scan == 0x48 ? 3 : 1)) % 4;
            return;
        }
        if (ch == 13 || ch == ' ')
        {
            action(context_items[s.ctxrow].action);
            return;
        }
        if (ch == 1 || ch == 3 || ch == 22 || ch == 24)
        {
            action(ch == 1 ? A_ALL : ch == 3 ? A_COPY : ch == 22 ? A_PASTE : A_CUT);
            return;
        }
        return;
    }

    if (s.kmode)
    {
        if (ch == 27 || ch == 13)
        {
            s.kmode = 0;
            return;
        }
        int dx = (scan == 0x4d) - (scan == 0x4b), dy = (scan == 0x50) - (scan == 0x48);
        if (!ch && (dx || dy))
        {
            if (s.kmode == DR_MOVE)
                geometry(ed->x + dx, ed->y + dy, ed->w, ed->h);
            else
                geometry(ed->x, ed->y, ed->w + dx, ed->h + dy);
        }
        return;
    }
    if (scan == 0x3b)
    {
        action(A_HELP);
        return;
    }
#ifdef REDE_GUI_EXTERNAL
    if (ch == 14)
    {
        action(A_NEW);
        return;
    }
#else
    if (scan == 0x3c || ch == 14)
    {
        action(A_NEW);
        return;
    }
#endif
    if (scan == 0x3e)
    {
        action(A_CLOSE);
        return;
    }
    if (scan == 0x3f)
    {
        action(A_MOVE);
        return;
    }
    if (scan == 0x40)
    {
        action(A_SIZE);
        return;
    }
    if (scan == 0x41)
    {
        action(A_NEXT);
        return;
    }
    if (scan == 0x44)
    {
        if (s.focus == F_MENU)
            focus_editor();
        else
        {
            s.menu = NONE;
            s.focus = F_MENU;
        }
        return;
    }
    if (s.focus != F_EDITOR)
    {
        if (ch == 27)
        {
            focus_editor();
            return;
        }
        if (ch == 9)
        {
            s.menu = NONE;
            s.focus = s.focus == F_MENU ? F_STATUS : F_MENU;
            return;
        }
        if (s.focus == F_STATUS)
        {
            if (scan == 0x4b)
                s.status = (s.status + NSTATS - 1) % NSTATS;
            else if (scan == 0x4d)
                s.status = (s.status + 1) % NSTATS;
            else if (ch == 13 || ch == ' ')
                action(statuses[s.status].action);
            else if (scan == 0x48)
                s.focus = F_MENU;
            return;
        }
        if (scan == 0x4b)
            menu_step(-1);
        else if (scan == 0x4d)
            menu_step(1);
        else if (s.menu >= 0 && (scan == 0x48 || scan == 0x50))
        {
            int n = menus[s.menu].count;
            do
            {
                s.row = (s.row + n + (scan == 0x48 ? -1 : 1)) % n;
            } while (!menus[s.menu].items[s.row].action);
        }
        else if (ch == 13 || ch == ' ' || scan == 0x50)
        {
            if (s.menu < 0)
                popup(s.tab);
            else
                action(menus[s.menu].items[s.row].action);
        }
        else if (ch == 'f' || ch == 'F')
            popup(0);
        else if (ch == 'e' || ch == 'E')
            popup(1);
        else if (ch == 'w' || ch == 'W')
            popup(
#ifdef REDE_GUI_EXTERNAL
                3
#else
                4
#endif
            );
        else if (ch == 'h' || ch == 'H')
            popup(
#ifdef REDE_GUI_EXTERNAL
                4
#else
                5
#endif
            );
        return;
    }
 #ifndef REDE_EDIT_EXTERNAL
    if (!ed->open)
        return;
    if (scan == 0x57)
    {
        ed->show_eol = !ed->show_eol;
        clamp_scroll();
        return;
    }
    if (scan == 0x52 && (flags & (0x20u | 8u)))
    {
        action(flags & 0x20u ? A_COPY : A_PASTE);
        return;
    }
    if (ch == 1)
    {
        action(A_ALL);
        return;
    }
    if (ch == 3)
    {
        action(A_COPY);
        return;
    }
    if (ch == 24)
    {
        action(A_CUT);
        return;
    }
    if (ch == 22)
    {
        action(A_PASTE);
        return;
    }
    if (ch == 27)
    {
        ed->anchor = ed->pos;
        s.focus = F_MENU;
        return;
    }
    if (ch == 8)
    {
        if (selection())
            erase();
        else if (ed->pos > 0)
            remove_range(doc_prev(ed->pos), ed->pos);
        return;
    }
    if (ch == 13 || ch == 10)
    {
        insert_char('\n');
        return;
    }
    if (ch == 9)
    {
        static const u8 spaces[4] = {' ', ' ', ' ', ' '};
        insert(spaces, 4);
        return;
    }
    if (ch >= 32 && ch != 127 && ch <= 0x10ffffu)
    {
        unsigned u = utf59_key(ch);
        if (u >= 32 && !(u >= 127 && u < 160))
        {
            insert_char(u);
            return;
        }
    }
    if (scan == 0x53)
    {
        if (selection())
            erase();
        else if (ed->pos < ed->len)
            remove_range(ed->pos, doc_next(ed->pos));
    }
    else if (scan == 0x4b)
        setpos(!(flags & 8u) && selection() ? lo() : doc_prev(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x4d)
        setpos(!(flags & 8u) && selection() ? hi() : doc_next(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x47)
        setpos(line_start(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x4f)
        setpos(line_end(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x48)
        vertical(-1, (flags & 8u) != 0);
    else if (scan == 0x50)
        vertical(1, (flags & 8u) != 0);
    else if (scan == 0x49)
        vertical(-(ed->h - 2), (flags & 8u) != 0);
    else if (scan == 0x51)
        vertical(ed->h - 2, (flags & 8u) != 0);
#endif
}
static char *number(char *p, int n)
{
    char b[10];
    int i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        *p++ = b[--i];
    return p;
}
static void shadow_cell(int x, int y)
{
    if (x >= 0 && x < W && y >= 1 && y < H - 1)
    {
        int at = y * W + x;
        s.frame[at] = (u16)((s.frame[at] & 0xff) | (SHADOW_ATTR << 8));
    }
}
static void rectangle_shadow(int x, int y, int w, int h)
{
    for (int j = y + 1; j <= min(y + h, H - 2); j++)
        shadow_cell(x + w, j);
    for (int i = x + 1; i < min(x + w, W); i++)
        shadow_cell(i, y + h);
}
#ifdef REDE_EDIT_EXTERNAL
static void editor(int active)
{
    (void)active;
}
#else
#ifdef REDE_SHELL54
#include "prg_highlight.h"
#endif
static void editor(int active)
{
    int x = ed->x, y = ed->y, w = ed->w, h = ed->h;
    rectangle_shadow(x, y, w, h);
    /* Clip all writes to the work area: menu and status always own rows 0,H-1. */
    fill(x + 1, y + 1, w - 2, h - 2, ' ', 0x1e);
    for (int j = 1; j < h - 1; j++)
    {
        cell(x, y + j, 179, 0x1f);
        cell(x + w - 1, y + j, 179, 0x1f);
    }
    for (int i = 1; i < w - 1; i++)
    {
        cell(x + i, y, 196, 0x1f);
        cell(x + i, y + h - 1, 196, 0x1f);
    }
    cell(x, y, 218, 0x1f);
    cell(x + w - 1, y, 191, 0x1f);
    cell(x, y + h - 1, 192, 0x1f);
    cell(x + w - 1, y + h - 1, 217, 0x1f);
    text(x + 1, y, "[X]", 0x1f, x + w - 1);
    text(x + max(5, (w - 8) / 2), y, " Editor ", 0x1f, x + w - 1);
    cell(x + w - 1, y + h - 1, 0xd9, 0x1e);
    int r, c;
    coords(ed->pos, &r, &c);
    char label[32], *p = label;
    *p++ = ' ';
    *p++ = 'Z';
    *p++ = ':';
    p = number(p, r + 1);
    *p++ = ' ';
    *p++ = 'S';
    *p++ = 'p';
    *p++ = ':';
    p = number(p, c + 1);
    *p++ = ' ';
    *p = 0;
    text(x + 1, y + h - 1, label, 0x1f, x + 1 + POSITION_CELLS);
    draw_scrollbar(0);
    draw_scrollbar(1);
#ifdef REDE_SHELL54
 #ifndef REDE_DYNAMIC_EDITOR
    static u8 syntax[CAP];
    if (ed->prg)
        prg_highlight141(ed->doc, ed->len, syntax);
#endif
#endif
    int a = lo(), b = hi();
    int p0 = line_index(ed->top);
    for (int j = 0; j < h - 2 && p0 >= 0; j++)
    {
        int end = line_end(p0), col = 0, index = p0;
#ifdef REDE_DYNAMIC_EDITOR
        int block = 0, inactive = 0;
        if (ed->large.rows)
        {
            text_line143 *line = &ed->large.lines[ed->top + j];
            block = line->block;
            inactive = line->inactive;
        }
        else if (ed->prg)
        {
            int at = 0, width;
            branches265 scan = {.includes=&ed->large.sources, .data=ed->large.data, .gap=ed->large.gap,
                .skip=ed->large.cap-ed->large.len, .frame={.active=1}};
            while (at < p0)
            {
                inactive265(&scan,at,text_line_end143(&ed->large,at),block);
                at = text_scan_line143(&ed->large, at, &block, &width, UTF59_CUSTOM);
            }
            inactive = inactive265(&scan,p0,end,block);
        }
        text_lexer143 lexer = {p0, p0, 0x1e, block, 0};
#endif
        while (index < end && col < ed->left + w - 2)
        {
            int q;
            u8 glyph[10];
            unsigned u = doc_decode143(index, &q);
            int n = utf59_cells(u, UTF59_CUSTOM, glyph);
            for (int k = 0; k < n; k++, col++)
                if (col >= ed->left && col < ed->left + w - 2)
                    cell(x + 1 + col - ed->left, y + 1 + j, glyph[k],
                         index >= a && index < b ? 0x70 :
#ifdef REDE_SHELL54
#ifdef REDE_DYNAMIC_EDITOR
                         ed->prg ? (inactive ? 0x17 : text_style143(&ed->large, &lexer, index, end))
                         :
#else
                         ed->prg ? syntax[index]
                         :
#endif
#endif
                         u >= 0x110000u ? 0x1d
                         : n > 1        ? 0x1b
                                        : 0x1e);
            index = q;
        }
        if (index == end && end < ed->len)
        {
            int marks = eol59_width(end);
            const char *mark =
                doc_byte143(end) == '\r' ? (marks == 8 ? "\\x0D\\x0A" : "\\x0D") : "\\x0A";
            if (marks)
            {
                for (int k = 0; k < marks; k++, col++)
                    if (col >= ed->left && col < ed->left + w - 2)
                        cell(x + 1 + col - ed->left, y + 1 + j, mark[k],
                             end >= a && end < b ? 0x70 : 0x1b);
            }
            else if (end >= a && end < b && col >= ed->left && col < ed->left + w - 2)
                cell(x + 1 + col - ed->left, y + 1 + j, ' ', 0x70);
        }
        p0 = end < ed->len ? doc_next(end) : NONE;
    }

    if (active && s.focus == F_EDITOR && !s.modal && !s.kmode && !s.context &&
        (!s.help_open
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
         || (s.help_modeless123 && s.float_focus123 == 0)
#endif
             ))
    {
        int cx = x + 1 + c - ed->left, cy = y + 1 + r - ed->top;
        if (cx > x && cx < x + w - 1 && cy > y && cy < y + h - 1 && cx < W && cy < H-1)
            s.caret = cy * W + cx;
    }
}
#endif /* REDE_EDIT_EXTERNAL */
static void box_frame(int x, int y, int w, int h, int attr)
{
#ifdef REDE_SHELL54
    if (W == 80 && H == 25) {TFrame(s.frame, x, y, w, h, attr, work_clip);return;}
#endif
    fill(x, y, w, h, ' ', attr);
    for (int i = 1; i < w - 1; i++)
    {
        cell(x + i, y, 196, attr);
        cell(x + i, y + h - 1, 196, attr);
    }
    for (int j = 1; j < h - 1; j++)
    {
        cell(x, y + j, 179, attr);
        cell(x + w - 1, y + j, 179, attr);
    }
    cell(x, y, 218, attr);
    cell(x + w - 1, y, 191, attr);
    cell(x, y + h - 1, 192, attr);
    cell(x + w - 1, y + h - 1, 217, attr);
}
static void draw_context(void)
{
    int x = s.ctxx, y = s.ctxy;
    rectangle_shadow(x, y, CTX_W, CTX_H);
    box_frame(x, y, CTX_W, CTX_H, 0x70);
    for (int i = 0; i < 4; i++)
    {
        int a = !enabled(context_items[i].action) ? 0x78 : i == s.ctxrow ? 0x2f : 0x70;
        fill(x + 1, y + 1 + i, CTX_W - 2, 1, ' ', a);
        text(x + 2, y + 1 + i, context_items[i].label, a, x + CTX_W - 1);
    }
    s.caret = (y + 1 + s.ctxrow) * W + x + 2;
}
/* Shadow extends one column right and half a cell down: lower half at
 * the upper-right, upper halves across the bottom including the last cell.
 * Pressed buttons occupy their offset shadow position until release/cancel. */
static void button(int x, int y, int w, const char *label, int id, int bg)
{
#ifdef REDE_SHELL54
    if (W == 80 && H == 25) {TButton(s.frame, x, y, w, label, s.button_capture == id, bg, work_clip);return;}
#endif
    if (s.button_capture == id)
    {
        x++;
    }
    else
    {
        cell(x + w, y, 0xdc, bg);
        for (int i = 1; i <= w; i++)
            cell(x + i, y + 1, 0xdf, bg);
    }
    fill(x, y, w, 1, ' ', BUTTON_ATTR);
    text(x, y, label, BUTTON_ATTR, x + w);
}
static void draw_help(void)
{
    struct editor_state *v = &s.help_view, *save = ed;
    ed = v;
    struct help_content *h = help_current();
    int x = v->x, y = v->y, w = v->w, height = v->h;
    rectangle_shadow(x, y, w, height);
    box_frame(x, y, w, height, HELP_ATTR);
    text(x + 2, y, "[x]", HELP_BOLD, x + 5);
    text(x + 7, y, s.help_error ? s.help_error : " Help - dBASE ", s.help_error ? 0x3c : HELP_BOLD,
         x + w - 1);
    int p = line_index(v->top);
    for (int j = 0; j < view_rows() && p >= 0; j++)
    {
        int end = line_end(p);
        for (int i = 0; i < w - 2 && p + v->left + i < end; i++)
        {
            int k = p + v->left + i, style = h->style[k], id = style & 127;
            cell(x + 1 + i, y + 1 + j, v->doc[k],
                 id ? (id - 1 == s.help_selected ? 0x1f : HELP_LINK)
                    : (style & 128 ? HELP_BOLD : HELP_ATTR));
        }
        p = end < v->len ? end + 1 : NONE;
    }
    draw_scrollbar(0);
    draw_scrollbar(1);
    cell(x + w - 1, y + height - 1, 217, HELP_BOLD);
    button(x + 2, y + height - 3, 9, "[ Close ]", 0, 0x30);
    if (s.help_depth)
        button(x + 13, y + height - 3, 8, "[ Back ]", 1, 0x30);
    s.caret = NONE;
    if (s.help_selected >= 0 && s.help_selected < h->nlinks)
    {
        int r, c;
        coords(h->links[s.help_selected].pos, &r, &c);
        int cy = y + 1 + r - v->top, cx = x + 1 + c - v->left;
        if (cx > x && cx < x + w - 1 && cy > y && cy < y + height - 3 && cx < W && cy < H - 1)
            s.caret = cy * W + cx;
    }
    ed = save;
}
static void draw_modal(void)
{
    int x = s.modalx, y = s.modaly, end = x + DIALOG_W - 1;
    rectangle_shadow(x, y, DIALOG_W, DIALOG_H);
    box_frame(x, y, DIALOG_W, DIALOG_H, DIALOG_ATTR);
    text(x + 23, y, " Message ", DIALOG_ATTR, end);
    if (s.modal == M_CLOSE || s.modal == M_POWER_CONFIRM228)
    {
        text(x + 3, y + 2, s.modal==M_POWER_CONFIRM228?"Save changes and shut down?":"Unsaved text will be discarded.", DIALOG_ATTR, end);
        text(x + 3, y + 4, s.modal==M_POWER_CONFIRM228?"Power off the computer?":"Close editor?", DIALOG_ATTR, end);
        button(x + 19, y + 7, 8, "[Y] Yes", 0, BUTTON_SHADOW);
        button(x + 30, y + 7, 8, "[N] No", 1, BUTTON_SHADOW);
        s.caret = (y + 7) * W + x + (s.modalbutton ? 30 : 19);
    }

#ifdef REDE_GUI_EXTERNAL
    else if (s.modal == M_PRINT_ERROR207 || s.modal == M_PRINT_QUEUED207)
    {
        text(x + 3, y + 2, s.modal==M_PRINT_QUEUED207 ? "Job saved in C:\\SPOOL." : "Unable to create print job.", DIALOG_ATTR, end);
        text(x + 3, y + 4, s.modal==M_PRINT_QUEUED207 ? "Use SPOOLSV to send the saved job." : "Check C:, document size and free slots.", DIALOG_ATTR, end);
        button(x + 19, y + 7, 11, "[Enter] OK", 0, BUTTON_SHADOW);
        s.caret = (y + 7) * W + x + 19;
    }
    else if (s.modal == M_DISPLAY_UNSUPPORTED213 || s.modal == M_DISPLAY_SAVE213)
    {
        text(x+3,y+2,s.modal==M_DISPLAY_SAVE213?"Display changed; registry save failed.":"Display mode unavailable; using 80 x 25.",DIALOG_ATTR,end);
        text(x+3,y+4,s.modal==M_DISPLAY_SAVE213?"Check that C: is mounted and writable.":"Use QEMU standard VGA for 132 columns.",DIALOG_ATTR,end);
        button(x+19,y+7,11,"[Enter] OK",0,BUTTON_SHADOW);
        s.caret=(y+7)*W+x+19;
    }
    else if (s.modal == M_POWER_ERROR228)
    {
        text(x+3,y+2,"Power off failed or system busy.",DIALOG_ATTR,end);
        text(x+3,y+4,"Check C:, ACPI and active programs.",DIALOG_ATTR,end);
        button(x+19,y+7,11,"[Enter] OK",0,BUTTON_SHADOW);
        s.caret=(y+7)*W+x+19;
    }
    else if (s.modal == M_GUI_BUSY219 || s.modal == M_GUI_UNSUPPORTED219 ||
             s.modal == M_GUI_RESOURCES219)
    {
        const char *line1=s.modal==M_GUI_BUSY219?"Close other dBASE programs first.":
            s.modal==M_GUI_UNSUPPORTED219?"GUI mode unavailable on this adapter.":"Unable to initialize the GUI desktop.";
        const char *line2=s.modal==M_GUI_BUSY219?"Stop FTP and disable active paging.":
            s.modal==M_GUI_UNSUPPORTED219?"Use QEMU -vga std or boot the GUI.":"Check memory and the boot ISO.";
        text(x+3,y+2,line1,DIALOG_ATTR,end);
        text(x+3,y+4,line2,DIALOG_ATTR,end);
        button(x+19,y+7,11,"[Enter] OK",0,BUTTON_SHADOW);
        s.caret=(y+7)*W+x+19;
    }
    else if (s.modal == M_DBASE_RUN229)
    {
        text(x+3,y+2,"Unable to start/run dBASE program (F2).",DIALOG_ATTR,end);
        text(x+3,y+4,gui_run_detail229(),DIALOG_ATTR,end);
        button(x+19,y+7,11,"[Enter] OK",0,BUTTON_SHADOW);
        s.caret=(y+7)*W+x+19;
    }
    else if (s.modal >= M_SEARCH_TEXT)
    {
        box_frame(x, y, DIALOG_W, DIALOG_H, 0x4e);
        text(x + 20, y,
             s.modal == M_MEMORY143       ? " Memory Error "
             : s.modal == M_SAVE_ERROR142 ? " Save Error "
                                          : " Search Result ",
             0x4e, end);
        const char *m = s.modal == M_MEMORY143       ? "Not enough memory. Document unchanged."
                        : s.modal == M_SEARCH_TEXT   ? "The specified text was not found."
                        : s.modal == M_SEARCH_RECORD ? "Text not found in any record."
                        : s.modal == M_SEARCH_TARGET ? "Select an open text or table editor."
                        : s.modal == M_SEARCH_EMPTY  ? "Enter a search text first."
                        : s.modal == M_SAVE_ERROR142 ? "Save failed or busy. Retry after a moment."
                                                     : "Search failed: record read or save error.";
        text(x + 3, y + 3, m, 0x4e, end);
        button(x + 19, y + 7, 11, "[   OK   ]", 0, 0x40);
        s.caret = (y + 7) * W + x + 19;
    }
#endif
    else if (s.modal == M_GUI_ERROR)
    {
        const char *what = "Unable to start GUI application.";
        const char *why = "Application startup failed.";
#ifdef REDE_GUI_EXTERNAL
        switch (gui_request.kind)
        {
        case GUI_DNS: what = "Cannot start DNSSET.EXE."; break;
        case GUI_NIC_A: case GUI_NIC_B: what = "Cannot start NICSET.EXE."; break;
        case GUI_FTP: what = "Cannot start FTPSET.EXE."; break;
        case GUI_PRINTSET209: what = "Cannot start PRINTSET.EXE."; break;
        }
        switch (gui_request.status == GUI_FAILED ? gui_request.field : 0)
        {
        case GUI_ERR_SLOTS229: why = "No free application/process slot."; break;
        case GUI_ERR_SOURCE229: why = "Cannot read or verify program file."; break;
        case GUI_ERR_PE229: why = "Invalid PE32 image or metadata."; break;
        case GUI_ERR_MEMORY229: why = "Not enough loader memory."; break;
        case GUI_ERR_IMPORT229: why = "Cannot load required DLLs."; break;
        case GUI_ERR_MAPPING229: why = "Cannot map image or stack."; break;
        case GUI_ERR_STACK229: why = "Stack allocation failed."; break;
        case GUI_ERR_CALL229: why = "Application entry call failed."; break;
        case GUI_ERR_REPLY229: why = "Invalid application response."; break;
        }
#endif
        text(x + 3, y + 2, what, DIALOG_ATTR, end);
        text(x + 3, y + 4, why, DIALOG_ATTR, end);
        button(x + 19, y + 7, 11, "[Enter] OK", 0, BUTTON_SHADOW);
        s.caret = (y + 7) * W + x + 19;
    }
    else if (s.modal == M_FULL)
    {
        text(x + 3, y + 2, "Maximum of 32 editor windows is open.", DIALOG_ATTR, end);
        text(x + 3, y + 4, "Close a window before opening another.", DIALOG_ATTR, end);
        button(x + 19, y + 7, 11, "[Enter] OK", 0, BUTTON_SHADOW);
        s.caret = (y + 7) * W + x + 19;
    }
    else
    {
        text(x + 3, y + 1,
             s.modal == M_ABOUT ? "dBASE Text Environment - ReactOS DE"
                                : "F10 Menu   Tab Status   Enter Select",
             DIALOG_ATTR, end);
#ifdef REDE_GUI_EXTERNAL
        text(x + 3, y + 3, "F2 Run F4 Close F5 Move F6 Size F7 Next", DIALOG_ATTR, end);
#else
        text(x + 3, y + 3, "F2 New F4 Close F5 Move F6 Size F7 Next", DIALOG_ATTR, end);
#endif
        text(x + 3, y + 4, "Drag title / corner / text / scroll thumb.", DIALOG_ATTR, end);
        text(x + 3, y + 5, "Right click: edit menu. Wheel: scroll.", DIALOG_ATTR, end);
        text(x + 3, y + 6, "Ctrl+A/C/X/V - select/copy/cut/paste", DIALOG_ATTR, end);
        button(x + 19, y + 7, 11, "[Enter] OK", 0, BUTTON_SHADOW);
        s.caret = (y + 7) * W + x + 19;
    }
}
static void draw_menu123(void)
{
    if (s.menu >= 0)
    {
        const struct menu *m = &menus[s.menu];
        int x = m->x - 1, w = menu_width144(m);
        fill(x, 1, w, m->count + 2, ' ', 0x70);
        for (int i = 1; i < w - 1; i++)
        {
            cell(x + i, 1, 196, 0x70);
            cell(x + i, m->count + 2, 196, 0x70);
        }
        for (int j = 2; j < m->count + 2; j++)
        {
            cell(x, j, 179, 0x70);
            cell(x + w - 1, j, 179, 0x70);
        }
        cell(x, 1, 218, 0x70);
        cell(x + w - 1, 1, 191, 0x70);
        cell(x, m->count + 2, 192, 0x70);
        cell(x + w - 1, m->count + 2, 217, 0x70);
        for (int i = 0; i < m->count; i++)
        {
            int act = m->items[i].action;
            if (!act)
            {
                cell(x, 2 + i, 195, 0x70);
                fill(x + 1, 2 + i, w - 2, 1, 196, 0x70);
                cell(x + w - 1, 2 + i, 180, 0x70);
                continue;
            }
            int a = i == s.row ? 0x2f : enabled(act) ? 0x70 : 0x78;
            fill(x + 1, 2 + i, w - 2, 1, ' ', a);
#ifdef REDE_GUI_EXTERNAL
            const char *label = m->items[i].label;
            int cap = menu_caption144(label);
            text(x + 2, 2 + i, label, a, x + 2 + cap);
            const char *shortcut = menu_shortcut144(label);
            if (*shortcut)
                text(x + 2 + menu_longest144(m) + 2, 2 + i, shortcut, a, x + w - 1);
#else
            text(x + 2, 2 + i, m->items[i].label, a, x + w - 1);
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
            if (act == A_NETWORK121 || act == A_NEW_MENU || act == A_DISPLAY211)
                cell(x + w - 2, 2 + i, 16, a);
#endif
        }
        s.caret = (2 + s.row) * W + x + 2;
#ifdef REDE_GUI_EXTERNAL
        if (s.menu == 0 && s.new_menu140)
        {
            int sx = x + w;
            box_frame(sx, 1, 19, 4, 0x70);
            for (int i = 0; i < 2; i++)
            {
                int a = i == s.new_row140 ? 0x2f : 0x70;
                fill(sx + 1, 2 + i, 17, 1, ' ', a);
                text(sx + 2, 2 + i, new_items140[i].label, a, sx + 18);
            }
            s.caret = (2 + s.new_row140) * W + sx + 2;
        }
#endif
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
        if (s.menu == NETWORK_TAB121 && s.network_menu121)
        {
            box_frame(NETWORK_X121, SUB_Y211, NETWORK_W121, SUB_COUNT211 + 2, 0x70);
            for (int i = 0; i < SUB_COUNT211; i++)
            {
                int a = !enabled(SUB_ITEMS211[i].action) ? 0x78 : i == s.network_row121 ? 0x2f : 0x70, y = SUB_Y211 + 1 + i;
                if (!SUB_ITEMS211[i].action)
                {
                    cell(NETWORK_X121, y, 195, 0x70);
                    fill(NETWORK_X121 + 1, y, NETWORK_W121 - 2, 1, 196, 0x70);
                    cell(NETWORK_X121 + NETWORK_W121 - 1, y, 180, 0x70);
                    continue;
                }
                fill(NETWORK_X121 + 1, y, NETWORK_W121 - 2, 1, ' ', a);
                text(NETWORK_X121 + 2, y, SUB_ITEMS211[i].label, a,
                     NETWORK_X121 + NETWORK_W121 - 1);
            }
            s.caret = (SUB_Y211 + 1 + s.network_row121) * W + NETWORK_X121 + 2;
        }
#endif
    }
}
#ifdef REDE_SHELL54
/* TVISION accessories still use an 80x25 ABI. Never let a fixed-stride
 * routine draw directly into a 132-column desktop. Keep native cells and
 * coordinates, including the original workspace clipping (rows 1..23). */
static void gadget_draw216(void)
{
    if (W == 80) {
        TGadgetDraw(s.frame);
        return;
    }
    u16 legacy[80 * 25];
    for (int y=0;y<25;y++)
        for (int x=0;x<80;x++) legacy[y*80+x]=s.frame[y*W+x];
    TGadgetDraw(legacy);
    for (int y=1;y<24;y++)
        for (int x=0;x<80;x++) s.frame[y*W+x]=legacy[y*80+x];
}
#endif
static void render(void)
{
    s.caret = NONE;
    fill(0, 0, W, H, 176, 0x19);
    struct editor_state *active = ed;
    for (int i = 0; i < s.count; i++)
    {
#ifdef REDE_SHELL54
        if (s.editor_front && s.order[i] == s.active)
            continue;
#endif
        ed = &s.windows[s.order[i]];
        editor(s.order[i] == s.active);
    }
    ed = active;
#ifdef REDE_SHELL54
    if (TGadgetCount())
    {
        gadget_draw216();
        if (TGadgetActive())
            s.caret = NONE;
    }
    if (s.editor_front && ed->open)
        editor(1);
#endif
    /* Both bars belong to the desktop, not the legacy 80x25 TVISION
     * surface. Fill complete rows using the current packed stride. */
    fill(0, 0, W, 1, ' ', 0x70);
    fill(0, H - 1, W, 1, ' ', 0x30);
    for (int i = 0; i < NTABS; i++)
    {
        const struct menu *m = &menus[i];
        int active = s.focus == F_MENU && s.tab == i;
        int a = active ? 0x2f : m->count ? 0x70 : 0x78;
        fill(m->x - 1, 0, length(m->title) + 2, 1, ' ', a);
        text(m->x, 0, m->title, a, W);
        if (active)
            s.caret = m->x;
    }
    for (int i = 0; i < NSTATS; i++)
    {
        int active = s.focus == F_STATUS && s.status == i;
        int a = active ? 0x2f : 0x30;
        text(statuses[i].x, H - 1, statuses[i].label, a, W);
        if (active)
            s.caret = (H - 1) * W + statuses[i].x;
    }
    if (ed->open && !s.kmode)
        text(56, H - 1, ed->show_eol ? "F11 EOL:on" : "F11 EOL:off", 0x30, W);
    if (s.kmode)
    {
        text(57, H - 1, s.kmode == DR_MOVE ? "Arrows: Move / Enter" : "Arrows: Size / Enter", 0x30, W);
        s.caret = (H - 1) * W + 57;
    }
    draw_menu123();
#if defined(REDE_GUI_EXTERNAL)
    work_clip = 1;
    gui_draw();
    if (gui_focus < 0 && s.float_focus123 != 2)
    {
        if (s.editor_front && ed->open)
            editor(1);
        else if (TGadgetActive())
            gadget_draw216();
    }
    if (s.help_open && s.help_modeless123)
    {
        int caret = s.caret;
        draw_help();
        if (s.float_focus123 != 2)
            s.caret = caret;
        if (gui_focus >= 0)
        {
            gui_draw();
        }
        else if (TGadgetActive() && s.float_focus123 != 2)
        {
            gadget_draw216();
            s.caret = NONE;
        }
    }
    work_clip = 0;
    draw_menu123();
#elif defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    if (db.open || nic_windows126[0].open || nic_windows126[1].open || ftpui122.open ||
        dnsui114.open || (s.help_open && s.help_modeless123))
    {
        work_clip = 1;
        int saved_nic = nic_selected126;
        if (db.open && s.float_focus123 != 6)
        {
            int caret = s.caret;
            db_draw();
            s.caret = caret;
        }
        for (int i = 0; i < 2; i++)
            if (nic_windows126[i].open && s.float_focus123 != 4 + i)
            {
                nic_selected126 = i;
                nic_draw121();
            }
        if (dnsui114.open && s.float_focus123 != 3)
            dns_draw114();
        if (s.float_focus123 == 1)
        {
            if (s.help_open && s.help_modeless123)
                draw_help();
            if (ftpui122.open)
                ftp_draw122();
        }
        else
        {
            if (ftpui122.open)
                ftp_draw122();
            if (s.help_open && s.help_modeless123)
            {
                int caret = s.caret;
                draw_help();
                if (s.float_focus123 != 2)
                    s.caret = caret;
            }
        }
        if (dnsui114.open && s.float_focus123 == 3)
            dns_draw114();
        if (s.float_focus123 >= 4 && s.float_focus123 <= 5)
        {
            nic_selected126 = s.float_focus123 - 4;
            if (nicui121.open)
                nic_draw121();
        }
        nic_selected126 = saved_nic;
        if (db.open && s.float_focus123 == 6)
            db_draw();
        if (!s.float_focus123)
        {
            if (s.editor_front && ed->open)
                editor(1);
            else if (TGadgetActive())
                gadget_draw216();
        }
        work_clip = 0;
        draw_menu123();
    }
#endif
#ifdef REDE_GUI_EXTERNAL
    if (!of.open && s.menu < 0 && !(s.help_open && s.float_focus123 == 2 && !search140.focus))
        search_draw140();
#endif
    if (s.context)
        draw_context();
#ifndef REDE_GUI_EXTERNAL
    if (dos.open)
        dos_draw();
#endif
    work_clip = 1;
 #ifndef REDE_GUI_EXTERNAL
    if (td.open)
    {
        td_draw();
        work_clip = 0;
        fill(0, 24, W, 1, ' ', 0x30);
        text(1, 24, "F2 Save  F4 Close  Ins Add field  F9 Remove field", 0x30, W);
        work_clip = 1;
    }
#endif
 #if !defined(REDE_SHELL54) || !defined(REDE_NETWORK70)
    if (db.open)
        db_draw();
#endif
    if (of.open)
        of_draw();
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)

    if (s.help_open && !s.help_modeless123)
        draw_help();
#else
    if (s.help_open)
        draw_help();
#endif
    work_clip = 0;

    work_clip = 0;
    if (s.modal)
        draw_modal();
#ifdef REDE_GUI_EXTERNAL
    if(!(s.help_open&&!s.help_modeless123))gui_draw_modal149();
#endif
#if defined(REDE_SHELL54) && !defined(REDE_GUI_CHILD)
    /* The last eight menu cells are reserved; paint before the mouse glyph. */
    char clock152[9];
    clock_format152(menu_clock152, clock152);
    text(W - 8, 0, clock152, 0x70, W);
#endif
    /* Red CP437 block on light/dark grey surfaces; grey elsewhere.
  * The base frame is rebuilt, so moving never leaves a stale glyph. */
    int ma = s.frame[(s.my / 16) * W + s.mx / 8] >> 8;
    cell(s.mx / 8, s.my / 16, 219,
         ((ma >> 4) == 7 || (ma >> 4) == 8) ? ((ma & 0xf0) | 4) : MOUSE_ATTR);
}
void textui_init(void)
{
#if defined(REDE_GUI_EXTERNAL) && !defined(REDE_GUI_CHILD)
    display_cols213 = 80;
    display_rows211 = 25;
    display_pending213 = 0;
    start_gui219 = 0;
    power_pending228 = 0;
    gui_available220 = 0;
#endif
#ifdef REDE_SHELL54
#ifndef REDE_GUI_CHILD
    menu_clock152 = 0;
    menu_clock_dirty152 = 0;
#endif
    TGadgetOpen(0, 0);
#endif
#if defined(REDE_GUI_EXTERNAL)
    gui_focus = gui_capture = NONE;
    gui_count = 0;
    gui_menu_target = gui_last_editor144 = 0;
    search_close140();
    search140.term[0] = 0;
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        gui_views[i].id = 0;
#elif defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    ftpui122.open = 0;
    dnsui114.open = dnsui114.capture = dnsui114.drag = 0;
    for (int i = 0; i < 2; i++)
    {
        nic_windows126[i].open = 0;
        nic_windows126[i].drag = 0;
        nic_windows126[i].capture = NONE;
    }
    nic_selected126 = 0;
#endif
    of.open = 0;
#ifndef REDE_GUI_EXTERNAL
    db.open = 0;
    td.open = 0;
    td_beeps = 0;
#endif
    for (u32 i = 0; i < sizeof(dos); i++)
    {
        ((u8 *)&dos)[i] = 0;
    }
    for (u32 i = 0; i < sizeof(s); i++)
    {
        ((u8 *)&s)[i] = 0;
    }
    s.active = NONE;
    ed = &s.windows[0];
    s.menu = NONE;
    ed->preferred = NONE;
    s.focus = F_MENU;
    s.mx = W*8-1;
    s.my = H*16-1;
    s.button_capture = NONE;
    mo_open(&s.catalog, embedded_help, (u32)sizeof(embedded_help));
    s.dirty = 1;
}
int textui_event(const u32 *e)
{
    int was_count = s.count, was_help = s.help_open;
#if defined(REDE_GUI_EXTERNAL) && !defined(REDE_GUI_CHILD)
    if(e[0]==REDE228_POWER_FAILED_EVENT){
        open_modal(M_POWER_ERROR228);s.dirty=1;return 0;
    }
    if(e[0]==REDE219_GUI_FAILED_EVENT){
        if(e[1]==REDE219_GUI_UNSUPPORTED)gui_available220=0;
        open_modal(e[1]==REDE219_GUI_BUSY?M_GUI_BUSY219:
            e[1]==REDE219_GUI_UNSUPPORTED?M_GUI_UNSUPPORTED219:M_GUI_RESOURCES219);
        s.dirty=1;
        return 0;
    }
#endif
#if defined(REDE_SHELL54) && !defined(REDE_GUI_CHILD)
    if (e[0] == 3 && e[1] && e[1] <= 86400u && e[1] != menu_clock152)
    {
        menu_clock152 = e[1];
        menu_clock_dirty152 = 1;
    }
#endif
#ifdef REDE_NETWORK70
    if (e[0] == 3)
    {
#ifdef REDE_SHELL54
        if(nc_job298.active||(nc_text296_state.active&&(nc_text296_state.queue300||nc_text296_state.last_job300))){nc_tick298(&nc_text296_state);s.dirty=1;}
#endif
#ifdef REDE_GUI_EXTERNAL
        search_tick140();
        gui_tick140();
#else
        dos_app_tick70();
#endif
        return 0;
    }
#endif
    if (e[0] == 1)
    {
        if (e[3] & 1)
            return 0;
        key(e[1], e[2], e[3]);
    }
    else if (e[0] == 2)
        mouse((int32_t)e[1], (int32_t)e[2], (int)(e[3] & 7), (int)(int8_t)(e[3] >> 8));
    else
        return 0;
    s.dirty = 1;
#if defined(REDE_GUI_EXTERNAL) && !defined(REDE_GUI_CHILD)
    if(power_pending228){power_pending228=0;return REDE228_POWER_OFF;}
    if(start_gui219){start_gui219=0;return REDE219_START_GUI;}
#endif
    return s.count > was_count ? 1 : !was_help && s.help_open ? (s.help_error ? 3 : 2) : 0;
}
/* Return the hardware cursor cell; -1 hides an off-screen caret only. */
int textui_present(volatile u16 *vga)
{
    if (s.dirty)
    {
        render();
        for (int i = 0; i < W * H; i++)
            if (vga[i] != s.frame[i])
                vga[i] = s.frame[i];
        s.dirty = 0;
#if defined(REDE_SHELL54) && !defined(REDE_GUI_CHILD)
        menu_clock_dirty152 = 0;
#endif
    }
#if defined(REDE_SHELL54) && !defined(REDE_GUI_CHILD)
    else if (menu_clock_dirty152)
    {
        /* Clock-only tick: do not repaint any window. Keep the mouse overlay;
   * the next mouse event repaints its old cell with the current time. */
        char value[9];
        clock_format152(menu_clock152, value);
        for (int i = 0; i < 8; i++)
        {
            int x = W - 8 + i;
            if (s.my / 16 == 0 && s.mx / 8 == x)
                continue;
            u16 c = (u16)(0x7000u | (u8)value[i]);
            s.frame[x] = c;
            if (vga[x] != c)
                vga[x] = c;
        }
        menu_clock_dirty152 = 0;
    }
#endif
    return s.caret;
}
#ifndef REDE_TEXTUI_MODULE
/* Host tests may supply a custom immutable MO file; caller keeps bytes alive. */
int textui_set_catalog(const u8 *p, u32 n)
{
    help_close();
    return mo_open(&s.catalog, p, n);
}
#endif
#if defined(REDE_GUI_CHILD)
#include "gui_child.inc"
#elif defined(REDE_SHELL54)
/* One persistent PE32 process. Kernel calls this entry with serialized
 * init/input events, returning through the ring-3 trampoline each time. */
int shell_entry(u32 op, u32 a, u32 b, u32 c, u32 d)
{
    static u16 screen[MAX_W213 * MAX_H211];
    static int initialized;
    int event = 0;
    if (op == REDE54_INIT)
    {
        if (initialized)
            return -1;
        textui_init();
        editor_custom59 = a == 1;
#ifdef REDE_GUI_EXTERNAL
        gui_available220 = c == 1;
#endif
        menu_clock152 = b <= 86400u ? b : 0;
        initialized = 1;
#ifdef REDE_GUI_EXTERNAL
        rede_request54 r={0};r.version=REDE54_ABI;r.op=R54_DISPLAY_GET213;
        if(!RedeFsCall(&r)&&r.offset<DISPLAY213_COUNT) display_change213(r.offset);
#endif
    }
    else if (!initialized)
        return -1;
    else if (op == REDE54_EVENT)
    {
        u32 e[4] = {a, b, c, d};
        event = textui_event(e);
    }
    else if (op != REDE54_REFRESH)
        return -1;
    int caret = textui_present(screen);
    if (caret < 0 || caret >= W * H)
        caret = -1;
#ifdef REDE_GUI_EXTERNAL
    unsigned mode=(unsigned)display213_mode(W,H);
    if (RedePresent(screen,(int)(REDE213_FRAME|(mode<<16)|(caret<0?0xffffu:(u32)caret)))==0){
        if(display_pending213){
            rede_request54 r={0};r.version=REDE54_ABI;r.op=R54_DISPLAY_SET213;r.offset=mode;
            display_pending213=0;
            if(RedeFsCall(&r)){open_modal(M_DISPLAY_SAVE213);s.dirty=1;}
        }
        return event;
    }
    display_pending213=0;
    display_change213(0);
    open_modal(M_DISPLAY_UNSUPPORTED213);
    caret=textui_present(screen);
#endif
    return RedePresent(screen, caret) == 0 ? event : -1;
}
#elif defined(REDE_TEXTUI_MODULE)
struct api
{
    u32 magic, version;
    void (*init)(void);
    int (*event)(const u32 *);
    int (*present)(volatile u16 *);
};
__attribute__((section(".textui_api"), used))
const struct api rede_textui_api = {0x31495554, 4, textui_init, textui_event, textui_present};
#endif
