#ifndef REDE_WDM153_H
#define REDE_WDM153_H
#include <stdint.h>
#include "../../include/desktop_geometry.h"
/* Private desktop protocol, not Microsoft's Windows Driver Model. All
 * fields are values, never kernel addresses or process-local pointers. */
#define WDM153_ABI 2u
#define WDM155_MAX_WINDOWS 128u
#define REDE_WDM153_VERSION 0x014fu
#define WDM153_WORK_W 800
#define WDM153_WORK_H 566
#define WDM153_LEFT 1u
#define WDM153_RIGHT 2u
#define WDM153_TOP 4u
#define WDM153_BOTTOM 8u
#define WDM153_RESIZE 16u
#define WDM153_DRAG_MOVED 1u
#define WDM153_RELEASE 2u
enum
{
    WDM153_INIT = 0,
    WDM153_WHEEL,
    WDM153_FRAME,
    WDM153_TOGGLE,
    WDM153_MOVE,
    WDM153_SIZE,
    WDM153_CYCLE
};
typedef struct
{
    uint32_t version, op;
    int32_t x, y, w, h; /* rectangle, or FRAME local pointer */
    int32_t a, b, c, d; /* per-operation input (see policy.c) */
    uint32_t flags, id;
    int32_t result, rx, ry, rw, rh; /* response only */
    int32_t work_width, work_height; /* trusted work area, excluding the taskbar */
} wdm_request153;
/* Cycle only: a,b,c,d,flags contain handle-indexed bitset (1..128). */
static inline int wdm_cycle_visible238(const wdm_request153 *r, unsigned id)
{
    if (!id || id > WDM155_MAX_WINDOWS) return 0;
    uint32_t words[5] = {(uint32_t)r->a,(uint32_t)r->b,(uint32_t)r->c,(uint32_t)r->d,r->flags};
    return !!(words[id/32] & (1u << (id%32)));
}
#if defined(_WIN32) && defined(REDE_WDM_BUILD)
#define WDM_API __declspec(dllexport)
#elif defined(_WIN32)
#define WDM_API __declspec(dllimport)
#else
#define WDM_API
#endif
#if defined(_WIN32) && defined(REDE_USER32_BUILD)
#define USER_API __declspec(dllexport)
#elif defined(_WIN32)
#define USER_API __declspec(dllimport)
#else
#define USER_API
#endif
WDM_API int WdmInitialize(void);
WDM_API int WdmDispatch(wdm_request153 *);
USER_API int UserDesktopInitialize(void);
USER_API int UserDesktopDispatch(wdm_request153 *);
#endif
