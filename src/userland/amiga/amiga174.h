#ifndef AMIGA174_H
#define AMIGA174_H
#include "util181.h"
#define A233_FTP_ICON 15
#define A233_FTP_X 200
#define A233_FTP_Y 155
#define A233_FTP_WINDOW 19
#define A233_FTP_WIDTH 400
#define A233_FTP_HEIGHT 270
#define A233_FTP_CLOSE 13
enum { A233_FTP_OPEN = 1, A233_FTP_CLICK, A233_FTP_DISMISS, A233_FTP_DRAG, A233_FTP_CONTEXT };
#define A174_ENV_DIALOG 3
#define A174_ENV_X 210
#define A174_ENV_WIDTH 380
#define A174_ENV_HEIGHT 160
static inline int amiga_environment_y(int screen_top)
{
    int y = screen_top + 23;
    return y < 238 ? 238 : y;
}
#define A174_ROWS 32
#define A174_COLS 248
#define A174_INPUT 240
#define A174_INIT 1
#define A174_KEY 2
#define A174_RESULT 3
#define A174_GEOMETRY 4
#define A174_WM_INIT 5
#define A174_MOUSE 6
#define A179_FORMAT_STEP 7
#define A232_NET_STEP 10
#define A298_TRANSFER_CANCEL 11
#define A300_TRANSFER_REFRESH 12
#define A174_WINDOWS 16
/* Snapshot damage modes. */
#define A182_DIRTY_CONTENT 3
#define A182_DIRTY_CONTEXT 4
#define A183_DIRTY_ICON 5
#define A174_DIRTY_EDIT_MENU 6
#define A174_DIRTY_FOLDER_EDIT 7
#define A174_EDIT_MENU_W 150
#define A174_EDIT_MENU_ROW 20
#define A174_EDIT_MENU_H (3 * A174_EDIT_MENU_ROW + 4)
typedef struct
{
    int l, t, r, b;
} amiga_rect183;
#define A177_DRIVES 20
#define A177_ENTRIES 24
#define A177_DISK_ID 16
#define A177_ENTRY_ID 64
#define A178_OFFSET_COUNT (A177_DISK_ID+A177_DRIVES)
#define A177_DRAWER 16
typedef struct
{
    char name[31];
    unsigned char dir;
    short x, y;
} amiga_entry177;
static inline int amiga_entry_width177(const amiga_entry177 *e)
{
    int n = 0;
    while (n < 30 && e->name[n])
        n++;
    int w = n * 7 + 8;
    return w > 112 ? w : 112;
}
typedef struct
{
    int drive, count, overflow;
    unsigned free_blocks, total_blocks;
    char path[128];
    amiga_entry177 item[A177_ENTRIES];
} amiga_drawer177;
/* Device-independent F/E gauge: used blocks grow upwards. Exact floor
 * without 64-bit division (freestanding i386 has no __udivdi3).
 * Accumulator is always less than total; additions cannot overflow. */
static inline unsigned amiga_disk_fill180(unsigned free_blocks, unsigned total_blocks,
                                          unsigned height)
{
    if (!total_blocks || free_blocks >= total_blocks)
        return 0;
    if (!free_blocks)
        return height;
    unsigned used = total_blocks - free_blocks, rem = 0, fill = 0;
    for (unsigned i = 0; i < height; i++)
    {
        if (rem >= free_blocks)
        {
            rem -= free_blocks;
            fill++;
        }
        else
            rem += used;
    }
    return fill;
}
/* Keep one allocated block visible even on a short gauge. The underlying
 * accounting remains exact; only the rasterization has a one-pixel minimum. */
static inline unsigned amiga_disk_visible182(unsigned free_blocks, unsigned total_blocks,
                                             unsigned height)
{
    unsigned n = amiga_disk_fill180(free_blocks, total_blocks, height);
    return !n && height && total_blocks && free_blocks < total_blocks ? 1 : n;
}
typedef struct
{
    short x, y;
} amiga_offset177;
typedef struct
{
    int x, y, w, h, open, kind, sx, sy, selected;
} amiga_window174;
typedef struct
{
    amiga_window174 win[A174_WINDOWS];
    int order[A174_WINDOWS];
    int front, mx, my, selection, drag, menu, hover, selected_window, screen_top, shell_slot;
    int dirty, dirty_slot, shell_opened;
} amiga_wm174;
/* Kernel copies the wire to the user stack; no kernel pointers cross it. */
typedef struct
{
    unsigned op, scan, ascii, flags;
    int count, len, close, clear;
    int caret; /* byte offset into logical input, independent of len */
    char lines[A174_ROWS][A174_COLS + 1], input[A174_INPUT + 1];
    char program[16], argument[256], output[513];
    unsigned success;
    int x, y, w, h, dx, dy, edges;
    amiga_wm174 wm;
    char mounts[A177_DRIVES][13];
    amiga_drawer177 drawers[A174_WINDOWS];
    amiga_offset177 offsets[A174_WINDOWS + 1][A178_OFFSET_COUNT];
    unsigned free_pages, total_pages;
    unsigned marks[A174_WINDOWS];
    int transfer_drive, transfer_dest_drive, transfer_mode, transfer_count, transfer_index;
    char transfer_parent[128], transfer_dest[128], transfer_names[A177_ENTRIES][31];
    int gui_slot, gui_action; /* 1 list, 2 mkdir, 3 file operation */
    int context_slot, context_x, context_y, context_new, dialog, dialog_len, dialog_caret;
    char folder[31], notice[80];
    int active_drive;    /* -1 = SYS: */
    int transfer_progress298;
    int format_progress; /* 0 hidden; 1..101 = 0..100 percent */
    amiga_starter181 starters[2];
    amiga_util181 utilities[A174_WINDOWS];
    int utility_slot, utility_key; /* -1 = no request */
    amiga_rect183 icon_damage[2];  /* old/new visible bounds, incl. label */
    unsigned icon_tracks;          /* bit 0 horizontal, bit 1 vertical */
    unsigned net_status232, net_background232, net_result232;
    char net_prompt232[32];
    unsigned ftp_open233, ftp_action233;
    char ftp_lines233[12][48], ftp_status233[80];
    int ftp_slot233, ftp_double_click;
    int shell_anchor, dialog_anchor;
    unsigned cursor_edges, environment_target; /* 1 text, 2 GUI, 3 C64 */
    unsigned edit_menu_open, edit_menu_enabled, edit_command;
    int edit_menu_x, edit_menu_y, edit_menu_hover;
} amiga174;
#ifdef _WIN32
#ifdef AMIGA_WDM_BUILD
#define AWDM __declspec(dllexport)
#else
#define AWDM __declspec(dllimport)
#endif
#else
#define AWDM
#endif
static inline int amiga_disk_x178(int i)
{
    return 544 - (i / 7) * 112;
}
static inline int amiga_disk_y178(int i)
{
    return 68 + (i % 7) * 64;
}
static inline const char *amiga_disk_name178(int i)
{
    static const char names[A177_DRIVES][5] = {
        "DF0:", "DF1:", "DF2:", "DF3:", "DF4:", "DF5:", "DF6:", "DF7:", "DF8:", "DF9:",
        "HD0:", "HD1:", "HD2:", "HD3:", "HD4:", "HD5:", "HD6:", "HD7:", "HD8:", "HD9:"};
    return i >= 0 && i < A177_DRIVES ? names[i] : "DF?:";
}
AWDM void AmigaGeometry174(amiga174 *r);
AWDM void AmigaWindowEvent174(amiga174 *r);
#endif
