#include "wdm.h"
#include "../shell32/abi.h"
/* All desktop policy runs in the PE32 WDM DLL. The kernel applies the
 * returned decisions to the real windows, and owns framebuffer/I/O. */
K32_API uint32_t RedeDesktopVersion(void);
WDM_API int WdmInitialize(void)
{
    return RedeDesktopVersion() == WDM153_ABI;
}
static int32_t clamp(int32_t n, int32_t lo, int32_t hi)
{
    return n < lo ? lo : n > hi ? hi : n;
}
static int32_t min(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
static int32_t max(int32_t a, int32_t b)
{
    return a > b ? a : b;
}
static int rect(int32_t x, int32_t y, int32_t w, int32_t h)
{
    return x >= 0 && x <= WDM153_MAX_X && y >= 0 && y <= WDM153_MAX_Y && w >= 64 && w <= 800 &&
           h >= 26 && h <= 600;
}
static void output(wdm_request153 *r, int32_t x, int32_t y, int32_t w, int32_t h)
{
    r->rx = x;
    r->ry = y;
    r->rw = w;
    r->rh = h;
}
static int frame(int32_t x, int32_t y, int32_t w, int32_t h, int zoom)
{
    if (x < 0 || y < 0 || x >= w || y >= h)
        return 0;
    if (y >= 4 && y < 20 && x >= w - 56)
    {
        int32_t p = x - (w - 56);
        if (p < 16)
            return 1;
        if (p >= 18 && p < 34)
            return 2;
        if (p >= 36 && p < 52)
            return 3;
    }
    if (zoom)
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
    return e ? (int)(WDM153_RESIZE | e) : 0;
}
WDM_API int WdmDispatch(wdm_request153 *r)
{
    if (!r || r->version != WDM153_ABI)
        return 0;
    r->result = r->rx = r->ry = r->rw = r->rh = 0;
    switch (r->op)
    {
    case WDM153_WHEEL: /* a = signed wheel notches, positive up */
        if (r->a < -128 || r->a > 127)
            return 0;
        r->result = r->a * 3;
        return 1;
    case WDM153_FRAME: /* local pointer x,y; current width/height; flags=zoom */
        if (r->w < 64 || r->w > 800 || r->h < 26 || r->h > 600 || r->flags > 1)
            return 0;
        r->result = frame(r->x, r->y, r->w, r->h, (int)r->flags);
        return 1;
    case WDM153_TOGGLE: /* current rectangle, a..d saved normal, flags=zoom */
        if (!rect(r->x, r->y, r->w, r->h) || r->flags > 1)
            return 0;
        if (r->flags)
        {
            if (!rect(r->a, r->b, r->c, r->d))
                return 0;
            output(r, r->a, r->b, r->c, r->d);
        }
        else
            output(r, 0, 0, WDM153_WORK_W, WDM153_WORK_H);
        r->result = 1;
        return 1;
    case WDM153_MOVE:
    { /* current rect; a,b desired x,y; flags=moved/release */
        if (!rect(r->x, r->y, r->w, r->h) || r->flags > 3)
            return 0;
        int32_t x = clamp(r->a, 0, WDM153_MAX_X), y = clamp(r->b, 0, WDM153_MAX_Y);
        int32_t dx = x - r->x, dy = y - r->y;
        if (dx < 0)
            dx = -dx;
        if (dy < 0)
            dy = -dy;
        r->result = dx >= 8 || dy >= 8 || ((r->flags & 3u) == 3u && (dx || dy));
        output(r, x, y, r->w, r->h);
        return 1;
    }
    case WDM153_SIZE:
    { /* original rect; a,b pointer deltas; flags=edges */
        if (!rect(r->x, r->y, r->w, r->h) || r->id < 1 || r->id > WDM155_MAX_WINDOWS || !r->flags ||
            r->flags > 15 || (r->flags & 3u) == 3u || (r->flags & 12u) == 12u || r->a < -800 ||
            r->a > 800 || r->b < -600 || r->b > 600)
            return 0;
        int32_t x = r->x, y = r->y, w = r->w, h = r->h;
        int32_t mw = r->id == 1   ? 300
                     : r->id == 3 ? 280
                                  : 220,
                mh = r->id == 1   ? 260
                     : r->id == 3 ? 140
                                  : 172;
        if (r->c < 0 || r->c > 800 || r->d < 0 || r->d > 566)
            return 0;
        if (r->c)
            mw = max(64, r->c);
        if (r->d)
            mh = max(26, r->d);
        if (r->flags & WDM153_LEFT)
        {
            int32_t right = x + w;
            mw = max(mw, right - WDM153_MAX_X);
            w = clamp(w - r->a, mw, min(right, 800));
            x = right - w;
        }
        else if (r->flags & WDM153_RIGHT)
            w = clamp(w + r->a, mw, max(mw, 800 - x));
        if (r->flags & WDM153_TOP)
        {
            int32_t bottom = y + h;
            mh = max(mh, bottom - WDM153_MAX_Y);
            h = clamp(h - r->b, mh, min(bottom, WDM153_WORK_H));
            y = bottom - h;
        }
        else if (r->flags & WDM153_BOTTOM)
            h = clamp(h + r->b, mh, max(mh, WDM153_WORK_H - y));
        if (!rect(x, y, w, h))
            return 0;
        output(r, x, y, w, h);
        r->result = 1;
        return 1;
    }
    case WDM153_CYCLE: /* a = visible handle bit mask; id=current focus */
        if (r->id > WDM155_MAX_WINDOWS || ((unsigned)r->a & 1u) || (r->flags & ~1u))
            return 0;
        for (unsigned i = 1; i <= WDM155_MAX_WINDOWS; i++)
        {
            unsigned id = (r->id + i - 1) % WDM155_MAX_WINDOWS + 1;
            if (wdm_cycle_visible238(r,id))
            {
                r->result = (int32_t)id;
                break;
            }
        }
        return 1;
    default:
        return 0;
    }
}
