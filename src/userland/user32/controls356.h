#ifndef REDE_USER32_CONTROLS356_H
#define REDE_USER32_CONTROLS356_H
#include "../gdi32/gdi32.h"

#if defined(_WIN32) && !defined(REDE_USER32_BUILD)
#define REDE_CONTROLS_API __declspec(dllimport)
#else
#define REDE_CONTROLS_API
#endif

enum {
    REDE_BUTTON=1, REDE_EDIT, REDE_CHECKBOX, REDE_TAB, REDE_RADIO=32
};
enum {
    REDE_CONTROL_SELECTED=1, REDE_CONTROL_PRESSED=2, REDE_CONTROL_DISABLED=4
};
#define REDE_CONTROL_LIMIT 128u

/* An application declares the controls once and updates their values or flags.
 * Passing the same list to render and hit-test keeps the geometry in sync. */
typedef struct {
    uint32_t type, id, flags;
    int32_t x,y,w,h;
    char text[64]; /* CP1252 with the built-in bitmap glyph subset */
} REDE_CONTROL;

REDE_CONTROLS_API int REDE_GDI_CALL RedeDrawControls(GDIHANDLE, const REDE_CONTROL *, uint32_t);
REDE_CONTROLS_API uint32_t REDE_GDI_CALL RedeHitTestControls(const REDE_CONTROL *, uint32_t, int32_t, int32_t);
#endif
