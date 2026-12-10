#ifndef REDE_CONSOLE30_H
#define REDE_CONSOLE30_H
#include "native.h"
#define CON_HISTORY 256u
#define CON_LINE 128u
#define CON_ROWS 64u
#define CON_PATH 193u
#define CON_COMMANDS 32u
#define CON_CLIP_CAP (CON_ROWS*(CON_LINE+1u)+1u)
enum
{
    CON_KEY_UP = 0x100,
    CON_KEY_DOWN,
    CON_KEY_LEFT,
    CON_KEY_RIGHT,
    CON_KEY_HOME,
    CON_KEY_END,
    CON_KEY_DELETE
};
typedef struct
{
    u32 len;
    char text[CON_CLIP_CAP];
} con_clipboard;
/* Asynchronous network job, no dynamic allocation or borrowed pointers. */
typedef struct
{
    u32 phase, target, deadline, next, sent, received, attempts, total;
    int socket;
    u16 dns_id;
    char host[CON_LINE];
} con_net_job;
/* Caller-owned mapped RAM, not native BSS. Lines are logical lines, reflowed
   into the current viewport. No pointer fields in persistent state. */
typedef struct
{
    u32 start, count, scroll, input_len;
    char history[CON_HISTORY][CON_LINE];
    char input[CON_LINE], path[CON_PATH];
    u32 edit, cmd_start, cmd_count, cmd_nav;
    char commands[CON_COMMANDS][CON_LINE], draft[CON_LINE];
    u32 view_cols, view_rows, view_scroll, sel_a, sel_b, sel_active;
    con_net_job job;
} con_state;
void con_init(con_state *s);
int con_key(con_state *s, u32 key, const u8 *rtc, fat32 *fs);
void con_scroll(con_state *s, int delta);
void con_view(con_state *s, u32 cols, u32 rows, char *out, u32 meta[4]);
/* Viewport selection is half-open, in visible character cells. It survives
   repaint, but is cleared by edits, output, scrolling or reflow. */
void con_select(con_state *, u32 action, u32 col, u32 row);
int con_selection(const con_state *, u32 row, u32 range[2]);
int con_copy(const con_state *, const char *view, con_clipboard *);
int con_paste(con_state *, const con_clipboard *);
void con_output(con_state *, const char *);
#ifdef REDE_NETWORK30
#include "network/network.h"
int con_ping_start(con_state *, net_state *, const char *, u32);
int con_net_command(con_state *, net_state *, const char *, const char *);
int con_net_tick(con_state *, net_state *, u32 now);
void con_net_cancel(con_state *, net_state *);
#endif
#endif
