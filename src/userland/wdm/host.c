#include "wdm.h"
/* Called by the serialized, isolated Ring-3 supervisor trampoline. */
uint32_t desktop_entry(wdm_request153 *r)
{
    if (!r || r->version != WDM153_ABI)
        return 1;
    return (r->op == WDM153_INIT ? UserDesktopInitialize() : UserDesktopDispatch(r)) ? 0u : 1u;
}
