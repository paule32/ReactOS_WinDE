#ifndef REDE_MDI240_H
#define REDE_MDI240_H
#include "panel159.h"
enum
{
    IDE240 = 17,
    RUN240 = 18,
    PAINT247 = 19,
    HELP254 = 20,
    MDI_LINK247 = 10,
    MDI_COMMANDS = 1792,
    MDI_TEXT = 8192,
    MDI_DOWN = 2,
    MDI_KEY = 3,
    MDI_MOVE = 4,
    MDI_UP = 5,
    MDI_WHEEL = 6,
    MDI_REPLY = 8,
    MDI_SERVICE = 9,
    RUN_OPEN = 1,
    RUN_CLICK,
    RUN_RESUME,
    RUN_STOP,
    RUN_PAINT247,
    RUN_LINK247,
    RUN_HELP254
};
/* Value-only messages. No shared pointers between the two processes. */
typedef struct
{
    unsigned action, file, target, failed;
    char path[96]; /* Stage 241: packed FAT path for the selected source. */
    int form, width, height, count, lines;
    char title[64], output[12][80];
    struct
    {
        int id, x, y, w, h;
        char text[48];
    } buttons[16];
} run240;
typedef struct
{
    uint16_t x, y, w, h, color, style;
} draw240;
typedef struct
{
    panel159_wire panel;
    run240 run;
    unsigned count, used;
    draw240 items[MDI_COMMANDS];
    char text[MDI_TEXT];
} mdi240;
_Static_assert(sizeof(run240) == 2244 && sizeof(draw240) == 12, "MDI presentation ABI");
_Static_assert(sizeof(mdi240) < 32768, "leave room for panel stack");
#endif
