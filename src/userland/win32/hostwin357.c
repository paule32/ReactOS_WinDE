#include "hosted359.h"

/* A regular WndProc and declaratively created controls. The short adapter
 * translates the existing desktop panel protocol into USER32 messages. */
static REDE_HWND demo,edit;
static hosted359 host={.width=748,.height=522};
static uint16_t frame[800*600];

static REDE_LPARAM REDE_GDI_CALL procedure(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    switch(msg) {
    case REDE_WM_CREATE:
        if (!CreateWindowExA(0,"SysTabControl32","Controls",REDE_WS_CHILD|REDE_WS_VISIBLE,
                             20,16,128,24,h,1,0,0)) return -1;
        edit=CreateWindowExA(0,"EDIT","Type here",REDE_WS_CHILD|REDE_WS_VISIBLE,
                             20,52,240,26,h,2,0,0);
        if (!edit || !CreateWindowExA(0,"BUTTON","Checkbox",REDE_WS_CHILD|REDE_WS_VISIBLE|
                                     REDE_BS_AUTOCHECKBOX,20,87,135,22,h,3,0,0) ||
            !CreateWindowExA(0,"BUTTON","Reset text",REDE_WS_CHILD|REDE_WS_VISIBLE,
                             20,120,112,25,h,4,0,0)) return -1;
        REDE_HWND spin=CreateWindow("SpinEdit","4",REDE_WS_CHILD|REDE_WS_VISIBLE,
                                   20,162,100,0,h,5,0,0);
        REDE_HWND combo=CreateWindowExA(0,"COMBOBOX","",REDE_WS_CHILD|REDE_WS_VISIBLE,
                                      170,120,168,22,h,6,0,0);
        if (!spin || !combo) return -1;
        static const char *const options[]={"VGA","Cirrus","Bochs VBE","QXL","VMware SVGA",
            "VirtIO GPU","ATI VGA","Secondary VGA","Framebuffer","Software raster"};
        for (unsigned i=0;i<sizeof options/sizeof options[0];++i)
            if (SendMessageA(combo,REDE_CB_ADDSTRING,0,(REDE_LPARAM)(uintptr_t)options[i])<0)
                return -1;
        SendMessageA(combo,REDE_CB_SETCURSEL,0,0);
        SetFocus(edit);
        return 0;
    case REDE_WM_COMMAND:
        if ((a&65535u)==4) {
            SendMessageA(edit,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)"Type here");
            SetFocus(edit);
        }
        return 0;
    default:
        return DefWindowProcA(h,msg,a,b);
    }
}

uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version!=PANEL159_ABI || p->kind!=HOSTWIN357) return 1;
    mdi240 *view=(mdi240 *)p;
    if (p->op==7) {
        frame565_release(&host.expanded);
        if (demo) SendMessageA(demo,REDE_WM_CLOSE,0,0);
        return 0;
    }
    if (p->op==MDI_DOWN && p->a==UINT32_MAX && !p->b) {
        SendMessageA(demo,REDE_WM_CLOSE,0,0);
        host.captured=0;
    }
    if (!p->op) {
        REDE_WNDCLASSA wc={.procedure=procedure,.name="RedeWin32Demo"};
        if (!RegisterClassA(&wc)) return 1;
        demo=CreateWindowExA(0,wc.name,"Win32 Controls Demo",REDE_WS_VISIBLE,
                             0,0,(int)host.width-8,(int)host.height-28,0,0,0,0);
        if (!demo) return 1;
    } else if (p->op==1 && p->a && p->b) {
        if (!hosted_size359(&host,p->a,p->b)) return 1;
    } else if (p->op==MDI_KEY) {
        hosted_key359(&host,demo,p);
    } else if (IsWindow(demo) &&
               (p->op==MDI_DOWN || p->op==MDI_UP || p->op==MDI_MOVE || p->op==MDI_WHEEL)) {
        hosted_pointer359(&host,demo,p);
    }
    return hosted_present359(&host,demo,view,frame);
}
