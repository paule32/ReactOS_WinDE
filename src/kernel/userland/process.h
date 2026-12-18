#ifndef REDE_PROCESS41_H
#define REDE_PROCESS41_H
#include "pe_image.h"
#define UL_PROCESS_LIMIT 272
#define UL_USER_LOW 0x40000000u
#define UL_USER_HIGH 0x80000000u
#define UL_STACK_TOP 0x7ff00000u
#define UL_STACK_SIZE 65536u
/* Backend owns page tables and physical pages, and must enforce user permissions.
   map copies bytes, does not retain source. destroy releases every owned page.
   All calls serialized by caller; no concurrent execution or scheduling. */
typedef struct
{
    void *ctx;
    void *(*alloc)(void *, ul32);
    void (*release)(void *, void *);
    int (*create)(void *, ul32 *);
    int (*map)(void *, ul32, ul32, const ul8 *, ul32, ul32);
    void (*destroy)(void *, ul32);
} ul_backend;
typedef struct
{
    ul32 pid, space, state, entry, stack, exit_code, base, size, last_error;
} ul_process;
struct ul_dos_state288;
typedef struct
{
    ul_backend ops;
    ul32 next_pid;
    ul_process slots[UL_PROCESS_LIMIT];
    struct ul_dos_state288 *dos288[UL_PROCESS_LIMIT];
} ul_processes;
enum
{
    UL_READY = 1,
    UL_RUNNING = 2,
    UL_EXITED = 3,
    UL_RESIDENT = 4
};
int ul_process_init(ul_processes *, const ul_backend *);
ul_process *ul_process_create(ul_processes *, const ul8 *, ul32, ul32);
int ul_process_start(ul_processes *, ul32);
int ul_process_exit(ul_processes *, ul32, ul32);
int ul_process_reap(ul_processes *, ul32);
ul_process *ul_process_find(ul_processes *, ul32);
#endif
