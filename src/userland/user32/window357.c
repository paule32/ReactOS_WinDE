#include "window357.h"
#include "paint358.h"
#include "../shell32/heap.h"

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(REDE_WNDCLASSA)==40 && sizeof(REDE_CREATESTRUCTA)==48,
               "PE32 window creation ABI");
_Static_assert(sizeof(REDE_MSG)==32 && sizeof(REDE_PAINTSTRUCT)==64,
               "PE32 window message ABI");
#endif

enum { WINDOW_COUNT=32, CLASS_COUNT=8, MESSAGE_COUNT=64, COMBO_ITEMS=32 };
enum { REDE_SPIN=REDE_TAB+1, REDE_COMBO };
typedef struct { char name[32]; REDE_WNDPROC procedure; } registered_class;
typedef struct {
    uint32_t generation,live,destroying,style,checked;
    REDE_HWND parent;
    REDE_WNDPROC procedure;
    REDE_CONTROL control;
    unsigned anchor,caret,font_height,font_flags,combo_count;
    int text_scroll,combo_selected,combo_first,spin_pressed;
    int32_t spin_min,spin_max;
    char choices[COMBO_ITEMS][64];
} window;
static registered_class classes[CLASS_COUNT];
static window windows[WINDOW_COUNT];
static REDE_HWND root,focus,capture;
static REDE_MSG queue[MESSAGE_COUNT];
static unsigned pending,painting;
static REDE_RECT dirty,paint_rect,present;
static REDE_HWND armed;
static uint16_t *front;
static unsigned front_stride;
static struct { GDIHANDLE dc,bitmap; uint32_t *pixels; int32_t width,height; } surface;

static int equal(const char *a,const char *b)
{
    for (;*a && *b;++a,++b) {
        char x=*a,y=*b;
        if (x>='a' && x<='z') x-='a'-'A';
        if (y>='a' && y<='z') y-='a'-'A';
        if (x!=y) return 0;
    }
    return *a==*b;
}

static unsigned copy(char *out,unsigned cap,const char *in)
{
    unsigned n=0;
    while (in && n+1<cap && in[n]) { out[n]=in[n]; ++n; }
    if(cap) out[n]=0;
    return n;
}

static window *get(REDE_HWND h)
{
    unsigned index=h&255u;
    if (!index || index>WINDOW_COUNT) return 0;
    window *w=&windows[index-1];
    return w->live && w->generation==(h>>8) ? w : 0;
}

static REDE_HWND handle(const window *w)
{
    return (w->generation<<8)|(unsigned)(w-windows+1);
}

static REDE_RECT bounds(const window *w)
{
    const REDE_CONTROL *c=&w->control;
    return (REDE_RECT){c->x,c->y,c->x+c->w,c->y+c->h};
}
static REDE_RECT client_rect(void) { return (REDE_RECT){0,0,surface.width,surface.height}; }
static int nonempty(REDE_RECT r) { return r.left<r.right && r.top<r.bottom; }
static int contains(REDE_RECT r,int x,int y)
{
    return x>=r.left && x<r.right && y>=r.top && y<r.bottom;
}
static REDE_RECT intersection(REDE_RECT a,REDE_RECT b)
{
    return (REDE_RECT){a.left>b.left?a.left:b.left,a.top>b.top?a.top:b.top,
        a.right<b.right?a.right:b.right,a.bottom<b.bottom?a.bottom:b.bottom};
}
static int overlaps(REDE_RECT a,REDE_RECT b) { return nonempty(intersection(a,b)); }
static void accumulate(REDE_RECT *r,REDE_RECT add)
{
    if (!nonempty(add)) return;
    if (!nonempty(*r)) { *r=add; return; }
    if (add.left<r->left) r->left=add.left;
    if (add.top<r->top) r->top=add.top;
    if (add.right>r->right) r->right=add.right;
    if (add.bottom>r->bottom) r->bottom=add.bottom;
}
static void mark(REDE_RECT r) { accumulate(&dirty,intersection(r,client_rect())); }

#include "menu358.inc"
#include "edit358.inc"
#include "combo358.inc"

static void disarm(void)
{
    window *w=get(armed);
    if (w) mark(bounds(w));
    armed=0;
}

static unsigned builtin(const char *name,uint32_t style)
{
    if (equal(name,"BUTTON"))
        return (style&15u)==REDE_BS_AUTOCHECKBOX || (style&15u)==2 ? REDE_CHECKBOX : REDE_BUTTON;
    if (equal(name,"EDIT")) return REDE_EDIT;
    if (equal(name,"SpinEdit")) return REDE_SPIN;
    if (equal(name,"COMBOBOX")) return REDE_COMBO;
    if (equal(name,"SysTabControl32")) return REDE_TAB;
    return 0;
}

uint16_t REDE_GDI_CALL RegisterClassA(const REDE_WNDCLASSA *wc)
{
    if (!wc || !wc->name || !wc->name[0] || !wc->procedure || wc->cls_extra || wc->wnd_extra) return 0;
    unsigned n=0;
    while (n<sizeof classes[0].name && wc->name[n]) ++n;
    if (n==sizeof classes[0].name || builtin(wc->name,0)) return 0;
    for (unsigned i=0;i<CLASS_COUNT;++i) {
        if (classes[i].procedure && equal(classes[i].name,wc->name)) return 0;
        if (!classes[i].procedure) {
            copy(classes[i].name,sizeof classes[i].name,wc->name);
            classes[i].procedure=wc->procedure;
            return (uint16_t)(i+1);
        }
    }
    return 0;
}

REDE_HWND REDE_GDI_CALL CreateWindowExA(uint32_t ex_style,const char *class_name,const char *title,
    uint32_t style,int32_t x,int32_t y,int32_t w,int32_t h,REDE_HWND parent,
    uintptr_t menu,uintptr_t instance,void *parameter)
{
    unsigned type=class_name ? builtin(class_name,style) : 0;
    int auto_height=type==REDE_EDIT || type==REDE_SPIN;
    if (!class_name || !class_name[0] || w<(type==REDE_SPIN || type==REDE_COMBO?22:8) ||
        (!auto_height && (h<9 || h>4096)) || w>4096 ||
        x < -4096 || y < -4096 || x>4096 || y>4096 ||
        (parent ? (parent!=root || !get(parent) || get(parent)->destroying ||
                   !(style&REDE_WS_CHILD) || !menu || menu>65535) :
                  (root || (style&REDE_WS_CHILD) ||
                   (menu && (!get_menu((REDE_HMENU)menu) ||
                             get_menu((REDE_HMENU)menu)->popup))))) return 0;
    REDE_WNDPROC procedure=DefWindowProcA;
    if (!parent) {
        if (type) return 0;
        procedure=0;
        for (unsigned i=0;i<CLASS_COUNT;++i)
            if (classes[i].procedure && equal(classes[i].name,class_name)) procedure=classes[i].procedure;
        if (!procedure) return 0;
    } else if (!type) return 0;
    for (unsigned i=0;i<WINDOW_COUNT;++i) {
        window *item=&windows[i];
        if (item->live) continue;
        uint32_t generation=(item->generation+1u)&0x00ffffffu;
        *item=(window){.generation=generation?generation:1,.live=1,.style=style,
            .combo_selected=-1,.spin_max=100};
        item->parent=parent; item->procedure=procedure;
        item->control.type=type;
        item->control.id=(uint32_t)menu;
        item->control.flags=0;
        item->control.x=x; item->control.y=y; item->control.w=w;
        item->control.h=auto_height?font_height(item)+2*EDIT_MARGIN:h;
        item->caret=item->anchor=copy(item->control.text,sizeof item->control.text,title);
        if (auto_height) reveal_caret(item);
        REDE_HWND hwnd=handle(item);
        if (!parent) {
            root=focus=hwnd;
            attached_menu=(REDE_HMENU)menu;
            REDE_CREATESTRUCTA args={parameter,instance,menu,parent,h,w,y,x,(int32_t)style,title,class_name,ex_style};
            if (procedure(hwnd,REDE_WM_CREATE,0,(REDE_LPARAM)(uintptr_t)&args)==-1) {
                DestroyWindow(hwnd);
                return 0;
            }
        }
        if (!get(hwnd)) return 0;
        if (parent) mark(bounds(item));
        return hwnd;
    }
    return 0;
}

static void drop_surface(void)
{
    if (surface.dc) DeleteDC(surface.dc);
    if (surface.bitmap) DeleteObject(surface.bitmap);
    surface.dc=surface.bitmap=0;
    surface.pixels=0;
    surface.width=surface.height=0;
    painting=0;
    front=0;
    dirty=present=(REDE_RECT){0};
}

int REDE_GDI_CALL DestroyWindow(REDE_HWND h)
{
    window *w=get(h);
    if (!w || w->destroying || (h==root && painting)) return 0;
    w->destroying=1;
    if (h==armed) disarm();
    if (h==combo_open || h==root) close_combo();
    if (h==popup.owner || h==root) dismiss_popup();
    if (h!=root) mark(bounds(w));
    for (unsigned i=0;i<WINDOW_COUNT;++i)
        if (windows[i].live && windows[i].parent==h) DestroyWindow(handle(&windows[i]));
    w->procedure(h,REDE_WM_DESTROY,0,0);
    w->live=w->destroying=0;
    if (h==capture) capture=0;
    if (h==focus) focus=root;
    if (h==root) {
        root=focus=capture=0;
        pending=0;
        if (attached_menu) {
            REDE_HMENU old=attached_menu;
            attached_menu=0;
            DestroyMenu(old);
        }
        custom_bar=0;
        shift_down=ctrl_down=alt_down=0;
        drop_surface();
    }
    return 1;
}

int REDE_GDI_CALL IsWindow(REDE_HWND h) { return get(h)!=0; }

int REDE_GDI_CALL GetClientRect(REDE_HWND h,REDE_RECT *r)
{
    window *w=get(h);
    if (!w || !r) return 0;
    *r=(REDE_RECT){0,0,w->control.w,w->control.h};
    return 1;
}

REDE_HWND REDE_GDI_CALL SetFocus(REDE_HWND h)
{
    window *w=get(h);
    if (!w || (w->style&REDE_WS_DISABLED)) return 0;
    REDE_HWND previous=focus;
    if (previous!=h) {
        window *prior=get(previous);
        if (prior && prior->parent) mark(bounds(prior));
        if (w->parent) mark(bounds(w));
        if (combo_open && combo_open!=h) close_combo();
        if (popup.id && popup.owner!=h) dismiss_popup();
        if (armed && armed!=h) disarm();
        focus=h;
        SendMessageA(previous,REDE_WM_KILLFOCUS,h,0);
        if (focus==h) SendMessageA(h,REDE_WM_SETFOCUS,previous,0);
    }
    return previous;
}

REDE_LPARAM REDE_GDI_CALL SendMessageA(REDE_HWND h,uint32_t m,REDE_WPARAM a,REDE_LPARAM b)
{
    window *w=get(h);
    return w ? w->procedure(h,m,a,b) : 0;
}

static void clicked(REDE_HWND h,window *w)
{
    if (w->control.type==REDE_CHECKBOX) w->checked^=1u;
    mark(bounds(w));
    SendMessageA(w->parent,REDE_WM_COMMAND,w->control.id,(REDE_LPARAM)h);
}

REDE_LPARAM REDE_GDI_CALL DefWindowProcA(REDE_HWND h,uint32_t m,REDE_WPARAM a,REDE_LPARAM b)
{
    window *w=get(h);
    if (!w) return 0;
    if (w->control.type==REDE_COMBO && ((m>=0x140 && m<=0x15f) || m==REDE_WM_KEYDOWN))
        return combo_message(h,w,m,a,b);
    if (is_edit(w) && !(w->style&REDE_WS_DISABLED)) {
        switch (m) {
        case REDE_WM_LBUTTONDOWN: case REDE_WM_LBUTTONUP: case REDE_WM_MOUSEMOVE:
        case REDE_WM_RBUTTONDOWN: case REDE_WM_RBUTTONUP: case REDE_WM_KEYDOWN: case REDE_WM_CHAR: case REDE_WM_CANCELMODE:
        case REDE_EM_GETSEL: case REDE_EM_SETSEL:
        case REDE_WM_CUT: case REDE_WM_COPY: case REDE_WM_PASTE: case REDE_WM_CLEAR:
            return edit_message(h,w,m,a,b);
        }
    }
    switch (m) {
    case REDE_WM_CLOSE: return DestroyWindow(h);
    case REDE_WM_PAINT: {
        REDE_PAINTSTRUCT ps;
        GDIHANDLE dc=BeginPaint(h,&ps);
        if (!dc) return 0;
        GDIHANDLE brush=CreateSolidBrush(GDI_RGB(210,214,220));
        GDIHANDLE previous=brush?SelectObject(dc,brush):0;
        (void)PatBlt(dc,ps.rect.left,ps.rect.top,ps.rect.right-ps.rect.left,
                     ps.rect.bottom-ps.rect.top,GDI_PATCOPY);
        if (previous) SelectObject(dc,previous);
        if (brush) DeleteObject(brush);
        (void)EndPaint(h,&ps);
        return 0;
    }
    case REDE_WM_SETTEXT:
        w->caret=w->anchor=copy(w->control.text,sizeof w->control.text,(const char *)(uintptr_t)b);
        if (is_edit(w)) reveal_caret(w);
        mark(w->parent?bounds(w):client_rect());
        return 1;
    case REDE_WM_GETTEXT:
    case REDE_WM_GETTEXTLENGTH: {
        const char *text=w->control.type==REDE_COMBO && w->combo_selected>=0
            ? w->choices[w->combo_selected] : w->control.text;
        if (m==REDE_WM_GETTEXTLENGTH) return text_length(text);
        if (!a || !b) return 0;
        return copy((char *)(uintptr_t)b,a>64?64:(unsigned)a,text);
    }
    case REDE_UDM_SETRANGE32:
        if (w->control.type==REDE_SPIN && (int32_t)a<=(int32_t)b) {
            w->spin_min=(int32_t)a;
            w->spin_max=(int32_t)b;
            int valid;
            set_spin(w,spin_value(w,&valid));
        }
        return 0;
    case REDE_UDM_SETPOS32:
    case REDE_UDM_GETPOS32:
        if (w->control.type==REDE_SPIN) {
            int valid;
            int32_t previous=spin_value(w,&valid);
            if (m==REDE_UDM_SETPOS32) set_spin(w,(int32_t)b);
            else if (b) *(int *)(uintptr_t)b=!valid;
            return previous;
        }
        return 0;
    case REDE_BM_GETCHECK: return w->control.type==REDE_CHECKBOX ? w->checked : 0;
    case REDE_BM_SETCHECK:
        if (w->control.type==REDE_CHECKBOX) { w->checked=a!=0; mark(bounds(w)); }
        return 0;
    case REDE_BM_CLICK:
        if ((w->control.type==REDE_BUTTON || w->control.type==REDE_CHECKBOX) &&
            !(w->style&REDE_WS_DISABLED)) clicked(h,w);
        return 0;
    case REDE_WM_CHAR:
        if (a==' ') DefWindowProcA(h,REDE_BM_CLICK,0,0);
        return 0;
    default: return 0;
    }
}

int REDE_GDI_CALL PostMessageA(REDE_HWND h,uint32_t m,REDE_WPARAM a,REDE_LPARAM b)
{
    if (!get(h) || pending==MESSAGE_COUNT) return 0;
    queue[pending++]=(REDE_MSG){.hwnd=h,.message=m,.wParam=a,.lParam=b};
    return 1;
}

static void remove_message(unsigned index)
{
    while(index+1<pending) { queue[index]=queue[index+1]; ++index; }
    --pending;
}

int REDE_GDI_CALL PeekMessageA(REDE_MSG *out,REDE_HWND h,uint32_t first,uint32_t last,uint32_t flags)
{
    if (!out || (h && !get(h)) || flags>REDE_PM_REMOVE) return 0;
    for (unsigned i=0;i<pending;) {
        if (!get(queue[i].hwnd)) { remove_message(i); continue; }
        if ((!h || queue[i].hwnd==h) &&
            ((!first && !last) || (queue[i].message>=first && queue[i].message<=last))) {
            *out=queue[i];
            if (flags) remove_message(i);
            return 1;
        }
        ++i;
    }
    if (root && surface.dc && nonempty(dirty) && !painting && (!h || h==root) &&
        ((!first && !last) || (REDE_WM_PAINT>=first && REDE_WM_PAINT<=last))) {
        *out=(REDE_MSG){.hwnd=root,.message=REDE_WM_PAINT};
        return 1;   /* BeginPaint validates the region, not PeekMessage. */
    }
    return 0;
}

REDE_LPARAM REDE_GDI_CALL DispatchMessageA(const REDE_MSG *m)
{
    return m ? SendMessageA(m->hwnd,m->message,m->wParam,m->lParam) : 0;
}

int REDE_GDI_CALL InvalidateRect(REDE_HWND h,const REDE_RECT *r,int erase)
{
    (void)erase;
    window *w=get(h);
    if (!w) return 0;
    REDE_RECT whole=w->parent?bounds(w):client_rect();
    if (!r) mark(whole);
    else {
        REDE_RECT local=intersection(*r,(REDE_RECT){0,0,whole.right-whole.left,whole.bottom-whole.top});
        if (nonempty(local)) mark((REDE_RECT){local.left+whole.left,local.top+whole.top,
            local.right+whole.left,local.bottom+whole.top});
    }
    return 1;
}

GDIHANDLE REDE_GDI_CALL BeginPaint(REDE_HWND h,REDE_PAINTSTRUCT *ps)
{
    if (!ps || !h || h!=root || !surface.dc || painting) return 0;
    paint_rect=dirty;
    *ps=(REDE_PAINTSTRUCT){.hdc=surface.dc,.erase=1,.rect=paint_rect};
    dirty=(REDE_RECT){0};
    painting=1;
    RedeSetClipRect(surface.dc,&paint_rect);
    return ps->hdc;
}

int REDE_GDI_CALL EndPaint(REDE_HWND h,const REDE_PAINTSTRUCT *ps)
{
    if (!ps || !painting || h!=root || ps->hdc!=surface.dc) return 0;
    control_painter p;
    if (rede_painter_open(&p,surface.dc)) {
        for (unsigned i=0;i<WINDOW_COUNT;++i) {
            window *w=&windows[i];
            if (!w->live || w->parent!=root || !(w->style&REDE_WS_VISIBLE) ||
                !overlaps(bounds(w),paint_rect)) continue;
            REDE_HWND child=handle(w);
            if (is_edit(w)) paint_edit(&p,w,child);
            else if (w->control.type==REDE_COMBO) paint_combo(&p,w,child);
            else {
                REDE_CONTROL c=w->control;
                c.flags=(w->checked?REDE_CONTROL_SELECTED:0) |
                    (w->style&REDE_WS_DISABLED?REDE_CONTROL_DISABLED:0) |
                    (armed==child?REDE_CONTROL_PRESSED:0);
                rede_draw_control(&p,&c);
            }
        }
        paint_combo_list(&p);
        paint_menus(&p);
    }
    int ok=rede_painter_close(&p);
    RedeSetClipRect(surface.dc,0);
    if (ok) accumulate(&present,paint_rect);
    else mark(paint_rect);
    painting=0;
    return ok;
}

int REDE_GDI_CALL RedeHostResize(REDE_HWND h,int32_t w,int32_t height)
{
    window *owner=get(h);
    if (!owner || h!=root || painting || w<1 || height<1 || w>800 || height>600) return 0;
    if (surface.dc && w==surface.width && height==surface.height) return 1;
    GDI_BITMAPINFOHEADER info={.size=sizeof info,.width=w,.height=-height,.planes=1,.bit_count=32};
    GDIHANDLE dc=CreateCompatibleDC(0);
    if (!dc) return 0;
    void *bits=0;
    GDIHANDLE bitmap=CreateDIBSection(dc,&info,GDI_DIB_RGB_COLORS,&bits,0,0);
    if (!bitmap || !SelectObject(dc,bitmap)) {
        if (bitmap) DeleteObject(bitmap);
        DeleteDC(dc);
        return 0;
    }
    dismiss_popup();
    close_combo();
    drop_surface();
    surface.dc=dc; surface.bitmap=bitmap; surface.pixels=bits;
    surface.width=w; surface.height=height;
    owner->control.w=w; owner->control.h=height;
    mark(client_rect());
    SendMessageA(h,REDE_WM_SIZE,0,(REDE_LPARAM)((uint32_t)height<<16|(uint32_t)w));
    return root==h;
}

static REDE_HWND mouse_target(int32_t x,int32_t y)
{
    if (!contains(client_rect(),x,y)) return root;
    for (unsigned i=WINDOW_COUNT;i>0;--i) {
        window *w=&windows[i-1];
        const REDE_CONTROL *c=&w->control;
        if (w->live && w->parent==root && (w->style&REDE_WS_VISIBLE) &&
            x>=c->x && x<c->x+c->w && y>=c->y && y<c->y+c->h)
            return w->style&REDE_WS_DISABLED ? root : handle(w);
    }
    return root;
}

int REDE_GDI_CALL RedeHostInput(REDE_HWND host,uint32_t m,REDE_WPARAM a,REDE_LPARAM b)
{
    if (!host || host!=root) return 0;
    if (m==REDE_WM_CANCELMODE) {
        SendMessageA(capture,m,0,0);
        capture=0;
        disarm();
        close_combo();
        dismiss_popup();
        shift_down=ctrl_down=alt_down=0;
        return 1;
    }
    if ((m>=REDE_WM_MOUSEMOVE && m<=REDE_WM_LBUTTONUP) ||
        m==REDE_WM_RBUTTONDOWN || m==REDE_WM_RBUTTONUP || m==REDE_WM_MOUSEWHEEL) {
        int32_t x=(int16_t)b,y=(int16_t)((uint32_t)b>>16);
        if (menu_input(m,x,y) || combo_input(m,x,y,(int16_t)(a>>16)/120)) return 1;
        REDE_HWND hovered=mouse_target(x,y), target=capture?capture:hovered;
        if (m==REDE_WM_MOUSEMOVE && armed!=hovered) disarm();
        if (m==REDE_WM_LBUTTONDOWN) {
            capture=target;
            SetFocus(target);
            window *w=get(target);
            if (w && (w->control.type==REDE_BUTTON || w->control.type==REDE_CHECKBOX ||
                w->control.type==REDE_TAB || w->control.type==REDE_COMBO)) {
                armed=target;
                mark(bounds(w));
            }
        } else if (m==REDE_WM_RBUTTONDOWN || m==REDE_WM_RBUTTONUP) SetFocus(target);
        window *w=get(target);
        if (!w) return 0;
        if (target!=root) {
            x-=w->control.x; y-=w->control.y;
            b=(REDE_LPARAM)((uint32_t)(uint16_t)y<<16|(uint16_t)x);
        }
        SendMessageA(target,m,a,b);
        if (m==REDE_WM_LBUTTONUP) {
            int invoke=armed && armed==hovered;
            capture=0;
            disarm();
            if (invoke && (w=get(hovered))) {
                if (w->control.type==REDE_TAB) {
                    for (unsigned i=0;i<WINDOW_COUNT;++i) {
                        window *tab=&windows[i];
                        if (tab->live && tab->parent==root && tab->control.type==REDE_TAB && tab->checked) {
                            tab->checked=0;
                            mark(bounds(tab));
                        }
                    }
                    w->checked=1;
                    clicked(hovered,w);
                } else if (w->control.type==REDE_COMBO) show_combo(hovered,w);
                else SendMessageA(hovered,REDE_BM_CLICK,0,0);
            }
        }
        return 1;
    }
    if (m==REDE_WM_KEYDOWN || m==REDE_WM_KEYUP || m==REDE_WM_CHAR) {
        if (m!=REDE_WM_CHAR) {
            if (a==16) shift_down=m==REDE_WM_KEYDOWN;
            if (a==17) ctrl_down=m==REDE_WM_KEYDOWN;
            if (a==18) alt_down=m==REDE_WM_KEYDOWN;
        }
        if (menu_key(m,(unsigned)a)) return 1;
        REDE_HWND target=get(focus)?focus:root;
        SendMessageA(target,m,a,b);
        return 1;
    }
    return 0;
}

static int paint_pending(REDE_HWND h,uint16_t *out,uint32_t stride,uint32_t rows)
{
    if (!h || h!=root || !out || stride<(uint32_t)surface.width || stride>800 ||
        rows<(uint32_t)surface.height || rows>600 || !surface.pixels || painting) return 0;
    REDE_MSG msg;
    for (unsigned i=0;i<MESSAGE_COUNT && PeekMessageA(&msg,0,0,0,REDE_PM_REMOVE);++i) {
        DispatchMessageA(&msg);
        if (root!=h || painting || !surface.pixels) return 0;
        if (msg.message==REDE_WM_PAINT && nonempty(dirty)) break;
    }
    return 1;
}

static void copy565(uint16_t *out,unsigned stride,REDE_RECT r)
{
    for (int32_t y=r.top;y<r.bottom;++y)
        for (int32_t x=r.left;x<r.right;++x) {
            uint32_t p=surface.pixels[(uint32_t)y*surface.width+x];
            out[(uint32_t)y*stride+x]=(uint16_t)(((p>>8)&0xf800u)|((p>>5)&0x07e0u)|((p>>3)&0x1fu));
        }
}

int REDE_GDI_CALL RedeHostPaint565(REDE_HWND h,uint16_t *out,uint32_t stride,uint32_t rows)
{
    if (!paint_pending(h,out,stride,rows)) return 0;
    copy565(out,stride,client_rect());
    return 1;
}

int REDE_GDI_CALL RedeHostUpdate565(REDE_HWND h,uint16_t *out,uint32_t stride,uint32_t rows,REDE_RECT *changed)
{
    if (!changed || !paint_pending(h,out,stride,rows)) return 0;
    *changed=(out!=front || front_stride!=stride)?client_rect():present;
    if (nonempty(*changed)) copy565(out,stride,*changed);
    front=out; front_stride=stride;
    present=(REDE_RECT){0};
    return 1;
}
