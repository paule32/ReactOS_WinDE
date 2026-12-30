/* Bridge the Paint document model to the USER32 child controls. */
enum { PAINT_HBAR=1, PAINT_VBAR, PAINT_STATUS, PAINT_SIZE, PAINT_TOOL, PAINT_MENU=100 };
static hosted359 paint_host385;
static REDE_HWND paint_bars385[2],paint_labels385[3];
static char paint_title385[96];
static struct {
    int ox,oy,zoom,tool,pen;
    unsigned fg,bg;
} paint_previous385;

static void artwork_damage385(int x,int y,int width,int height)
{
    if (!paint_window385 || width<=0 || height<=0) return;
    REDE_RECT r={x-4,y-24,x+width-4,y+height-24};
    InvalidateRect(paint_window385,&r,0);
}

static void view_damage385(void)
{
    artwork_damage385(CX,CY,vw,vh);
}

static void paint_scroll385(REDE_HWND control,unsigned request)
{
    int vertical=control==paint_bars385[1];
    if (!vertical && control!=paint_bars385[0]) return;
    REDE_SCROLLINFO info={.cbSize=sizeof info,.fMask=REDE_SIF_ALL};
    if (!GetScrollInfo(control,REDE_SB_CTL,&info)) return;
    int pos=info.nPos;
    switch (request) {
    case REDE_SB_LINEUP: pos-=24; break;
    case REDE_SB_LINEDOWN: pos+=24; break;
    case REDE_SB_PAGEUP: pos-=(int)info.nPage; break;
    case REDE_SB_PAGEDOWN: pos+=(int)info.nPage; break;
    case REDE_SB_THUMBTRACK: case REDE_SB_THUMBPOSITION: pos=info.nTrackPos; break;
    case REDE_SB_TOP: pos=info.nMin; break;
    case REDE_SB_BOTTOM: pos=info.nMax; break;
    default: return;
    }
    int *offset=vertical?&oy:&ox;
    *offset=limit(pos,0,high(0,(vertical?ih:iw)*zoom-(vertical?vh:vw)));
}

static REDE_LPARAM REDE_GDI_CALL paint_proc385(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    switch (msg) {
    case REDE_WM_PAINT: {
        REDE_PAINTSTRUCT ps;
        if (!BeginPaint(h,&ps)) return 0;
        artwork_clip385=(REDE_RECT){ps.rect.left+4,ps.rect.top+24,ps.rect.right+4,ps.rect.bottom+24};
        draw_artwork385();
        RedePaintPixels565(h,screen+24*W+4,W,H-24);
        EndPaint(h,&ps);
        return 0;
    }
    case REDE_WM_COMMAND: {
        unsigned command=(unsigned)a&65535u;
        if (command>=PAINT_MENU && command<PAINT_MENU+6*8) {
            unsigned index=command-PAINT_MENU, m=index/8, row=index%8;
            if (row<(unsigned)rowCount251((int)m)) action247((int)m,(int)row);
        }
        return 0;
    }
    case REDE_WM_HSCROLL: case REDE_WM_VSCROLL:
        paint_scroll385((REDE_HWND)b,(unsigned)a&65535u);
        return 0;
    case REDE_WM_CANCELMODE: hold=0; return 0;
    case REDE_WM_LBUTTONDOWN: case REDE_WM_LBUTTONUP: case REDE_WM_MOUSEMOVE:
    case REDE_WM_RBUTTONDOWN:
        if (W>=356 && H>=348)
            pointer247((int16_t)b+4,(int16_t)((uint32_t)b>>16)+24,
                msg==REDE_WM_MOUSEMOVE?MDI_MOVE:msg==REDE_WM_LBUTTONUP?MDI_UP:MDI_DOWN,
                msg==REDE_WM_RBUTTONDOWN);
        return 0;
    default: return DefWindowProcA(h,msg,a,b);
    }
}

static REDE_HMENU paint_menu385(void)
{
    REDE_HMENU bar=CreateMenu();
    if (!bar) return 0;
    for (unsigned m=0;m<sizeof heads/sizeof heads[0];++m) {
        REDE_HMENU popup=CreatePopupMenu();
        if (!popup || !AppendMenuA(bar,REDE_MF_POPUP,popup,heads[m])) {
            if (popup) DestroyMenu(popup);
            DestroyMenu(bar);
            return 0;
        }
        for (unsigned row=0;row<(unsigned)rowCount251((int)m);++row) {
            char label[48];
            const paintRow251 *entry=&rows[m][row];
            copy(label,sizeof label,entry->label);
            if (entry->key) {
                append(label,sizeof label,"\t");
                append(label,sizeof label,entry->key);
            }
            if (!AppendMenuA(popup,REDE_MF_STRING,PAINT_MENU+8*m+row,label)) {
                DestroyMenu(bar);
                return 0;
            }
        }
    }
    return bar;
}

static int paint_open385(void)
{
    const REDE_WNDCLASSA wc={.name="RedePaint",.procedure=paint_proc385};
    if (!RegisterClassA(&wc)) return 0;
    REDE_HMENU menu=paint_menu385();
    if (!menu) return 0;
    paint_window385=CreateWindowA(wc.name,"Paint",REDE_WS_VISIBLE,0,0,W-8,H-28,0,menu,0,0);
    if (!paint_window385) { DestroyMenu(menu); return 0; }
    for (unsigned i=0;i<2;++i) {
        paint_bars385[i]=CreateWindowA("SCROLLBAR","",REDE_WS_CHILD|(i?REDE_SBS_VERT:REDE_SBS_HORZ),
            0,0,19,19,paint_window385,PAINT_HBAR+i,0,0);
        if (!paint_bars385[i]) return 0;
    }
    for (unsigned i=0;i<3;++i) {
        paint_labels385[i]=CreateWindowA("STATIC","",REDE_WS_CHILD,
            0,0,16,16,paint_window385,PAINT_STATUS+i,0,0);
        if (!paint_labels385[i]) return 0;
    }
    return 1;
}

static void paint_child385(REDE_HWND child,int visible,int x,int y,int width,int height)
{
    if (visible && !RedeSetChildRect(child,x-4,y-24,width,height)) visible=0;
    ShowWindow(child,visible?REDE_SW_SHOW:REDE_SW_HIDE);
}

static void paint_controls385(void)
{
    int large=W>=356 && H>=348;
    if (paint_host385.width!=(unsigned)W || paint_host385.height!=(unsigned)H) {
        paint_host385.width=(unsigned)W; paint_host385.height=(unsigned)H;
        paint_child385(paint_bars385[0],large,CX,CY+vh,vw,19);
        paint_child385(paint_bars385[1],large,CX+vw,CY,19,vh);
        paint_child385(paint_labels385[0],W>=64 && H>=70,9,large?H-27:50,large?W-263:W-18,18);
        paint_child385(paint_labels385[1],large,W-247,H-27,124,18);
        paint_child385(paint_labels385[2],large,W-112,H-27,101,18);
    }
    if (!large) {
        SendMessageA(paint_labels385[0],REDE_WM_SETTEXT,0,(REDE_LPARAM)"Enlarge the Paint window to continue.");
        return;
    }
    for (unsigned i=0;i<2;++i) {
        const REDE_SCROLLINFO info={.cbSize=sizeof info,.fMask=REDE_SIF_RANGE|REDE_SIF_PAGE|REDE_SIF_POS,
            .nMax=(i?ih:iw)*zoom-1,.nPage=i?vh:vw,.nPos=i?oy:ox};
        SetScrollInfo(paint_bars385[i],REDE_SB_CTL,&info,1);
    }
    char info[40],number[12];
    digits(info,iw);
    append(info,sizeof info," x ");
    digits(number,ih);
    append(info,sizeof info,number);
    append(info,sizeof info,"    ");
    digits(number,zoom*100);
    append(info,sizeof info,number);
    append(info,sizeof info,"%");
    SendMessageA(paint_labels385[0],REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)message);
    SendMessageA(paint_labels385[1],REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)info);
    SendMessageA(paint_labels385[2],REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)tools247[tool]);
}

static uint32_t paint_present385(void)
{
    panel159_wire *p=&wire->panel;
    bounds();
    screen=frame565_pixels(&paint_host385.expanded,boot_screen247,W,H);
    if (!screen) return 1;
    if (!paint_window385 && !paint_open385()) return 1;
    if (!RedeHostResize(paint_window385,W-8,H-28)) return 1;
    paint_controls385();
    if ((dialog || picture_dialog364 || job250.phase) && paint_host385.captured) {
        RedeHostInput(paint_window385,REDE_WM_CANCELMODE,0,0);
        paint_host385.captured=0;
        hold=0;
    }
    if (paint_previous385.ox!=ox || paint_previous385.oy!=oy || paint_previous385.zoom!=zoom)
        view_damage385();
    if (paint_previous385.fg!=fg || paint_previous385.bg!=bg)
        artwork_damage385(9,H-78,43,43);
    int step=limit((H-144)/8,25,34);
    if (paint_previous385.tool!=tool) artwork_damage385(10,48,68,step*8);
    if (paint_previous385.pen!=pen) artwork_damage385(12,52+step*8,63,H-142-step*8);
    paint_previous385.ox=ox; paint_previous385.oy=oy; paint_previous385.zoom=zoom;
    paint_previous385.fg=fg; paint_previous385.bg=bg;
    paint_previous385.tool=tool; paint_previous385.pen=pen;

    char title[13];
    if (*path) short241(title,path);
    else copy(title,sizeof title,"untitled");
    copy(p->status,sizeof p->status,*cdTitle251?cdTitle251:title);
    append(p->status,sizeof p->status,dirty?" * - Paint":" - Paint");
    if (!equal(paint_title385,p->status)) {
        copy(paint_title385,sizeof paint_title385,p->status);
        if (p->op>1 && !p->mode) p->mode=4;
    }

    REDE_RECT changed;
    if (!RedeHostUpdate565(paint_window385,screen+24*W+4,W,H-24,&changed)) return 1;
    p->adapter=(uint32_t)(uintptr_t)screen;
    p->help=job250.phase?2u:(unsigned)RedeHostPopupActive(paint_window385);
    p->focus=job250.phase || dialog || picture_dialog364?0:hold || paint_host385.captured;
    p->available=p->selected=0;
    if (changed.left<changed.right && changed.top<changed.bottom) {
        p->available=(unsigned)(changed.left+4)|((unsigned)(changed.top+24)<<16);
        p->selected=(unsigned)(changed.right+4)|((unsigned)(changed.bottom+24)<<16);
    }
    wire->count=1; wire->used=0;
    wire->items[0]=(draw240){4,24,W-8,H-28,0,3};
    return 0;
}

static void paint_cancel385(void)
{
    RedeHostInput(paint_window385,REDE_WM_CANCELMODE,0,0);
    paint_host385.captured=0;
    hold=0;
}

static void paint_event385(panel159_wire *p)
{
    if (p->op==MDI_DOWN && p->a==UINT32_MAX) {
        paint_cancel385();
        dialog=after=0;
        file247(5);
    } else if (p->op==MDI_KEY) {
        unsigned scan=p->b&127u,c=p->a;
        int popup=RedeHostPopupActive(paint_window385);
        int shortcut=c==1 || c==3 || c==14 || c==15 || c==19 || c==22 || c==24 ||
                     c==25 || c==26 || scan==59 || scan==83;
        int released=(p->b&256u)!=0;
        if (!released && popup && shortcut) paint_cancel385();
        panel159_wire key=*p;
        REDE_HWND focus=RedeGetFocus();
        int horizontal=focus==paint_bars385[0], vertical=focus==paint_bars385[1];
        int arrow=scan==0x48 || scan==0x50 || scan==0x4b || scan==0x4d;
        int scroll_arrow=horizontal?(scan==0x4b || scan==0x4d):vertical?(scan==0x48 || scan==0x50):0;
        if ((popup || scroll_arrow) && arrow) key.b|=512u;
        hosted_key359(&paint_host385,paint_window385,&key);
        if (!released && (!popup || shortcut) && scan!=0x44 && !scroll_arrow) key247(c,scan);
    } else if (p->op==MDI_WHEEL) {
        if (!RedeHostPopupActive(paint_window385)) oy-=limit((int)p->a,-32,32)*36;
    } else if (p->op==MDI_UP && p->a==0x80008000u) {
        paint_cancel385();
    } else if (p->op>=MDI_DOWN && p->op<=MDI_UP) {
        hosted_pointer359(&paint_host385,paint_window385,p);
    }
}
