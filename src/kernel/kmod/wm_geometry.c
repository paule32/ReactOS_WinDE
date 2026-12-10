#include "wm_geometry.h"
unsigned wm_caption91(uint32_t w, uint32_t h, uint32_t x, uint32_t y)
{
    if (w < 56 || x >= w || y >= h || y < 4 || y >= 20 || x < w - 56)
        return 0;
    uint32_t a = x - (w - 56);
    return a < 16 ? 1 : a >= 18 && a < 34 ? 2 : a >= 36 && a < 52 ? 3 : 0;
}
unsigned wm_edges91(uint32_t w, uint32_t h, uint32_t x, uint32_t y)
{
    if (w < 24 || h < 24 || x >= w || y >= h)
        return 0;
    unsigned e = x < 5 ? WM91_LEFT : x >= w - 5 ? WM91_RIGHT : 0;
    e |= y < 5 ? WM91_TOP : y >= h - 5 ? WM91_BOTTOM : 0;
    if (e & (WM91_LEFT | WM91_RIGHT))
    {
        if (!(e & (WM91_TOP | WM91_BOTTOM)))
            e |= y < 12 ? WM91_TOP : y >= h - 12 ? WM91_BOTTOM : 0;
    }
    else if (e)
        e |= x < 12 ? WM91_LEFT : x >= w - 12 ? WM91_RIGHT : 0;
    return e;
}
