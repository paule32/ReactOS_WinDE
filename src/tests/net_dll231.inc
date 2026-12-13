/* Host equivalent of the packed /noentry DLL wrapper. The simulated user
 * address space receives only the scratch bytes. The real loader verifies
 * the checksum and commits the read-only code pages. */
#include "process_runtime.h"
#include "../userland/cabinet/cabinet.c"
static int attach231(void *ctx, ul32 pid, ul32 entry, ul32 base, ul32 reason, ul32 *result)
{
    ul_loader50 *l = ctx;
    assert(pid == l->pid);
    for (unsigned j = 0; j < UL_MODULE_LIMIT; j++)
    {
        ul_module *m = &l->modules.slots[j];
        if (!m->refs || m->base != base)
            continue;
        ul_pack120 *pk = &l->pack120[j];
        assert(entry == base + m->pe.entry && pk->base == base);
        if (reason == UL_DLL_ATTACH)
        {
            assert(pk->state == CAB120_PENDING && ul_module_get(&l->modules, "CABINET.DLL"));
            assert(RedeCabinetExpandImage(m->image, m->pe.size, pk->meta, base));
            assert(ul_copy46(l->platform, l->space, base + pk->scratch,
                             m->image + pk->scratch, pk->bytes, 1));
            assert(ul_pack_gate120(l->platform, l->space, pk, base, pk->meta, CAB120_COMMIT) == 1);
        }
        assert(pk->state == CAB120_READY);
        *result = 1;
        return 1;
    }
    return 0;
}
