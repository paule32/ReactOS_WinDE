#ifndef REDE_MDI240_H
#define REDE_MDI240_H
#include "panel159.h"
#include "../dbasec/formlimits293.h"
enum
{
    IDE240 = 17,
    RUN240 = 18,
    DBRUN267 = 21,
    HOSTWIN357 = 22,
    DIRECT267 = 0x267dba03u,
    COMMAND268 = 0x268dba04u,
    PAINT247 = 19,
    HELP254 = 20,
    MDI_LINK247 = 10,
    MDI_COMMANDS = 1792,
    MDI_TEXT = 8192,
    MDI_MENU_LINE361 = 17,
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
    RUN_HELP254,
    RUN_ABORT263,
    RUN_LOG285,
    RUN_PAGE293,
    ABORTED_FORM263 = -2
};
/* RUN_LOG285 uses three 256-byte strings in the existing 960-byte output
 * payload, addressed by target (first line). Normal replies keep 12 x 80. */
#define COMMAND_LINE285 256u
#define COMMAND_PAGE285 3u
#define COMMAND_MAX285 128u
/* Value-only messages. No shared pointers between the two processes. */
typedef struct {
    uint16_t id;
    uint8_t kind, state;
    int x,y,w,h;
    char text[48];
} run_control293;
typedef struct
{
    unsigned action, file, target, failed;
    /* Request path and reply position are mutually exclusive. Preserve
       the packet size and the draw list offsets used by kernel/wm/mdi240.asm. */
    union
    {
        char path[96]; /* Packed FAT source or absolute path for COMMAND268. */
        struct { int left, top; unsigned generation, log_total, control_total293, control_next293;
                 unsigned revision294, base294, delta294, changes294; } position;
    };
    int form, width, height, count, lines;
    char title[64], output[12][80];
    run_control293 buttons[RUN_PAGE_SIZE293];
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
