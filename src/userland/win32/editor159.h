#ifndef REDE_EDITOR159_H
#define REDE_EDITOR159_H
#include "../../native/editor158.h"
#define ED159_ABI 0x21501u
/* No process pointers cross this interface. The old 4096-byte field is now
 * a bounded render viewport, never the application's document allocation. */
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
} editor159_wire;
#endif
