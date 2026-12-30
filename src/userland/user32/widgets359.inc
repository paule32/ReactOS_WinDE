/* Standard tab headers, list boxes and horizontal trackbars share the
 * hosted control lifecycle, focus, clipping and dirty-region painter. */
enum { LIST_ROW=16, TRACK_MARGIN=7 };

static int tab_height(const window *w)
{
    return (w->style&REDE_TCS_PANE) && w->control.h>25 ? 25 : w->control.h;
}

static int list_visible362(const window *w)
{
    int rows=(w->control.h-2)/LIST_ROW;
    return rows>0?rows:1;
}

static int list_scrollbar362(const window *w)
{
    return w->list_text && w->control.w>=28 && w->control.h>=42 &&
           (int)w->combo_count>list_visible362(w);
}

static int list_thumb362(const window *w,int *height)
{
    int visible=list_visible362(w), track=w->control.h-28;
    *height=track*visible/(int)w->combo_count;
    if (*height<10) *height=10;
    return 14+(track-*height)*w->combo_first/((int)w->combo_count-visible);
}

int REDE_GDI_CALL RedeSetListModelA(REDE_HWND h,unsigned count,REDE_LISTTEXTA text,void *ctx)
{
    window *w=get(h);
    if (!w || w->control.type!=REDE_LIST || count>65535 || (count && !text)) return 0;
    w->list_text=text; w->list_ctx=ctx;
    w->combo_count=count; w->combo_first=0; w->combo_selected=-1; w->list_drag=-1;
    mark(bounds(w));
    return 1;
}

static void rede_folder_icon362(control_painter *p,int x,int y,int add)
{
    rede_fill(p,x+1,y+1,6,3,INK);
    rede_fill(p,x,y+3,14,9,INK);
    rede_fill(p,x+2,y+2,4,2,YELLOW);
    rede_fill(p,x+1,y+4,12,7,YELLOW);
    if (add) {
        rede_fill(p,x+7,y+6,5,1,INK);
        rede_fill(p,x+9,y+4,1,5,INK);
    }
}

static void file_icon362(control_painter *p,int x,int y)
{
    rede_fill(p,x+2,y,9,13,INK);
    rede_fill(p,x+3,y+1,7,11,LIGHT);
    rede_fill(p,x+8,y,3,3,FACE);
    rede_fill(p,x+4,y+6,5,1,SHADE);
    rede_fill(p,x+4,y+8,5,1,SHADE);
}

static int item_at(const window *w,int x,int y)
{
    if (w->control.type==REDE_TABS || w->control.type==REDE_TAB) {
        if (x<0 || x>=w->control.w || y<0 || y>=tab_height(w) || !w->combo_count) return -1;
        int n=(int)w->combo_count, index=(x*n)/w->control.w;
        /* Match the exclusive cell boundaries used by the painter. */
        if (index+1<n && x>=(index+1)*w->control.w/n) ++index;
        return index;
    }
    int right=w->control.w-1-(list_scrollbar362(w)?14:0);
    if (x<1 || x>=right || y<1 || y>=1+list_visible362(w)*LIST_ROW || y>=w->control.h-1) return -1;
    int i=w->combo_first+(y-1)/LIST_ROW;
    return i<(int)w->combo_count ? i : -1;
}

static void select_item359(REDE_HWND h,window *w,int index,int notify)
{
    if (index<-1 || index>=(int)w->combo_count || index==w->combo_selected) return;
    w->combo_selected=index;
    if (w->control.type==REDE_LIST && index>=0) {
        int visible=list_visible362(w);
        if (w->combo_first>index) w->combo_first=index;
        if (index>=w->combo_first+visible) w->combo_first=index-visible+1;
    }
    mark(bounds(w));
    if (notify) SendMessageA(w->parent,REDE_WM_COMMAND,w->control.id|(1u<<16),(REDE_LPARAM)h);
}

static void track_position359(REDE_HWND h,window *w,int pos,int notify)
{
    if (pos<0) pos=0;
    if (pos>w->track_max) pos=w->track_max;
    if (pos==w->track_pos) return;
    w->track_pos=pos;
    mark(bounds(w));
    if (notify) SendMessageA(w->parent,REDE_WM_HSCROLL,
        (unsigned)pos<<16|5u,(REDE_LPARAM)h);
}

static REDE_LPARAM widget_message359(REDE_HWND h,window *w,unsigned m,REDE_WPARAM a,REDE_LPARAM b)
{
    unsigned type=w->control.type;
    int active=!(w->style&REDE_WS_DISABLED);
    if (type==REDE_TRACK) {
        int pos=w->track_pos;
        switch (m) {
        case REDE_TBM_SETRANGEMAX:
            if (b>=0 && b<=32767) {
                w->track_max=(int)b;
                track_position359(h,w,pos,0);
                mark(bounds(w));
            }
            return 0;
        case REDE_TBM_GETPOS: return pos;
        case REDE_TBM_SETPOS:
            track_position359(h,w,(int32_t)b,0);
            return 0;
        case REDE_WM_KEYDOWN:
            if (!active) return 0;
            if (a==36) pos=0;
            else if (a==35) pos=w->track_max;
            else if (a==37 || a==40) --pos;
            else if (a==39 || a==38) ++pos;
            else return 0;
            break;
        case REDE_WM_MOUSEWHEEL:
            if (!active) return 0;
            pos+=(int16_t)(a>>16)/120;
            break;
        case REDE_WM_LBUTTONDOWN: case REDE_WM_MOUSEMOVE: case REDE_WM_LBUTTONUP: {
            if (!active || capture!=h) return 0;
            int x=(int16_t)b-TRACK_MARGIN, width=w->control.w-2*TRACK_MARGIN-1;
            if (x<0) x=0;
            if (x>width) x=width;
            pos=(x*w->track_max+width/2)/width;
            break;
        }
        default: return 0;
        }
        track_position359(h,w,pos,1);
        return 1;
    }
    int index=w->combo_selected;
    switch (m) {
    case REDE_TCM_INSERTITEMA: case REDE_LB_ADDSTRING: {
        const char *text=(const char *)(uintptr_t)b;
        unsigned position=w->combo_count;
        if (m==REDE_TCM_INSERTITEMA) {
            const REDE_TCITEMA *item=(const REDE_TCITEMA *)(uintptr_t)b;
            if (type==REDE_LIST || !item || !(item->mask&REDE_TCIF_TEXT)) return -1;
            position=a<position?(unsigned)a:position;
            text=item->text;
        } else if (type!=REDE_LIST || w->list_text) return -1;
        if (!text || w->combo_count==COMBO_ITEMS ||
            (type!=REDE_LIST && w->combo_count>=(unsigned)(w->control.w/12))) return -1;
        for (unsigned i=w->combo_count;i>position;--i)
            copy(w->choices[i],sizeof w->choices[i],w->choices[i-1]);
        copy(w->choices[position],sizeof w->choices[position],text);
        ++w->combo_count;
        if (index>=(int)position) ++w->combo_selected;
        if (type!=REDE_LIST && index<0) w->combo_selected=0;
        mark(bounds(w));
        return position;
    }
    case REDE_LB_RESETCONTENT:
        if (type!=REDE_LIST) return -1;
        w->combo_count=0; w->combo_selected=-1; w->combo_first=0;
        w->list_text=0; w->list_ctx=0;
        mark(bounds(w));
        return 0;
    case REDE_TCM_GETCURSEL: case REDE_LB_GETCURSEL: return index;
    case REDE_TCM_SETCURSEL: case REDE_LB_SETCURSEL:
        if ((intptr_t)a < -1 || ((intptr_t)a!=-1 && a>=w->combo_count)) return -1;
        select_item359(h,w,(int)a,0);
        return m==REDE_TCM_SETCURSEL?index:(int)a;
    case REDE_WM_KEYDOWN:
        if (!active || !w->combo_count) return 0;
        if (a==36) index=0;
        else if (a==35) index=(int)w->combo_count-1;
        else if (a==(type==REDE_LIST?38u:37u)) {
            if (index<=0) return 1;
            --index;
        } else if (a==(type==REDE_LIST?40u:39u)) {
            if (index+1>=(int)w->combo_count) return 1;
            ++index;
        } else return 0;
        select_item359(h,w,index,1);
        return 1;
    case REDE_WM_LBUTTONUP: case REDE_WM_CANCELMODE:
        if (type==REDE_LIST) w->list_drag=-1;
        break;
    case REDE_WM_LBUTTONDOWN: case REDE_WM_MOUSEMOVE: case REDE_WM_MOUSEWHEEL: {
        if (!active || type!=REDE_LIST || !w->combo_count) return 0;
        int visible=list_visible362(w), max=(int)w->combo_count-visible, first=w->combo_first;
        int y=(int16_t)((uint32_t)b>>16);
        if (m==REDE_WM_MOUSEWHEEL) first-=(int16_t)(a>>16)/120;
        else {
            if (!list_scrollbar362(w)) return 0;
            int thumb, top=list_thumb362(w,&thumb);
            if (m==REDE_WM_MOUSEMOVE) {
                if (w->list_drag<0 || h!=capture) return 0;
                int travel=w->control.h-28-thumb;
                first=(y-14-w->list_drag)*max/travel;
            } else {
                if ((int16_t)b<w->control.w-15) return 0;
                if (y<14) --first;
                else if (y>=w->control.h-14) ++first;
                else if (y<top) first-=visible;
                else if (y>=top+thumb) first+=visible;
                else w->list_drag=y-top;
            }
        }
        if (first>max) first=max;
        if (first<0) first=0;
        if (first!=w->combo_first) { w->combo_first=first; mark(bounds(w)); }
        return 1;
    }
    }
    return 0;
}

static void paint_widget359(control_painter *p,const window *w,REDE_HWND h)
{
    const REDE_CONTROL *c=&w->control;
    int x=c->x,y=c->y,width=c->w,height=c->h;
    int disabled=(w->style&REDE_WS_DISABLED)!=0;
    unsigned ink=disabled?MUTED:INK;
    switch (c->type) {
    case REDE_LABEL:
        if (w->style&REDE_SS_SUNKEN) {
            rede_fill(p,x,y,width,height,LIGHT);
            rede_edges(p,x,y,width,height,1,0);
        }
        if (w->style&REDE_SS_CENTER) {
            int left=(width-rede_text_width(c->text))/2;
            if (left>2) { x+=left-2; width-=left-2; }
        }
        rede_text(p,x+2,y+1,x+width-2,height-2,c->text,ink);
        break;
    case REDE_GROUP: {
        int caption=rede_text_width(c->text)+12;
        if (caption>width-1) caption=width-1;
        int line=height<REDE_UI_LINE_HEIGHT ? height : REDE_UI_LINE_HEIGHT;
        int top=line/2;
        rede_edges(p,x,y+top,width,height-top,1,0);
        if (c->text[0]) {
            rede_fill(p,x+6,y,caption-6,line,FACE);
            rede_text(p,x+8,y,x+width-2,line,c->text,ink);
        }
        break;
    }
    case REDE_TRACK: {
        int travel=width-2*TRACK_MARGIN-1;
        int center=y+height/2;
        rede_fill(p,x+TRACK_MARGIN,center-2,travel+1,4,FACE);
        rede_edges(p,x+TRACK_MARGIN,center-2,travel+1,4,1,0);
        if (w->track_max>0 && w->track_max<=16)
            for (int i=0;i<=w->track_max;++i)
                rede_fill(p,x+TRACK_MARGIN+i*travel/w->track_max,center+6,1,3,SHADE);
        int thumb=x+TRACK_MARGIN+(w->track_max?travel*w->track_pos/w->track_max:0);
        rede_fill(p,thumb-4,center-7,9,14,FACE);
        rede_edges(p,thumb-4,center-7,9,14,capture==h,0);
        if (focus==h) rede_fill(p,thumb-1,center-2,3,4,NAVY);
        break;
    }
    case REDE_LIST:
        rede_fill(p,x,y,width,height,LIGHT);
        rede_edges(p,x,y,width,height,1,0);
        int scroll=list_scrollbar362(w), edge=x+width-1-(scroll?14:0);
        for (int row=0, i=w->combo_first;i<(int)w->combo_count;++i,++row) {
            int top=y+1+row*LIST_ROW;
            if (top+LIST_ROW>=y+height) break;
            if (top>=paint_rect.bottom || top+LIST_ROW<=paint_rect.top) continue;
            int selected=i==w->combo_selected, inset=5;
            if (selected) rede_fill(p,x+1,top,edge-x-1,LIST_ROW,disabled?MUTED:NAVY);
            if (w->style&REDE_LBS_FOLDERICON) { rede_folder_icon362(p,x+3,top+2,0); inset=21; }
            if (w->style&REDE_LBS_FILEICON) { file_icon362(p,x+3,top+1); inset=21; }
            char text[64]={0};
            if (w->list_text) {
                w->list_text(w->list_ctx,(unsigned)i,text);
                text[sizeof text-1]=0;
            } else copy(text,sizeof text,w->choices[i]);
            rede_text(p,x+inset,top,edge-2,LIST_ROW,text,selected?LIGHT:ink);
        }
        if (scroll) {
            int thumb;
            int top=y+list_thumb362(w,&thumb);
            rede_fill(p,edge,y+1,14,height-2,FACE);
            rede_edges(p,edge,y+1,14,13,0,0);
            rede_edges(p,edge,y+height-14,14,13,0,0);
            arrow_glyph(p,edge+7,y+5,1,INK);
            arrow_glyph(p,edge+7,y+height-10,0,INK);
            rede_fill(p,edge,top,14,thumb,LIGHT);
            rede_edges(p,edge,top,14,thumb,0,0);
        }
        break;
    default:
        /* Selected header covers the lower edge so it joins the page. */
        if (tab_height(w)<height) {
            int header=tab_height(w);
            rede_edges(p,x,y+header-1,width,height-header+1,0,0);
            height=header;
        }
        rede_fill(p,x,y,width,height-1,FACE);
        for (unsigned i=0;i<w->combo_count;++i) {
            int left=x+(int)i*width/(int)w->combo_count;
            int right=x+(int)(i+1)*width/(int)w->combo_count;
            int selected=(int)i==w->combo_selected;
            int top=y+(selected?0:3);
            rede_fill(p,left,top,right-left,height+y-top,FACE);
            rede_edges(p,left,top,right-left,height+y-top,0,selected);
            int tx=left+(right-left-rede_text_width(w->choices[i]))/2;
            if (tx<left+3) tx=left+3;
            rede_text(p,tx,top+1,right-2,height+y-top-2,w->choices[i],ink);
        }
        break;
    }
}
