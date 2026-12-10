#ifndef AMIGA_UTIL181_H
#define AMIGA_UTIL181_H
#include <stdint.h>
#define A181_CLOCK 17
#define A181_CALC 18
#define A181_CLOCK_ICON 26
#define A181_CALC_ICON 27
#define A181_TICK 8
#define A181_START 9
#define A181_KEY_RESET 256
#define A181_KEY_CLEAR 257
#define A181_KEY_SIGN 258
#define A181_KEY_BACK 259
/* Each window owns its state. Only the small checked wire crosses into the
 * utility PE process; the native compositor never runs arithmetic policy. */
typedef struct
{
    int32_t value, accum;
    int32_t op, fresh, decimals, error;
    int32_t key;
    uint32_t rtc;
    int32_t hx, hy, mx, my, sx, sy, pm, valid;
    char display[24];
} amiga_util181;
typedef struct
{
    int parent, x, y, visible;
} amiga_starter181;
static inline int amiga_util_kind181(int k)
{
    return k == A181_CLOCK || k == A181_CALC;
}
static inline int amiga_starter_id181(int id)
{
    return id == A181_CLOCK_ICON || id == A181_CALC_ICON;
}
static inline int amiga_calc_key181(int row, int col)
{
    static const int keys[20] = {
        '7', '8', '9', A181_KEY_RESET, A181_KEY_CLEAR, '4', '5', '6', '*', '/', '1', '2', '3', '+',
        '-', '0', '.', A181_KEY_BACK,  A181_KEY_SIGN,  '='};
    return row >= 0 && row < 4 && col >= 0 && col < 5 ? keys[row * 5 + col] : 0;
}
static inline int amiga_sin181(unsigned a)
{
    static const short q[16] = {0,   105, 208, 309, 407, 500, 588, 669,
                                743, 809, 866, 914, 951, 978, 995, 1000};
    a %= 60;
    return a <= 15 ? q[a] : a <= 30 ? q[30 - a] : a <= 45 ? -q[a - 30] : -q[60 - a];
}
#endif
