#ifndef REDE_APPS160_H
#define REDE_APPS160_H
#include "panel159.h"
enum
{
    APP160_EXPLORER = 6,
    APP160_DOS = 7,
    APP160_FONT = 8,
    APP160_CALC = 9,
    APP160_INFO = 10,
    APP160_WINDOW = 11,
    APP160_NETWORK = 12,
    APP160_RECYCLE = 13
};
#define FONT168_W 896u
#define FONT168_H 32u
#define FONT168_STRIDE (FONT168_W/8u)
#define FONT237_LIMIT 4096u
static inline unsigned font_rows_for_height237(unsigned height)
{
    unsigned rows = height > 74 ? (height-74)/18 : 1;
    return rows > 12 ? 12 : rows ? rows : 1;
}
typedef struct
{
    panel159_wire panel;
    unsigned char mask[64 * 64];
    uint32_t ready;
    unsigned char samples[3][FONT168_H][FONT168_STRIDE];
    uint32_t top, total, rows, visible; /* Stage 237 TListBox snapshot */
} font160_wire;
_Static_assert(sizeof(font160_wire)==15672, "Font Viewer snapshot layout");
#define EXP168_ROWS 24u
#define EXP168_LABEL 96u
typedef struct
{
    char label[EXP168_LABEL];
    uint32_t attr, depth;
} exp168_row;
typedef struct
{
    panel159_wire panel;
    uint32_t split, rows, top[2], total[2], left[2], max_left[2], selected[2];
    exp168_row pane[2][EXP168_ROWS];
} explorer168_wire;
_Static_assert(sizeof(explorer168_wire) == 5844, "Explorer wire");
#define NC296_MODE 6u
#define NC296_NESTED 0x4e433332u
#define DOS164_ROWS 64u
#define DOS164_COLS 128u
typedef struct
{
    panel159_wire panel;
    uint32_t cols, rows, caret_col, caret_row;
    char cells[DOS164_ROWS][DOS164_COLS];
    uint32_t scroll, max_scroll;
} dos164_wire;
_Static_assert(sizeof(dos164_wire) == 9020, "DOS presentation wire");
_Static_assert(sizeof(panel159_wire) == 804, "panel wire layout");
#endif
