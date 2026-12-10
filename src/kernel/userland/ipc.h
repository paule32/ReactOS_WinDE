#ifndef REDE_IPC48_H
#define REDE_IPC48_H
#include "process.h"
#define UL_QUEUE48 32u
#define UL_WINDOWS48 32u
typedef struct
{
    ul32 sender, target, kind, a, b;
} ul_event48;
typedef struct
{
    ul32 owner, id;
    int x, y, w, h;
} ul_window48;
typedef struct
{
    ul_event48 events[UL_QUEUE48];
    ul32 count, next;
    ul_window48 windows[UL_WINDOWS48];
} ul_ui48;
void ul_ui_init48(ul_ui48 *);
int ul_post48(ul_ui48 *, ul_processes *, ul32, ul32, ul32, ul32, ul32);
int ul_recv48(ul_ui48 *, ul32, ul_event48 *);
ul32 ul_window_create48(ul_ui48 *, ul_processes *, ul32, int, int, int, int);
int ul_window_move48(ul_ui48 *, ul32, ul32, int, int, int, int);
void ul_ui_release48(ul_ui48 *, ul32);
#endif
