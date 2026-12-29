#ifndef REDE_POPUP383_H
#define REDE_POPUP383_H
#include <stdint.h>

#define REDE_POPUP_PANEL_LIMIT 24u
#define REDE_POPUP_MAX_WIDTH 1920u
#define REDE_POPUP_MAX_HEIGHT 1080u

/* One opaque RGB565 bitmap per menu, in desktop coordinates. The dirty
 * rectangle of a menu bitmap consists of full-width rows [first, end). */
typedef struct {
    uint32_t x, y, width, height, pixels, first, end;
} rede_popup_panel383;
typedef struct {
    uint32_t count;
    rede_popup_panel383 panels[REDE_POPUP_PANEL_LIMIT];
} rede_popup_scene383;
_Static_assert(sizeof(rede_popup_panel383)==28 &&
               sizeof(rede_popup_scene383)==4+24*28,"Popup compositor ABI");
#endif
