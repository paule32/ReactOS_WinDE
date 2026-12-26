#include "mdi240.h"
#include "../user32/window357.h"

/* A regular WndProc and declaratively created controls. The short adapter
 * translates the existing desktop panel protocol into USER32 messages. */
static REDE_HWND demo,edit;
static unsigned width=748,height=522,captured;
static uint16_t frame[800*600];
static uint8_t pressed_keys[256];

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

static unsigned vkey(unsigned code,unsigned ch)
{
    switch(code) {
    case 0x01: return 27;
    case 0x0e: return 8;
    case 0x0f: return 9;
    case 0x1c: case 0x9c: return 13;
    case 0x1d: case 0x9d: return 17;
    case 0x2a: case 0x36: return 16;
    case 0x38: case 0xb8: return 18;
    case 0x3e: return 115;
    case 0xc7: return 36;
    case 0xcf: return 35;
    case 0xd3: return 46;
    case 0x1e: if (!ch || ch==1) return 'A'; break;
    case 0x2d: if (!ch || ch==24) return 'X'; break;
    case 0x2e: if (!ch || ch==3) return 'C'; break;
    case 0x2f: if (!ch || ch==22) return 'V'; break;
    case 0xc8: return 38;
    case 0xcb: return 37;
    case 0xcd: return 39;
    case 0xd0: return 40;
    }
    if (ch>='a' && ch<='z') return ch-'a'+'A';
    if (ch>=32 && ch<=126) return ch;
    return 0;
}

static void key_event(const panel159_wire *p)
{
    unsigned scan=p->b&127u, flags=p->b>>8;
    unsigned index=scan|((flags&2u)?128u:0);
    uint32_t lp=1u|(scan<<16)|((flags&2u)<<23);
    if (flags&1u) {
        if (pressed_keys[index]) {
            RedeHostInput(demo,REDE_WM_KEYUP,pressed_keys[index],lp|0xc0000000u);
            pressed_keys[index]=0;
        }
    } else {
        unsigned vk=vkey(index,p->a);
        if (vk) {
            if (pressed_keys[index]) lp|=0x40000000u;
            pressed_keys[index]=(uint8_t)vk;
            RedeHostInput(demo,REDE_WM_KEYDOWN,vk,lp);
        }
        if (p->a) RedeHostInput(demo,REDE_WM_CHAR,p->a,lp);
    }
}

uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version!=PANEL159_ABI || p->kind!=HOSTWIN357) return 1;
    mdi240 *view=(mdi240 *)p;
    REDE_RECT changed={0};
    if (p->op==7) {
        if (demo) SendMessageA(demo,REDE_WM_CLOSE,0,0);
        return 0;
    }
    if (p->op==MDI_DOWN && p->a==UINT32_MAX && !p->b) {
        SendMessageA(demo,REDE_WM_CLOSE,0,0);
        captured=0;
    }
    if (!p->op) {
        REDE_WNDCLASSA wc={.procedure=procedure,.name="RedeWin32Demo"};
        if (!RegisterClassA(&wc)) return 1;
        demo=CreateWindowExA(0,wc.name,"Win32 Controls Demo",REDE_WS_VISIBLE,
                             0,0,(int)width-8,(int)height-28,0,0,0,0);
        if (!demo) return 1;
    } else if (p->op==1 && p->a && p->b) {
        if (p->a<64 || p->a>800 || p->b<48 || p->b>600) return 1;
        width=p->a; height=p->b;
    } else if (p->op==MDI_KEY) {
        key_event(p);
    } else if (IsWindow(demo) &&
               (p->op==MDI_DOWN || p->op==MDI_UP || p->op==MDI_MOVE || p->op==MDI_WHEEL)) {
        uint32_t message=p->op==MDI_DOWN?(p->b==UINT32_MAX?REDE_WM_RBUTTONDOWN:REDE_WM_LBUTTONDOWN):
            p->op==MDI_UP?REDE_WM_LBUTTONUP:p->op==MDI_WHEEL?REDE_WM_MOUSEWHEEL:REDE_WM_MOUSEMOVE;
        uint32_t point=p->op==MDI_WHEEL?p->b:p->a;
        if (p->op==MDI_UP && point==0x80008000u) message=REDE_WM_CANCELMODE;
        int32_t x=(int16_t)point-4, y=(int16_t)(point>>16)-24;
        if (p->op==MDI_DOWN && message==REDE_WM_LBUTTONDOWN) captured=1;
        if (p->op==MDI_UP) captured=0;
        uint32_t param=message==REDE_WM_MOUSEWHEEL?(uint32_t)(uint16_t)((int16_t)p->a*120)<<16:captured;
        RedeHostInput(demo,message,param,(REDE_LPARAM)((uint32_t)(uint16_t)y<<16|(uint16_t)x));
    }
    if (!IsWindow(demo)) {
        p->mode=1;
        p->available=p->selected=0;
        view->count=view->used=0;
        /* The desktop still expects a valid raster until it closes the slot. */
        p->adapter=(uint32_t)(uintptr_t)frame;
        return 0;
    }
    if (!RedeHostResize(demo,(int)width-8,(int)height-28) ||
        !RedeHostUpdate565(demo,frame+24*width+4,width,height-24,&changed)) return 1;
    p->adapter=(uint32_t)(uintptr_t)frame;
    p->automatic=0;
    p->mode=0;
    p->focus=captured;
    p->fields[0][0]=changed.right<=changed.left || changed.bottom<=changed.top;
    p->available=p->selected=0;
    if (!p->fields[0][0]) {
        p->available=(uint32_t)(changed.top+24)<<16|(uint32_t)(changed.left+4);
        p->selected=(uint32_t)(changed.bottom+24)<<16|(uint32_t)(changed.right+4);
    }
    view->run.action=0;
    view->items[0]=(draw240){4,24,(uint16_t)(width-8),(uint16_t)(height-28),0,3};
    view->count=1; view->used=0;
    return 0;
}
