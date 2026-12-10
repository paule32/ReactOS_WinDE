#include "../wdm/wdm.h"
/* Application-facing USER32 entry points; WDM is the policy implementation.
 * These are private ReactOS WinDE APIs, not yet the Windows USER32 ABI. */
USER_API int UserDesktopInitialize(void)
{
    return WdmInitialize();
}
USER_API int UserDesktopDispatch(wdm_request153 *r)
{
    return WdmDispatch(r);
}
