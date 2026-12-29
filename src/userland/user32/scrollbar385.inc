/* Standard SCROLLBAR child control. The parent applies the scroll messages
 * through SetScrollInfo, so the control remains independent of the content. */
typedef struct {
    int length, cross, button, thumb, travel, start;
} scroll_geometry385;

static uint32_t scroll_span(const REDE_SCROLLINFO *s)
{
    return (uint32_t)s->nMax-(uint32_t)s->nMin;
}

static int32_t scroll_limit(const REDE_SCROLLINFO *s)
{
    uint32_t page=s->nPage?s->nPage-1:0;
    return (int32_t)((uint32_t)s->nMax-page);
}

static int32_t scroll_clamp(const REDE_SCROLLINFO *s,int32_t position)
{
    int32_t limit=scroll_limit(s);
    return position<s->nMin?s->nMin:position>limit?limit:position;
}

int32_t REDE_GDI_CALL SetScrollInfo(REDE_HWND h,int bar,const REDE_SCROLLINFO *next,int redraw)
{
    window *w=get(h);
    if (!w || w->control.type!=REDE_SCROLL || bar!=REDE_SB_CTL ||
        !next || next->cbSize!=sizeof *next) return 0;
    REDE_SCROLLINFO s=w->scroll;
    if (next->fMask&REDE_SIF_RANGE) {
        if (next->nMin>next->nMax) return s.nPos;
        s.nMin=next->nMin;
        s.nMax=next->nMax;
    }
    if (next->fMask&REDE_SIF_PAGE) s.nPage=next->nPage;
    uint32_t span=scroll_span(&s);
    if (span!=UINT32_MAX && s.nPage>span+1) s.nPage=span+1;
    s.nPos=scroll_clamp(&s,next->fMask&REDE_SIF_POS?next->nPos:s.nPos);
    s.nTrackPos=w->scroll_drag>=0?scroll_clamp(&s,s.nTrackPos):s.nPos;
    if (redraw && (s.nMin!=w->scroll.nMin || s.nMax!=w->scroll.nMax ||
                   s.nPage!=w->scroll.nPage || s.nPos!=w->scroll.nPos)) mark(bounds(w));
    w->scroll=s;
    return s.nPos;
}

int REDE_GDI_CALL GetScrollInfo(REDE_HWND h,int bar,REDE_SCROLLINFO *s)
{
    window *w=get(h);
    if (!w || w->control.type!=REDE_SCROLL || bar!=REDE_SB_CTL || !s || s->cbSize!=sizeof *s)
        return 0;
    if (s->fMask&REDE_SIF_RANGE) { s->nMin=w->scroll.nMin; s->nMax=w->scroll.nMax; }
    if (s->fMask&REDE_SIF_PAGE) s->nPage=w->scroll.nPage;
    if (s->fMask&REDE_SIF_POS) s->nPos=w->scroll.nPos;
    if (s->fMask&REDE_SIF_TRACKPOS) s->nTrackPos=w->scroll.nTrackPos;
    return 1;
}

/* Return floor(pixels * value / range) for a full 32-bit scroll range.
 * The product comparison avoids a 64-bit division runtime in PE32. */
static int scroll_pixels(uint32_t value,uint64_t range,int pixels)
{
    int lo=0, hi=pixels+1;
    uint64_t target=(uint64_t)value*(unsigned)pixels;
    while (hi-lo>1) {
        int mid=(lo+hi)/2;
        if ((uint64_t)(unsigned)mid*range<=target) lo=mid;
        else hi=mid;
    }
    return lo;
}

static scroll_geometry385 scroll_geometry(const window *w)
{
    int vertical=(w->style&REDE_SBS_VERT)!=0;
    int length=vertical?w->control.h:w->control.w, cross=vertical?w->control.w:w->control.h;
    int button=cross<length/2?cross:length/2;
    int track=length-2*button, thumb=track;
    uint32_t range=(uint32_t)scroll_limit(&w->scroll)-(uint32_t)w->scroll.nMin;
    if (range) {
        thumb=scroll_pixels(w->scroll.nPage,(uint64_t)scroll_span(&w->scroll)+1,track);
        if (thumb<8) thumb=track<8?track:8;
    }
    int travel=track-thumb;
    uint32_t pos=(uint32_t)w->scroll.nPos-(uint32_t)w->scroll.nMin;
    int start=button+(range?scroll_pixels(pos,range,travel):0);
    return (scroll_geometry385){length,cross,button,thumb,travel,start};
}

_Static_assert(sizeof(REDE_SCROLLINFO)==28,"SCROLLINFO ABI");

static void scroll_notify(REDE_HWND h,const window *w,unsigned reason,int32_t position)
{
    unsigned message=(w->style&REDE_SBS_VERT)?REDE_WM_VSCROLL:REDE_WM_HSCROLL;
    SendMessageA(w->parent,message,reason|((uint32_t)(uint16_t)position<<16),(REDE_LPARAM)h);
}

static int scroll_input(REDE_HWND h,window *w,unsigned msg,unsigned key,int32_t point)
{
    if (msg==REDE_WM_CANCELMODE) {
        if (w->scroll_press>=0) mark(bounds(w));
        w->scroll_drag=w->scroll_press=-1;
        w->scroll.nTrackPos=w->scroll.nPos;
        return 1;
    }
    if (w->style&REDE_WS_DISABLED) return 0;
    REDE_SCROLLINFO *s=&w->scroll;
    int vertical=(w->style&REDE_SBS_VERT)!=0;
    scroll_geometry385 g=scroll_geometry(w);
    int pixel=vertical?(int16_t)((uint32_t)point>>16):(int16_t)point;
    if (msg==REDE_WM_LBUTTONUP && w->scroll_press>=0) {
        int drag=w->scroll_drag>=0;
        w->scroll_press=w->scroll_drag=-1;
        mark(bounds(w));
        if (drag) scroll_notify(h,w,REDE_SB_THUMBPOSITION,s->nTrackPos);
        if (get(h)) scroll_notify(h,w,REDE_SB_ENDSCROLL,0);
        return 1;
    }
    if (s->nMin==scroll_limit(s)) return 0;
    if (msg==REDE_WM_MOUSEMOVE && w->scroll_drag>=0 && g.travel) {
        int p=pixel-w->scroll_drag-g.button;
        p=p<0?0:p>g.travel?g.travel:p;
        uint32_t range=(uint32_t)scroll_limit(s)-(uint32_t)s->nMin;
        unsigned travel=(unsigned)g.travel, offset=(unsigned)p;
        uint32_t delta=(range/travel)*offset+(range%travel*offset+travel/2)/travel;
        int32_t position=(int32_t)((uint32_t)s->nMin+delta);
        if (position!=s->nTrackPos) {
            s->nTrackPos=position;
            scroll_notify(h,w,REDE_SB_THUMBTRACK,position);
        }
        return 1;
    }
    if (msg==REDE_WM_KEYDOWN) {
        int back=vertical?38:37, next=vertical?40:39;
        int reason=(int)key==back?REDE_SB_LINEUP:(int)key==next?REDE_SB_LINEDOWN:
            key==33?REDE_SB_PAGEUP:key==34?REDE_SB_PAGEDOWN:
            key==36?REDE_SB_TOP:key==35?REDE_SB_BOTTOM:-1;
        if (reason<0) return 0;
        scroll_notify(h,w,(unsigned)reason,0);
        return 1;
    }
    if (msg!=REDE_WM_LBUTTONDOWN || pixel<0 || pixel>=g.length) return 0;
    int reason=pixel<g.button?REDE_SB_LINEUP:pixel>=g.length-g.button?REDE_SB_LINEDOWN:
        pixel<g.start?REDE_SB_PAGEUP:pixel>=g.start+g.thumb?REDE_SB_PAGEDOWN:REDE_SB_THUMBTRACK;
    w->scroll_press=reason;
    mark(bounds(w));
    if (reason==REDE_SB_THUMBTRACK) {
        w->scroll_drag=pixel-g.start;
        s->nTrackPos=s->nPos;
    } else scroll_notify(h,w,(unsigned)reason,0);
    return 1;
}

static void scroll_part(control_painter *p,const window *w,const scroll_geometry385 *g,
                        int start,int size,int pressed)
{
    if (size<=0) return;
    int vertical=(w->style&REDE_SBS_VERT)!=0;
    int x=w->control.x+(vertical?0:start), y=w->control.y+(vertical?start:0);
    int width=vertical?g->cross:size, height=vertical?size:g->cross;
    rede_fill(p,x,y,width,height,FACE);
    rede_edges(p,x,y,width,height,pressed,0);
}

static void paint_scroll(control_painter *p,const window *w)
{
    scroll_geometry385 g=scroll_geometry(w);
    int x=w->control.x,y=w->control.y, vertical=(w->style&REDE_SBS_VERT)!=0;
    int enabled=!(w->style&REDE_WS_DISABLED) && w->scroll.nMin!=scroll_limit(&w->scroll);
    int ink=enabled?INK:MUTED;
    rede_fill(p,x,y,w->control.w,w->control.h,SHADE);
    for (int end=0;end<2;++end) {
        int start=end?g.length-g.button:0;
        scroll_part(p,w,&g,start,g.button,enabled && w->scroll_press==end);
        if (g.button<9 || g.cross<9) continue;
        int along=start+g.button/2, across=g.cross/2;
        for (int i=0;i<4;++i) {
            int tip=along+(end?2-i:i-2);
            if (vertical) rede_fill(p,x+across-i,y+tip,2*i+1,1,ink);
            else rede_fill(p,x+tip,y+across-i,1,2*i+1,ink);
        }
    }
    if (enabled) scroll_part(p,w,&g,g.start,g.thumb,w->scroll_drag>=0);
}
