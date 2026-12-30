#include "invoke.h"
#include <stddef.h>
#if defined(__i386__)
_Static_assert(offsetof(ul_context46, saved_esp) == 12, "asm context layout");
_Static_assert(offsetof(ul_context46, parent) == 32, "asm parent layout");
_Static_assert(offsetof(ul_context46, user_cr3) == 36, "asm CR3 layout");
_Static_assert(offsetof(ul_context46, in_gate) == 40, "asm gate layout");
_Static_assert(offsetof(ul_context46, slice) == 44, "asm slice layout");
_Static_assert(offsetof(ul_context46, ticks_left) == 48, "asm tick layout");
#endif
_Static_assert(offsetof(ul_trap46, eax) == 28, "asm trap layout");
_Static_assert(offsetof(ul_trap46, cs) == 36, "asm CS layout");
/* mov ebx,eax; mov eax,UL49_RETURN; int 80h; ud2. Page is RX. */
static const ul8 trampoline[11] = {
    0x89, 0xc3, 0xb8, (ul8)UL49_RETURN, (ul8)(UL49_RETURN >> 8), 0, 0, 0xcd, 0x80, 0x0f, 0x0b};
static int gate_page(ul_invoker50 *t, ul_process *p)
{
    ul_platform43 *k = t->service.platform;
    ul_backend *b = &t->service.processes->ops;
    ul8 code[11];
    if (ul_user_range(k, p->space, UL_CALL_GATE50, 4096, 0))
    {
        if (ul_user_range(k, p->space, UL_CALL_GATE50, 4096, 1) ||
            !ul_copy46(k, p->space, UL_CALL_GATE50, code, sizeof code, 0))
            return 0;
        for (ul32 i = 0; i < sizeof code; i++)
            if (code[i] != trampoline[i])
                return 0;
        return 1;
    }
    ul8 *page = b->alloc(b->ctx, 4096);
    int ok;
    if (!page)
        return 0;
    for (ul32 i = 0; i < 4096; i++)
        page[i] = i < sizeof trampoline ? trampoline[i] : 0;
    ok = b->map(b->ctx, p->space, UL_CALL_GATE50, page, 4096, 0x60000000u);
    b->release(b->ctx, page);
    return ok;
}
_Static_assert(offsetof(ul_slice46, resume) == 68 && offsetof(ul_slice46, x87) == 72, "asm resume layout");
static int call_entry(ul_invoker50 *t, ul32 pid, ul32 entry, const ul32 *args, ul32 count,
                      int dll, ul32 *out, ul_slice46 *slice)
{
    ul_process *p;
    ul32 stack[9], sp, old, code = 0;
    ul_context46 cpu = {0};
    ul_service49 service;
    ul_gate49 gate = {0};
    int ok;
    if (!t || !t->enter || !out || !t->service.processes || !t->service.platform || count > 8 ||
        (count && !args) || (p = ul_process_find(t->service.processes, pid)) == 0)
        return 0;
    old = p->state;
    if (old != UL_READY && old != UL_EXITED &&
        !(old == UL_RESIDENT && t->service.dos_resident_call288 && !dll) &&
        !(dll && old == UL_RUNNING && t->service.loader && t->service.loader->pid == pid &&
          t->service.loader->suspended))
        return 0;
    if (!ul_user_range(t->service.platform, p->space, entry, 1, 0) ||
        ul_user_range(t->service.platform, p->space, entry, 1, 1) || !gate_page(t, p))
        return 0;
    sp = (dll ? UL_DLL_STACK_TOP : p->stack) - (count + 1) * 4;
    stack[0] = UL_CALL_GATE50;
    for (ul32 i = 0; i < count; i++)
        stack[i + 1] = args[i];
    if ((!slice || !slice->resume) &&
        !ul_copy46(t->service.platform, p->space, sp, stack, (count + 1) * 4, 1))
        return 0;
    service = t->service;
    service.pid = pid;
    service.exit_requested = 0;
    service.exit_code = 0;
    cpu.esp0 = t->esp0;
    cpu.dispatch = ul_trap_dispatch49;
    cpu.opaque = &gate;
    cpu.slice = slice;
    cpu.ticks_left = 2;
    gate.cpu = &cpu;
    gate.service = &service;
    gate.call_mode = 1;
    p->state = UL_RUNNING;
    ok = t->enter(&cpu, p->space, entry, sp, &code);
    p->state = ok && gate.completion == 3 && !dll && old == UL_READY ? UL_RESIDENT : old;
    *out = code;
    if (ok && slice && slice->resume) return 1;
    return ok && (gate.completion == 1 || (!dll && old != UL_RESIDENT &&
                                           (gate.completion == 2 || gate.completion == 3)));
}
int ul_call_entry50(ul_invoker50 *t, ul32 pid, ul32 entry, const ul32 *args, ul32 count, int dll,
                    ul32 *out)
{
    return call_entry(t, pid, entry, args, count, dll, out, 0);
}
int ul_call_slice_amiga(ul_invoker50 *t, ul32 pid, ul32 entry, ul32 argument,
                        ul_slice46 *slice, ul32 *out)
{
    return call_entry(t, pid, entry, &argument, 1, 0, out, slice);
}
int ul_dll_invoke50(void *opaque, ul32 pid, ul32 entry, ul32 base, ul32 reason, ul32 *out)
{
    ul32 args[3] = {base, reason, 0};
    return ul_call_entry50(opaque, pid, entry, args, 3, 1, out);
}
int ul_exec50(ul_invoker50 *t, ul32 pid, ul32 *out)
{
    ul_process *p;
    if (!t || !out || !t->service.processes ||
        (p = ul_process_find(t->service.processes, pid)) == 0 || p->state != UL_READY)
        return 0;
    int ok = ul_call_entry50(t, pid, p->entry, 0, 0, 0, out);
    if (p->state != UL_RESIDENT)
        ul_process_exit(t->service.processes, pid, ok ? *out : 0xffffffffu);
    return ok;
}
