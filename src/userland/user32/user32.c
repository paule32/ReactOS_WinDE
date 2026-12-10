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

#include "messagebox.h"
static void mbcopy193(char *out, const char *in, unsigned cap)
{
    unsigned n=0;
    if(in) while(n+1<cap && in[n]) { out[n]=in[n]; ++n; }
    while(n<cap) out[n++]=0;
}
int MB193_CALL MessageBoxA(uint32_t owner, const char *text, const char *caption, uint32_t type)
{
    rede_messagebox193 r;
    r.owner=owner; r.type=type;
    mbcopy193(r.text,text,sizeof r.text);
    mbcopy193(r.caption,caption,sizeof r.caption);
#if defined(__i386__) || defined(_M_IX86)
    uint32_t result=REDE_MESSAGEBOX193;
    __asm__ volatile("int $0x80" : "+a"(result) : "b"((uint32_t)(uintptr_t)&r), "c"(0u) : "memory", "cc");
    return result==0xffffffffu ? 0 : (int)result;
#else
    return 0;
#endif
}
int MB193_CALL MessageBox(uint32_t owner, const char *text, const char *caption, uint32_t type)
{
    return MessageBoxA(owner,text,caption,type);
}
