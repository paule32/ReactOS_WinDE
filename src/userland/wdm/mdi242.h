#ifndef WDM_MDI242_H
#define WDM_MDI242_H
#include "wdm.h"
enum
{
    WDM_SYSTEM242 = 0,
    WDM_RESTORE242,
    WDM_MIN242,
    WDM_MAX242,
    WDM_CLOSE242
};
typedef struct
{
    int held, pressed, lastSystem;
    unsigned lastTime;
} wdm_capture242;
typedef struct
{
    int x, y, w, h, command, enabled;
    const char *label, *shortcut;
} wdm_item242;
#ifdef _WIN32
#define WDM242 WDM_API
#else
#define WDM242 static inline
#endif
WDM242 void WdmMdiItem242(wdm_item242 *, int, int, int, int, int, int);
WDM242 int WdmMdiEvent242(wdm_capture242 *, int, int, int, int, unsigned);
#if defined(REDE_WDM_BUILD) || !defined(_WIN32)
/* Values are local to the importing process. Returned strings live in WDM.DLL. */
WDM242 void WdmMdiItem242(wdm_item242 *p, int x, int y, int width, int state, int index, int menu)
{
    static const char *const labels[] = {"", "Restore", "Minimize", "Maximize", "Close"};
    static const int commands[] = {WDM_SYSTEM242, WDM_MIN242, WDM_MAX242, WDM_CLOSE242};
    static const int offsets[] = {0, 63, 44, 23};
    int cmd = menu ? index + 1 : commands[index];
    if (!menu && index == 2 && state != 1)
        cmd = WDM_RESTORE242;
    p->command = cmd;
    p->x = menu ? x + 3 : index ? x + width - offsets[index] : x + 5;
    p->y = menu ? y + 3 + index * 23 : y + 5;
    p->w = menu ? 181 : 18;
    p->h = menu ? 23 : 17;
    p->label = labels[cmd];
    p->shortcut = cmd == WDM_CLOSE242 ? "Ctrl+F4" : "";
    p->enabled = !(cmd == WDM_RESTORE242 && state == 1) && !(cmd == WDM_MIN242 && state == 2) &&
                 !(cmd == WDM_MAX242 && state == 3);
}
WDM242 int WdmMdiEvent242(wdm_capture242 *p, int op, int id, int cmd, int inside, unsigned tick)
{
    if (op == 3)
        return WDM_CLOSE242;
    if (op == 2)
    {
        p->held = p->pressed = inside;
        return -1;
    }
    if (!inside)
        p->pressed = 0;
    if (op != 5)
        return -1;
    int fire = p->held && p->pressed;
    p->held = p->pressed = 0;
    if (!fire)
    {
        p->lastSystem = 0;
        return -1;
    }
    if (cmd == WDM_SYSTEM242 && p->lastSystem == id + 1 && tick - p->lastTime <= 50)
    {
        p->lastSystem = 0;
        return WDM_CLOSE242;
    }
    p->lastSystem = cmd == WDM_SYSTEM242 ? id + 1 : 0;
    p->lastTime = tick;
    return cmd;
}
#endif
#endif
