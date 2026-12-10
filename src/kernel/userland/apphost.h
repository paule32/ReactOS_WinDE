#ifndef REDE_APPHOST49_H
#define REDE_APPHOST49_H
#include "invoke.h"
#define UL_APP_STATE49 0x6e000000u
#define UL_APP_SURFACE49 (UL_APP_STATE49+4096u)
#define UL_APP_DATA49 (UL_APP_STATE49+8192u)
#define UL_APP_LIMIT49 65536u
#define UL_APP_CELLS49 2000u
/* Explicit i386 wire format; host pointers are never copied into ring 3. */
typedef struct
{
    char name[12];
    ul8 type, len, dec, index;
} ul_app_field49;
typedef struct
{
    ul32 magic, event, key, cells, cols, rows, data, size, capacity, pos, row, col, top, left,
        dirty, deleted, field_count, year, month, day;
    ul_app_field49 fields[128];
} ul_app_wire49;
typedef struct
{
    ul_invoker50 *invoker;
    ul32 pid, space, capacity, ready;
} ul_app_host49;
/* New, inactive process created with ul_spawn_auto50; destroy the process if
 * preparation fails (partially allocated mappings belong to that process).
 * Optional packed FAT path to load; empty path creates an empty buffer. */
int ul_app_prepare49(ul_app_host49 *, ul_invoker50 *, ul32, const char *, ul32, ul32, ul32, ul32);
/* Event 1=open,2=key,3=render,4=save; status follows app45 ABI. */
int ul_app_event49(ul_app_host49 *, ul32, ul32, ul32 *);
int ul_app_surface49(ul_app_host49 *, ul16 *);
int ul_app_save49(ul_app_host49 *, const char *, int);
#endif
