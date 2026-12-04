#include "../shell32/abi.h"
static uint32_t trap(uint32_t n,uint32_t a,uint32_t b){
#if defined(__i386__) || defined(_M_IX86)
 __asm__ volatile("int $0x80":"+a"(n):"b"(a),"c"(b):"memory","cc");return n;
#else
 (void)n;(void)a;(void)b;return REDE54_ERR;
#endif
}
K32_API uint32_t RedeFsCall(rede_request54*r){return trap(REDE54_FS,(uint32_t)(uintptr_t)r,0);}
K32_API uint32_t RedeReadFile(rede_request54*r){if(!r)return REDE54_ERR;r->op=R54_READ;return RedeFsCall(r);}
K32_API uint32_t RedeWriteFile(rede_request54*r){if(!r||(r->op!=R54_WRITE&&r->op!=R54_EXTEND))return REDE54_ERR;return RedeFsCall(r);}
K32_API uint32_t RedePresent(const uint16_t*f,int caret){return trap(REDE54_PRESENT,(uint32_t)(uintptr_t)f,(uint32_t)caret);}
K32_API uint32_t RedeGetDate(void){return trap(REDE54_DATE,0,0);}
K32_API uint32_t RedeBeep(void){return trap(REDE54_BEEP,0,0);}

static uint32_t cd56(rede_cd56*r,uint32_t op){if(!r)return REDE54_ERR;r->version=REDE54_ABI;r->op=op;return trap(REDE56_CD,(uint32_t)(uintptr_t)r,0);}
K32_API uint32_t RedeCdStat(rede_cd56*r){return cd56(r,R56_STAT);}
K32_API uint32_t RedeCdRead(rede_cd56*r){return cd56(r,R56_READ);}
K32_API uint32_t RedeCdNext(rede_cd56*r){return cd56(r,R56_NEXT);}

static void zero_request69(rede_request54*r){volatile uint8_t*p=(volatile uint8_t*)r;for(unsigned i=0;i<sizeof(*r);i++)p[i]=0;}
K32_API uint32_t RedeMountVolume(rede_request54*r,char drive){if(!r||(drive!='C'&&(drive<'E'||drive>'Z')))return REDE54_ERR;zero_request69(r);r->version=REDE54_ABI;r->op=R54_MOUNT;if(drive!='C'){r->path[0]=drive;r->path[1]=':';}return RedeFsCall(r);}
K32_API uint32_t RedeEjectVolume(rede_request54*r,char drive){if(!r||drive<'E'||drive>'Z'||!(r->flags&REDE69_GENERATION_MASK))return REDE54_ERR;uint32_t cookie=r->flags&REDE69_GENERATION_MASK;zero_request69(r);r->version=REDE54_ABI;r->op=R54_USB_EJECT69;r->flags=cookie;r->path[0]=drive;r->path[1]=':';return RedeFsCall(r);}

#include "../shell32/net.h"
NET70_KAPI uint32_t RedeNetCall(rede_net70*r){return trap(REDE_NET70,(uint32_t)(uintptr_t)r,0);}
#include "../shell32/app.h"
NET70_KAPI uint32_t RedeAppCall(rede_app70*r){return trap(REDE_APP70,(uint32_t)(uintptr_t)r,0);}

#include "../shell32/gui.h"
K32_API uint32_t RedeGuiCall(rede_gui*r){return trap(REDE_GUI,(uint32_t)(uintptr_t)r,0);}

#include "../shell32/memory.h"
K32_API uint32_t RedeMemoryInfo(rede_memory*r){return trap(REDE_MEMORY,(uint32_t)(uintptr_t)r,0);}
