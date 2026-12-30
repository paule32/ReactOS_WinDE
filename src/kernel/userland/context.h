#ifndef REDE_CONTEXT46R2_H
#define REDE_CONTEXT46R2_H
#include "process_runtime.h"
/* UP runner. All kernel mappings,
 * stack and this structure must be present in both address spaces. GDT must
 * provide selectors 08/10/1b/23. The TSS is loaded and the ring-0 thread
 * scheduler stays disabled while the guest or a serialized syscall runs.
 * dispatch returns 0 to resume, 1 to return from ring3. Nested calls
 * are permitted only from an active syscall dispatcher on kernel CR3. */
typedef struct
{
    ul32 edi, esi, ebp, saved_esp, ebx, edx, ecx, eax, eip, cs, flags, esp, ss;
} ul_trap46;
typedef struct
{
    ul32 segments[4];
    ul_trap46 frame;
    ul32 resume;
    unsigned char x87[108];
} ul_slice46;
typedef struct ul_context46_tag
{
    ul32 *esp0;
    int (*dispatch)(void *, ul_trap46 *);
    void *opaque;
    ul32 saved_esp, saved_cr3, saved_esp0, result, active;
    struct ul_context46_tag *parent;
    ul32 user_cr3, in_gate;
    ul_slice46 *slice;
    ul32 ticks_left;
} ul_context46;
#if defined(__i386__)
int ul_cpu_enter46(void *, ul32, ul32, ul32, ul32 *);
void ul_cpu_gate46(void);
void ul_cpu_dos21_287(void);
extern const ul32 ul_cpu_dosvectors288[8];
/* Called by a ring0 exception dispatcher after checking saved CS.RPL=3. */
void ul_cpu_abort46(ul32) __attribute__((noreturn));
extern ul_context46 *ul_cpu_current46;
void ul_cpu_tick_amiga(const void *);
#endif
#endif
