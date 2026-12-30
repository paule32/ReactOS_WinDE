#ifndef REDE_HOSTED359_H
#define REDE_HOSTED359_H
#include "mdi240.h"
#include "frame565.h"
#include "../user32/window357.h"

/* Convert desktop coordinates once. The front buffer uses the window's
 * stride so the compositor can copy its dirty rectangles directly. */
typedef struct {
    unsigned width,height,captured;
    uint8_t pressed_keys[256];
    frame565 expanded;
} hosted359;

static unsigned hosted_key_code359(unsigned code,unsigned ch)
{
    switch(code) {
    case 0x01: return 27;
    case 0x0e: return 8;
    case 0x0f: return 9;
    case 0x1c: case 0x9c: return 13;
    case 0x1d: case 0x9d: return 17;
    case 0x2a: case 0x36: return 16;
    case 0x38: case 0xb8: return 18;
    case 0x3b: return 112;
    case 0x44: return 121;
    case 0x3e: return 115;
    case 0xc7: return 36;
    case 0xcf: return 35;
    case 0xd2: return 45;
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

static void hosted_key359(hosted359 *host,REDE_HWND hwnd,const panel159_wire *p)
{
    unsigned scan=p->b&127u, flags=p->b>>8;
    unsigned index=scan|((flags&2u)?128u:0);
    uint32_t lp=1u|(scan<<16)|((flags&2u)<<23);
    if (flags&1u) {
        if (host->pressed_keys[index]) {
            RedeHostInput(hwnd,REDE_WM_KEYUP,host->pressed_keys[index],lp|0xc0000000u);
            host->pressed_keys[index]=0;
        }
    } else {
        unsigned vk=hosted_key_code359(index,p->a);
        if (vk) {
            if (host->pressed_keys[index]) lp|=0x40000000u;
            host->pressed_keys[index]=(uint8_t)vk;
            RedeHostInput(hwnd,REDE_WM_KEYDOWN,vk,lp);
        }
        if (p->a) RedeHostInput(hwnd,REDE_WM_CHAR,p->a,lp);
    }
}

static void hosted_pointer359(hosted359 *host,REDE_HWND hwnd,const panel159_wire *p)
{
    uint32_t message=p->op==MDI_DOWN?(p->b==UINT32_MAX?REDE_WM_RBUTTONDOWN:REDE_WM_LBUTTONDOWN):
        p->op==MDI_UP?REDE_WM_LBUTTONUP:p->op==MDI_WHEEL?REDE_WM_MOUSEWHEEL:REDE_WM_MOUSEMOVE;
    uint32_t point=p->op==MDI_WHEEL?p->b:p->a;
    if (p->op==MDI_UP && point==0x80008000u) message=REDE_WM_CANCELMODE;
    int32_t x=(int16_t)point-4, y=(int16_t)(point>>16)-24;
    if (message==REDE_WM_LBUTTONDOWN) RedeHostPointerTime(hwnd,p->b);
    if (p->op==MDI_DOWN && message==REDE_WM_LBUTTONDOWN) host->captured=1;
    if (p->op==MDI_UP) host->captured=0;
    uint32_t param=message==REDE_WM_MOUSEWHEEL?(uint32_t)(uint16_t)((int16_t)p->a*120)<<16:host->captured;
    RedeHostInput(hwnd,message,param,(REDE_LPARAM)((uint32_t)(uint16_t)y<<16|(uint16_t)x));
}

static inline int hosted_size359(hosted359 *host,unsigned width,unsigned height)
{
    if (width<64 || width>REDE_DESKTOP_WIDTH || height<48 || height>REDE_DESKTOP_HEIGHT) return 0;
    host->width=width;
    host->height=height;
    return 1;
}

static inline uint32_t hosted_present359(hosted359 *host,REDE_HWND hwnd,mdi240 *view,uint16_t *frame)
{
    panel159_wire *p=&view->panel;
    REDE_RECT changed={0};
    if (!IsWindow(hwnd)) {
        frame565_release(&host->expanded);
        p->mode=1;
        p->focus=p->help=0;
        view->run.action=0;
        p->available=p->selected=0;
        view->count=view->used=0;
        /* The desktop still expects a valid raster until it closes the slot. */
        p->adapter=(uint32_t)(uintptr_t)frame;
        return 0;
    }
    frame=frame565_pixels(&host->expanded,frame,host->width,host->height);
    if (!frame || !RedeHostResize(hwnd,(int)host->width-8,(int)host->height-28) ||
        !RedeHostUpdate565(hwnd,frame+24*host->width+4,host->width,host->height-24,&changed)) return 1;
    p->adapter=(uint32_t)(uintptr_t)frame;
    p->automatic=0;
    p->mode=0;
    p->focus=host->captured;
    p->fields[0][0]=changed.right<=changed.left || changed.bottom<=changed.top;
    p->available=p->selected=0;
    if (!p->fields[0][0]) {
        p->available=(uint32_t)(changed.top+24)<<16|(uint32_t)(changed.left+4);
        p->selected=(uint32_t)(changed.bottom+24)<<16|(uint32_t)(changed.right+4);
    }
    view->run.action=0;
    view->items[0]=(draw240){4,24,(uint16_t)(host->width-8),(uint16_t)(host->height-28),0,3};
    view->count=1; view->used=0;
    return 0;
}
#endif
