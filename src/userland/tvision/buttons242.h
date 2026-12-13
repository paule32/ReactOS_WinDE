#ifndef BUTTONS242_H
#define BUTTONS242_H
#include "tvision.h"
/* The owner supplies a clipped hit rectangle. A pointer leaving that region
   disarms this press until release, even if it later comes back. */
typedef struct
{
    tv_rect bounds;
    int held, armed;
} tv_press242;
typedef struct
{
    tv_rect face;
    int bevel, labelX, labelY;
} tv_button242;
enum
{
    TV_DOWN242 = 2,
    TV_MOVE242 = 4,
    TV_UP242 = 5
};
#if !defined(_WIN32)
#define TV242 static inline
#else
#define TV242 TV_API
#endif
TV242 void TButtonCreate242(tv_button242 *, int, int, int, int, int, int);
TV242 int TButtonEvent242(tv_press242 *, int, int, int);
#if defined(TV_BUILD) || !defined(_WIN32)
TV242 void TButtonCreate242(tv_button242 *b, int x, int y, int w, int h, int chars, int pressed)
{
    b->face = (tv_rect){x, y, w, h};
    b->bevel = pressed ? 2 : 1;
    int left = (w - chars * 7) / 2;
    b->labelX = x + (left < 4 ? 4 : left) + !!pressed;
    b->labelY = y + (h - 16) / 2 + !!pressed;
}
TV242 int TButtonEvent242(tv_press242 *p, int op, int x, int y)
{
    tv_rect a = p->bounds;
    int inside = x >= a.x && y >= a.y && x < a.x + a.w && y < a.y + a.h;
    if (op == TV_DOWN242)
        p->held = p->armed = inside;
    if (!inside)
        p->armed = 0;
    if (op != TV_UP242)
        return 0;
    int click = p->held && p->armed;
    p->held = p->armed = 0;
    return click;
}
#endif
#endif
