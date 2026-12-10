#ifndef REDE_EDITOR158_H
#define REDE_EDITOR158_H
#include "native.h"
#define ED158_CAP 4096u
#define ED158_ROWS 5u
/* Fixed i386 data layout, consumed by the private desktop painter. */
typedef struct
{
    u32 len, cursor, dirty, mode, pending, closed, nd, nf, dp, fp;
    char path[128], dir[128], name[16], status[64];
    char dirs[ED158_ROWS][16], files[ED158_ROWS][16];
    char data[ED158_CAP];
    u32 view, row, col;
} editor158;
/* operations reset=0, query=1, key=2, command=3, dialog click=4. */
editor158 *editor158_dispatch(fat32 *fs, u32 op, u32 slot, u32 a, u32 b);
#endif
