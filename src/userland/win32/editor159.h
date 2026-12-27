#ifndef REDE_EDITOR159_H
#define REDE_EDITOR159_H
#include "../../native/editor158.h"
#define ED159_ABI 0x37201u
/* The document stays in the app. An optional alpha atlas is copied out
 * of checked user memory by the supervisor before the window uses it. */
#define WP_TTF_MASK_LIMIT (512u * 1024u)
#define WP_VIEW_WIDTH 4096u
#define WP_MASK_PAD 16u
#define WP_MASK_WIDTH 112u
typedef struct {
    int16_t x;             /* Ink origin in viewport pixels, before left clipping. */
    uint16_t mask, style;
    uint8_t fallback, px;
} wordpad_draw;
typedef struct {
    u32 start, count;
    uint16_t select_lo, select_hi;
} wordpad_draw_row;
#define ED166_LIST_ROWS 24u
#define ED166_LABEL 48u
typedef struct
{
    u32 version, op, slot, a, b;
    editor158 view;
    char position[32];
    u32 flags, first, left, total_rows, total_cols, cols, rows;
    u8 sel_lo[34], sel_hi[34];
    u32 drives, drive, dialog_rows, dir_total, file_total;
    char dialog_dirs[ED166_LIST_ROWS][ED166_LABEL], dialog_files[ED166_LIST_ROWS][ED166_LABEL];
    char dialog_name[128];
    u32 name_cursor193, name_focus193, dir_selected193;
    uint16_t styles215[ED158_CAP];
    u32 job215;
    u32 wordpad_cell, wordpad_line; /* Zero for the standard graphical editor. */
    u32 wordpad_mask_va, wordpad_masks;
    u32 wordpad_draw_va, wordpad_draw_count;
    wordpad_draw_row wordpad_rows[34];
} editor159_wire;
#endif
