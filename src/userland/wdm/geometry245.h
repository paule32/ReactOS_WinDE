#ifndef REDE_GEOMETRY245_H
#define REDE_GEOMETRY245_H
#include "mdi242.h"

typedef struct
{
    int x, y, w, h;
} wdm_rect245;
WDM242 unsigned WdmMdiEdge245(int, int, int, int);
WDM242 void WdmMdiAdjust245(wdm_rect245 *, const wdm_rect245 *, unsigned, int, int, int, int);

#if defined(REDE_WDM_BUILD) || !defined(_WIN32)
/* Hit testing is in frame-local coordinates. Captions and their buttons
 * are separate, higher-priority controls in each client. */
WDM242 unsigned WdmMdiEdge245(int x, int y, int w, int h)
{
    if (x < 0 || y < 0 || x >= w || y >= h)
        return 0;
    unsigned e = 0;
    if (x < 5)
        e |= WDM153_LEFT;
    else if (x >= w - 5)
        e |= WDM153_RIGHT;
    if (y < 5)
        e |= WDM153_TOP;
    else if (y >= h - 5)
        e |= WDM153_BOTTOM;
    if (e & (WDM153_LEFT | WDM153_RIGHT))
    {
        if (!(e & (WDM153_TOP | WDM153_BOTTOM)))
        {
            if (y < 12)
                e |= WDM153_TOP;
            else if (y >= h - 12)
                e |= WDM153_BOTTOM;
        }
    }
    else if (e & (WDM153_TOP | WDM153_BOTTOM))
    {
        if (x < 12)
            e |= WDM153_LEFT;
        else if (x >= w - 12)
            e |= WDM153_RIGHT;
    }

    return e;
}
static inline int wdmClamp245(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}
/* Work from the rectangle captured on button-down. A crossing pointer
 * stops at the minimum size without displacing the opposite edge. */
static inline void wdmAxis245(int *origin, int *size, int low, int extent, int delta, int minimum,
                              unsigned edge, int move)
{
    int high = low + extent;
    if (minimum > extent)
        minimum = extent;
    if (move)
    {
        *size = wdmClamp245(*size, minimum, extent);
        *origin = wdmClamp245(*origin + delta, low, high - *size);
    }
    else if (edge == 1)
    {
        int end = *origin + *size;
        *origin = wdmClamp245(*origin + delta, low, end - minimum);
        *size = end - *origin;
    }
    else if (edge == 2)
        *size = wdmClamp245(*size + delta, minimum, high - *origin);
}
WDM242 void WdmMdiAdjust245(wdm_rect245 *a, const wdm_rect245 *bounds, unsigned edges, int dx,
                            int dy, int minw, int minh)
{
    wdmAxis245(&a->x, &a->w, bounds->x, bounds->w, dx, minw, edges & 3, !edges);
    wdmAxis245(&a->y, &a->h, bounds->y, bounds->h, dy, minh, (edges >> 2) & 3, !edges);
}
#endif
#endif
