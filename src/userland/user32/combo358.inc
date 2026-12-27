enum { COMBO_ROWS=7, COMBO_ROW_H=REDE_UI_LINE_HEIGHT+1, COMBO_SCROLL_W=15 };
static REDE_HWND combo_open;
static int combo_hover=-1, combo_press=-1, combo_grab=-1;
static REDE_RECT combo_area;

static int combo_rows(const window *w)
{
    int n=(int)w->combo_count;
    return n<COMBO_ROWS?n:COMBO_ROWS;
}

static int combo_scroll_max(const window *w) { return (int)w->combo_count-combo_rows(w); }

static void close_combo(void)
{
    if (!combo_open) return;
    mark(combo_area);
    window *w=get(combo_open);
    if (w) mark(bounds(w));
    combo_open=0;
    combo_hover=combo_press=combo_grab=-1;
}

static int show_combo(REDE_HWND h,window *w)
{
    if (combo_open==h) return 1;
    if (!w->combo_count || !surface.dc || w->control.w>surface.width) return 0;
    REDE_RECT r=bounds(w);
    int height=2+combo_rows(w)*COMBO_ROW_H;
    if (height>surface.height) return 0;
    close_combo();
    dismiss_popup();
    if (r.left<0) r.left=0;
    if (r.left+w->control.w>surface.width) r.left=surface.width-w->control.w;
    r.right=r.left+w->control.w;
    int y=r.bottom;
    if (y+height>surface.height) y=r.top-height;
    if (y<0) y=surface.height-height;
    combo_area=(REDE_RECT){r.left,y,r.right,y+height};
    combo_open=h;
    combo_hover=-1;
    int first=w->combo_selected;
    int max=combo_scroll_max(w);
    w->combo_first=first<0?0:first>max?max:first;
    mark(combo_area);
    mark(bounds(w));
    return 1;
}

static void combo_scroll(window *w,int first)
{
    int max=combo_scroll_max(w);
    if (first<0) first=0;
    if (first>max) first=max;
    if (w->combo_first!=first) {
        w->combo_first=first;
        combo_hover=-1;
        mark(combo_area);
    }
}

static void select_combo(REDE_HWND h,window *w,int i,int notify)
{
    if (i<-1 || i>=(int)w->combo_count || w->combo_selected==i) return;
    w->combo_selected=i;
    mark(bounds(w));
    if (combo_open==h) {
        if (i>=0 && i<w->combo_first) combo_scroll(w,i);
        if (i>=w->combo_first+combo_rows(w)) combo_scroll(w,i-combo_rows(w)+1);
        mark(combo_area);
    }
    if (notify) SendMessageA(w->parent,REDE_WM_COMMAND,
        w->control.id|(1u<<16),(REDE_LPARAM)h); /* CBN_SELCHANGE */
}

static REDE_LPARAM combo_message(REDE_HWND h,window *w,unsigned m,REDE_WPARAM a,REDE_LPARAM b)
{
    switch (m) {
    case REDE_CB_ADDSTRING:
        if (!b || w->combo_count==COMBO_ITEMS) return -1;
        if (combo_open==h) close_combo();
        copy(w->choices[w->combo_count],sizeof w->choices[0],(const char *)(uintptr_t)b);
        return (int)w->combo_count++;
    case REDE_CB_GETCOUNT: return w->combo_count;
    case REDE_CB_GETCURSEL: return w->combo_selected;
    case REDE_CB_RESETCONTENT:
        if (combo_open==h) close_combo();
        w->combo_selected=-1; w->combo_count=0; w->combo_first=0;
        mark(bounds(w));
        return 0;
    case REDE_CB_SETCURSEL:
        if ((intptr_t)a==-1 || a<w->combo_count) select_combo(h,w,(int)a,0);
        else return -1;
        return w->combo_selected;
    case REDE_CB_SHOWDROPDOWN:
        if (a) return show_combo(h,w);
        if (combo_open==h) close_combo();
        return 1;
    case REDE_WM_KEYDOWN:
        if (a==115 || (a==40 && alt_down)) {
            if (combo_open==h) close_combo(); else show_combo(h,w);
            return 1;
        }
        if (a==27 && combo_open==h) { close_combo(); return 1; }
        if (a==13 && combo_open==h) {
            int row=combo_hover;
            close_combo();
            if (row>=0) select_combo(h,w,row,1);
            return 1;
        }
        if (a==38 || a==40) {
            int n=combo_open==h && combo_hover>=0 ? combo_hover : w->combo_selected;
            n+=a==38?-1:1;
            if (n<0) n=0;
            if (n>=(int)w->combo_count) n=(int)w->combo_count-1;
            if (n>=0 && combo_open==h) {
                if (n<w->combo_first) combo_scroll(w,n);
                if (n>=w->combo_first+combo_rows(w)) combo_scroll(w,n-combo_rows(w)+1);
                combo_hover=n;
                mark(combo_area);
            } else if (n>=0) select_combo(h,w,n,1);
            return 1;
        }
        break;
    }
    return 0;
}

static REDE_RECT combo_thumb(const window *w)
{
    REDE_RECT r=combo_area;
    int top=r.top+1+COMBO_SCROLL_W, bottom=r.bottom-1-COMBO_SCROLL_W;
    int length=bottom-top;
    int size=length*combo_rows(w)/(int)w->combo_count;
    if (size<12) size=12;
    int y=top+w->combo_first*(length-size)/combo_scroll_max(w);
    return (REDE_RECT){r.right-1-COMBO_SCROLL_W,y,r.right-1,y+size};
}

static int combo_input(unsigned msg,int x,int y,int wheel)
{
    window *w=get(combo_open);
    if (!w) return 0;
    REDE_RECT r=combo_area;
    int inside=contains(r,x,y);
    int scrollbar=combo_scroll_max(w)>0;
    int text_right=r.right-1-(scrollbar?COMBO_SCROLL_W:0);
    int row=-1;
    if (x>r.left && x<text_right && y>r.top && y<r.bottom-1)
        row=w->combo_first+(y-r.top-1)/COMBO_ROW_H;
    if (msg==REDE_WM_MOUSEWHEEL) {
        if (inside || contains(bounds(w),x,y)) combo_scroll(w,w->combo_first-wheel);
        return inside || contains(bounds(w),x,y);
    }
    if (msg==REDE_WM_MOUSEMOVE) {
        if (combo_grab>=0) {
            REDE_RECT thumb=combo_thumb(w);
            int start=r.top+1+COMBO_SCROLL_W;
            int travel=r.bottom-1-COMBO_SCROLL_W-start-(thumb.bottom-thumb.top);
            if (travel>0) combo_scroll(w,((y-combo_grab-start)*combo_scroll_max(w)+travel/2)/travel);
            return 1;
        }
        if (combo_hover!=row) { combo_hover=row; mark(combo_area); }
        return inside || combo_press>=0;
    }
    if (msg==REDE_WM_LBUTTONUP && combo_grab>=0) { combo_grab=-1; return 1; }
    if (msg==REDE_WM_LBUTTONDOWN) {
        if (row>=0) { combo_press=row; combo_hover=row; mark(combo_area); return 1; }
        if (scrollbar && inside && x>=text_right && x<r.right-1) {
            REDE_RECT t=combo_thumb(w);
            if (y<r.top+1+COMBO_SCROLL_W) combo_scroll(w,w->combo_first-1);
            else if (y>=r.bottom-1-COMBO_SCROLL_W) combo_scroll(w,w->combo_first+1);
            else if (y<t.top) combo_scroll(w,w->combo_first-COMBO_ROWS);
            else if (y>=t.bottom) combo_scroll(w,w->combo_first+COMBO_ROWS);
            else combo_grab=y-t.top;
            return 1;
        }
        if (!inside) {
            int same=contains(bounds(w),x,y);
            close_combo();
            return same;
        }
    }
    if (msg==REDE_WM_LBUTTONUP && combo_press>=0) {
        REDE_HWND h=combo_open;
        int commit=row==combo_press;
        combo_press=-1;
        if (commit) {
            close_combo();
            select_combo(h,w,row,1);
        }
        return 1;
    }
    return inside;
}

static void paint_combo(control_painter *p,window *w,REDE_HWND h)
{
    REDE_RECT r=bounds(w);
    int inner=r.right-COMBO_SCROLL_W;
    rede_fill(p,r.left,r.top,w->control.w,w->control.h,LIGHT);
    rede_edges(p,r.left,r.top,w->control.w,w->control.h,1,0);
    if (focus==h) rede_fill(p,r.left+1,r.top+1,inner-r.left-1,w->control.h-2,NAVY);
    const char *label=w->combo_selected>=0 ? w->choices[w->combo_selected] : w->control.text;
    rede_text(p,r.left+3,r.top+1,inner-2,w->control.h-2,label,focus==h?LIGHT:INK);
    rede_fill(p,inner,r.top,COMBO_SCROLL_W,w->control.h,FACE);
    rede_edges(p,inner,r.top,COMBO_SCROLL_W,w->control.h,combo_open==h,0);
    arrow_glyph(p,inner+COMBO_SCROLL_W/2,r.top+(w->control.h-4)/2,0,INK);
}

static void paint_combo_list(control_painter *p)
{
    window *w=get(combo_open);
    if (!w || !overlaps(combo_area,paint_rect)) return;
    REDE_RECT r=combo_area;
    int right=r.right-1, rows=combo_rows(w);
    int scrollbar=combo_scroll_max(w)>0;
    if (scrollbar) right-=COMBO_SCROLL_W;
    rede_fill(p,r.left,r.top,r.right-r.left,r.bottom-r.top,INK);
    rede_fill(p,r.left+1,r.top+1,right-r.left-1,r.bottom-r.top-2,LIGHT);
    for (int i=0;i<rows;++i) {
        int y=r.top+1+i*COMBO_ROW_H, index=w->combo_first+i;
        int selected=index==(combo_hover>=0?combo_hover:w->combo_selected);
        if (selected) rede_fill(p,r.left+1,y,right-r.left-1,COMBO_ROW_H,NAVY);
        rede_text(p,r.left+4,y,right-2,COMBO_ROW_H,w->choices[index],selected?LIGHT:INK);
    }
    if (!scrollbar) return;
    rede_fill(p,right,r.top+1,COMBO_SCROLL_W,r.bottom-r.top-2,FACE);
    const int tops[]={r.top+1,r.bottom-1-COMBO_SCROLL_W};
    for (int i=0;i<2;++i) {
        rede_edges(p,right,tops[i],COMBO_SCROLL_W,COMBO_SCROLL_W,0,0);
        arrow_glyph(p,right+COMBO_SCROLL_W/2,tops[i]+5,!i,INK);
    }
    REDE_RECT t=combo_thumb(w);
    rede_fill(p,t.left,t.top,COMBO_SCROLL_W,t.bottom-t.top,SHADE);
    rede_edges(p,t.left,t.top,COMBO_SCROLL_W,t.bottom-t.top,0,0);
}
