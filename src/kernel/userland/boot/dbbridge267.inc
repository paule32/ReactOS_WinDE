#include "../../../common/dbwire267.h"
/* The compiler and runner are independent, hash-bound PE32 processes.
   Transfer only the published bytecode. No shared writable mappings. */
static int db_transfer267(shell_state54 *s, ul_process *compiler, ul32 address, app_slot117 *runner,
                          ul_process *child)
{
    db_wire267 w;
    ul32 result = 0, va = UL_STACK_TOP - UL_STACK_SIZE;
    ul_platform43 *platform = &s->shared.platform;
    if (!child || !ul_copy46(platform, compiler->space, address, &w, sizeof w, 0) ||
        w.version != DB_READY267 || w.size < 128 || w.size > UL_VM_HIGH - UL_VM_LOW ||
        !ul_user_range(platform, compiler->space, w.address, w.size, 0))
        return 0;
    ul32 src = w.address;
    w.address = 0;
    w.version = DB_RESERVE267;
    if (!ul_copy46(platform, child->space, va, &w, sizeof w, 1) ||
        !ul_call_entry50(&runner->invoke, child->pid, child->entry, &va, 1, 0, &result) ||
        !result || !ul_user_range(platform, child->space, result, w.size, 1))
        return 0;
    ul8 *buf = allocate(s->env, REDE54_IO);
    if (!buf)
        return 0;
    unsigned off = 0;
    while (off < w.size)
    {
        unsigned n = w.size - off;
        if (n > REDE54_IO)
            n = REDE54_IO;
        if (!ul_copy46(platform, compiler->space, src + off, buf, n, 0) ||
            !ul_copy46(platform, child->space, result + off, buf, n, 1))
            break;
        off += n;
    }
    release(s->env, buf);
    if (off != w.size)
        return 0;
    if (w.mode == DB_HIT267)
        message("DBRUN267 CACHE HIT\n");
    else if (w.mode == DB_SAVED267)
        message("DBRUN267 COMPILED AND SAVED\n");
    else if (w.mode == DB_EXPLICIT267)
        message("DBRUN267 DIRECT\n");
    else
        message("DBRUN267 MEMORY\n");
    return 1;
}
