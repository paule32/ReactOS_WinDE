#ifndef REDE_GUI_H
#define REDE_GUI_H
#include "abi.h"
/* Fixed-size wire format, no cross-address-space pointers. Shell is the
 * compositor; each child owns its state. Events execute cooperatively. */
#define REDE_GUI 0x0147u
#define GUI_ABI 6u
#define GUI_LIMIT 10u
#define GUI_CELLS 2000u
#define GUI_SHADOW 0x0700u
#define GUI_STACK_REQUEST 16384u
#define GUI_CLIP_CAP 8192u
#define GUI_EDIT_SELECTED 1u
#define GUI_EDIT_MODAL 2u
#define GUI_EDIT_UNDO 4u
#define GUI_EDIT_REDO 8u
#define GUI_PATH 256u
enum
{
    GUI_DNS = 1,
    GUI_NIC_A,
    GUI_NIC_B,
    GUI_FTP,
    GUI_DESIGN,
    GUI_TABLE,
    GUI_CONSOLE,
    GUI_EDIT,
    GUI_DBASEC
};
/* DBASEC: GUI_SOURCE_APPEND.pressed marks the first chunk of a new run;
 * GUI_REFRESH.pressed raises/reopens its log without parsing.
 * GUI_MOUSE.field carries the desktop mouse-press serial (uint32 bit pattern).
 * GUI_TASK_SWITCH: DBASEC only, field = direction (+1/-1), pressed =
 * enter group from outside (1), or advance within group (0).
 * search_result = 1 selected, 0 end of group.
 * DBASEC sets GUI_EDIT_MODAL in editor_flags while ReadModal is suspended.
 * The shell routes mouse and keyboard events to this process until it clears.
 * Wire layout unchanged. */
enum
{
    GUI_OPEN = 1,
    GUI_KEY,
    GUI_MOUSE,
    GUI_REFRESH,
    GUI_CLOSE,
    GUI_FIELDS,
    GUI_FIND,
    GUI_TICK,
    GUI_FIND_MORE,
    GUI_FIND_CANCEL,
    GUI_EDIT_ACTION,
    GUI_SAVE,
    GUI_SAVE_AS,
    GUI_SOURCE,
    GUI_SOURCE_APPEND,
    GUI_RUN,
    GUI_TASK_SWITCH
};
enum
{
    GUI_ED_CLOSE = 1,
    GUI_ED_CUT,
    GUI_ED_COPY,
    GUI_ED_PASTE,
    GUI_ED_ALL,
    GUI_ED_MOVE,
    GUI_ED_SIZE,
    GUI_ED_UNDO,
    GUI_ED_REDO
};
enum
{
    GUI_FAILED = 0,
    GUI_LIVE,
    GUI_CLOSED
};
typedef struct
{
    uint32_t version, op, kind, id, status, drive, media;
    int32_t x, y, pressed, held, wheel, right;
    uint32_t scan, ch;
    int32_t caret, capture, help;
    int32_t search_result, field, field_count;
    uint32_t cwd_drive, cwd_media, console_busy;
    uint32_t tick, console_edit; /* kernel PIT ticks, console launch request */
    char cwd_c[GUI_PATH], cwd_d[GUI_PATH], cwd_e[GUI_PATH];
    char fields[128][12];
    char path[GUI_PATH];
    uint16_t cells[GUI_CELLS];
    uint32_t cliplen, editor_flags;
    uint8_t clip[GUI_CLIP_CAP];
} rede_gui;
K32_API uint32_t RedeGuiCall(rede_gui *);
#endif
