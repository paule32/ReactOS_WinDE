/* USER32 owns the menu, its hit tests, keyboard routing and RGB565 paint.
 * The desktop composites only the rectangle returned by the menu host. */
#include "../user32/window357.h"

enum { POPUP_W379=272, POPUP_H379=140 };
static REDE_HWND menu_host379;
static REDE_HMENU active_menu379;
static unsigned menu_action379, menu_pane379, menu_blank379;
static int menu_x379, menu_y379;
static uint16_t menu_frame379[800*600], menu_tile379[POPUP_W379*POPUP_H379];

static REDE_LPARAM REDE_GDI_CALL menu_proc379(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    if (msg==REDE_WM_COMMAND) { menu_action379=(unsigned)a&65535u; return 0; }
    return DefWindowProcA(h,msg,a,b);
}

static int open_menu379(unsigned flags)
{
    if (!menu_host379) {
        REDE_WNDCLASSA wc={.name="RedeRegistryMenu",.procedure=menu_proc379};
        if (!RegisterClassA(&wc)) return 0;
        menu_host379=CreateWindow(wc.name,"",REDE_WS_VISIBLE,0,0,186,100,0,0,0,0);
        if (!menu_host379) return 0;
    }
    unsigned w=min(editor.width,800), h=min(editor.height,600);
    if (!RedeHostResize(menu_host379,(int)w-8,(int)h-50)) return 0;
    if (active_menu379) DestroyMenu(active_menu379);
    active_menu379=CreatePopupMenu();
    if (!active_menu379) return 0;
    unsigned mask=menu_pane379 ? flags>>2 : flags;
    int ok;
    if (menu_pane379) {
        REDE_HMENU types=CreatePopupMenu();
        if (!types) return 0;
        if (!AppendMenuA(active_menu379,REDE_MF_POPUP,types,"Neu")) {
            DestroyMenu(types);
            return 0;
        }
        ok=AppendMenuA(types,0,REG377_NEW_SZ,"REG_SZ") &&
           AppendMenuA(types,0,REG377_NEW_BINARY,"REG_BINARY") &&
           AppendMenuA(types,0,REG377_NEW_DWORD,"REG_DWORD");
    } else {
        ok=AppendMenuA(active_menu379,0,REG377_NEW_KEY,"Neuer Schl\xfc" "ssel ...");
    }
    return ok &&
           AppendMenuA(active_menu379,mask&1?0:REDE_MF_GRAYED,
                       menu_pane379?REG377_RENAME_VALUE:REG377_RENAME_KEY,"Umbenennen ...") &&
           AppendMenuA(active_menu379,mask&2?0:REDE_MF_GRAYED,
                       menu_pane379?REG377_DELETE_VALUE:REG377_DELETE_KEY,"L\xf6" "schen ...") &&
           RedeOpenPopupMenu(menu_host379,active_menu379,menu_x379,menu_y379);
}

static void popup_context379(unsigned pane,unsigned blank)
{
    menu_pane379=pane;
    menu_blank379=blank;
}

static void popup_open379(unsigned flags,unsigned point)
{
    menu_x379=(int16_t)point-4;
    menu_y379=(int16_t)(point>>16)-24;
    (void)open_menu379(menu_blank379?0:flags);
}

static unsigned popup_input379(unsigned command,unsigned argument)
{
    if (!menu_host379) return 0;
    menu_action379=0;
    if (command==REG379_DISMISS) {
        if (menu_host379) RedeHostInput(menu_host379,REDE_WM_CANCELMODE,0,0);
    } else if (command>=REG379_MOVE && command<=REG379_UP) {
        unsigned m=command==REG379_MOVE?REDE_WM_MOUSEMOVE:
                   command==REG379_DOWN?REDE_WM_LBUTTONDOWN:REDE_WM_LBUTTONUP;
        unsigned point=(unsigned)(uint16_t)((int16_t)argument-4) |
                       ((unsigned)(uint16_t)((int16_t)(argument>>16)-24)<<16);
        RedeHostInput(menu_host379,m,command==REG379_DOWN,point);
    } else if (command==REG379_KEY) {
        unsigned vk=argument==1?27:argument==0x1c?13:argument==0x48?38:argument==0x50?40:
                    argument==0x4b?37:argument==0x4d?39:0;
        if (vk) RedeHostInput(menu_host379,REDE_WM_KEYDOWN,vk,0);
    }
    return menu_action379;
}

static void popup_snapshot379(registry160_wire *w)
{
    w->popup.w=0;
    REDE_RECT r, dirty;
    unsigned stride=min(editor.width,800)-8;
    if (!menu_host379 || !RedeHostPopupRect(menu_host379,&r)) return;
    if (r.right-r.left>POPUP_W379 || r.bottom-r.top>POPUP_H379) return;
    if (!RedeHostUpdate565(menu_host379,menu_frame379,stride,600,&dirty)) return;
    unsigned width=(unsigned)(r.right-r.left), height=(unsigned)(r.bottom-r.top);
    for (unsigned y=0;y<height;++y)
        for (unsigned x=0;x<width;++x)
            menu_tile379[y*width+x]=menu_frame379[((unsigned)r.top+y)*stride+(unsigned)r.left+x];
    w->popup=(reg379_popup){(unsigned)r.left+4,(unsigned)r.top+24,width,height,
                           (uint32_t)(uintptr_t)menu_tile379};
}
