/* Standard report-style ListView and a virtual TreeView. The owner
 * supplies visible rows and responds to notifications. Painting, capture,
 * scrollbar geometry, double-clicks and resizing live in USER32. */
struct report_view {
    REDE_VIEWPORT view;
    REDE_VIEWROWA rows[REDE_VIEW_ROWS];
    char headings[REDE_VIEW_COLUMNS][32];
    unsigned click_time, click_row, drag;
    int click_x, click_y, grip;
};
static report_view *report_get382(window *w)
{
    if (!w->report) {
        w->report=VirtualAlloc(0,sizeof *w->report,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if (w->report) w->report->click_row=UINT32_MAX;
    }
    return w->report;
}

static int report_top382(const window *w)
{
    return w->control.type==REDE_TREE ? 2 : 2+REDE_VIEW_HEADER;
}

static REDE_RECT report_row382(const window *w,unsigned row)
{
    REDE_RECT r=bounds(w);
    r.top+=report_top382(w)+(int)row*REDE_VIEW_LINE;
    r.bottom=r.top+REDE_VIEW_LINE;
    r.left+=2;
    r.right-=2+REDE_VIEW_BAR;
    return r;
}

int REDE_GDI_CALL RedeSetReportViewA(REDE_HWND h,const REDE_VIEWPORT *view,
                                  const REDE_VIEWROWA *rows,const char *const *heading)
{
    window *w=get(h);
    if (!w || (w->control.type!=REDE_TREE && w->control.type!=REDE_REPORT) || !view ||
        view->count>REDE_VIEW_ROWS || (view->count && !rows) ||
        view->columns<1 || view->columns>REDE_VIEW_COLUMNS ||
        view->range>32767 || view->top>view->range ||
        view->horizontal>32767 || view->left>view->horizontal) return 0;
    for (unsigned i=0;i+1<view->columns;++i)
        if (view->edge[i]>(unsigned)w->control.w || (i && view->edge[i]<=view->edge[i-1])) return 0;
    report_view *r=report_get382(w);
    if (!r) return 0;
    const REDE_VIEWPORT *before=&r->view;
    int full=before->top!=view->top || before->left!=view->left || before->range!=view->range ||
             before->horizontal!=view->horizontal || before->columns!=view->columns ||
             before->edge[0]!=view->edge[0] || before->edge[1]!=view->edge[1];
    unsigned row_count=before->count>view->count?before->count:view->count;
    for (unsigned n=0;n<row_count;++n) {
        REDE_VIEWROWA *row=&r->rows[n];
        int changed=n>=before->count || n>=view->count;
        if (n<view->count) {
            const REDE_VIEWROWA *next=&rows[n];
            changed|=row->depth!=next->depth || row->branch!=next->branch;
            row->depth=next->depth;
            row->branch=next->branch;
            for (unsigned i=0;i<view->columns;++i) {
                unsigned k=0;
                while (k+1<REDE_VIEW_TEXT && next->text[i][k]==row->text[i][k] && next->text[i][k]) ++k;
                if (next->text[i][k]!=row->text[i][k]) {
                    copy(row->text[i],sizeof row->text[i],next->text[i]);
                    changed=1;
                }
            }
        }
        changed|=(before->selected==n)!=(view->selected==n);
        if (before->focused!=view->focused && (before->selected==n || view->selected==n)) changed=1;
        if (changed && !full) mark(report_row382(w,n));
    }
    for (unsigned i=0;heading && i<view->columns;++i) {
        char label[32];
        copy(label,sizeof label,heading[i]);
        if (!equal(label,r->headings[i])) {
            copy(r->headings[i],sizeof r->headings[i],label);
            full=1;
        }
    }
    r->view=*view;
    if (full) mark(bounds(w));
    return 1;
}

typedef struct { int length,thumb,travel,offset; } view_bar382;

static view_bar382 bar382(int length,unsigned page,unsigned max,unsigned top)
{
    view_bar382 b={.length=length};
    int track=length-2*REDE_VIEW_BAR;
    if (track<=0) return b;
    b.thumb=max?(int)((unsigned)track*page/(page+max)):track;
    if (b.thumb<8 && track>=8) b.thumb=8;
    b.travel=track-b.thumb;
    b.offset=max?(int)((unsigned)b.travel*top/max):0;
    return b;
}

static view_bar382 report_bar382(const window *w,int vertical)
{
    const REDE_VIEWPORT *v=&w->report->view;
    int extent=vertical?w->control.h-report_top382(w)-2-REDE_VIEW_BAR:
                       w->control.w-4-REDE_VIEW_BAR;
    unsigned page=extent>0?(unsigned)extent/(vertical?REDE_VIEW_LINE:8):0;
    return bar382(extent,page,vertical?v->range:v->horizontal,vertical?v->top:v->left);
}

static void arrow382(control_painter *p,int x,int y,int vertical,int far)
{
    rede_fill(p,x,y,REDE_VIEW_BAR,REDE_VIEW_BAR,FACE);
    rede_edges(p,x,y,REDE_VIEW_BAR,REDE_VIEW_BAR,0,0);
    for (int i=0;i<4;++i) {
        int along=far?9-i:4+i, cross=6-i, span=1+2*i;
        rede_fill(p,x+(vertical?cross:along),y+(vertical?along:cross),
                     vertical?span:1,vertical?1:span,INK);
    }
}

static void report_draw_bar382(control_painter *p,const window *w,int vertical)
{
    view_bar382 b=report_bar382(w,vertical);
    if (b.length<2*REDE_VIEW_BAR) return;
    REDE_RECT r=bounds(w);
    int x=vertical?r.right-2-REDE_VIEW_BAR:r.left+2;
    int y=vertical?r.top+report_top382(w):r.bottom-2-REDE_VIEW_BAR;
    rede_fill(p,x,y,vertical?REDE_VIEW_BAR:b.length,vertical?b.length:REDE_VIEW_BAR,LIGHT);
    arrow382(p,x,y,vertical,0);
    int last=b.length-REDE_VIEW_BAR;
    arrow382(p,x+(vertical?0:last),y+(vertical?last:0),vertical,1);
    if (!b.thumb) return;
    int offset=REDE_VIEW_BAR+b.offset;
    x+=vertical?0:offset;
    y+=vertical?offset:0;
    int width=vertical?REDE_VIEW_BAR:b.thumb, height=vertical?b.thumb:REDE_VIEW_BAR;
    rede_fill(p,x,y,width,height,FACE);
    rede_edges(p,x,y,width,height,0,0);
}

static int tree_marker382(const REDE_CONTROL *c,unsigned depth)
{
    int last=c->w-44;
    int actual=6+12*(int)(depth<32?depth:31);
    return last<6?6:actual<last?actual:last;
}

static void report_text382(control_painter *p,int x,int y,int right,const char *text,unsigned ink)
{
    /* A virtual value can contain a complete 64-byte binary record. */
    for (unsigned i=0;i<REDE_VIEW_TEXT-1 && text[i] && x<right;++i) {
        unsigned char ch=(unsigned char)text[i];
        int step=rede_char_width(ch,REDE_VIEW_LINE);
        if (x+step>right) break;
        rede_glyph(p,x,y,ch,ink,REDE_VIEW_LINE,right);
        x+=step;
    }
}

static void report_paint382(control_painter *p,const window *w)
{
    REDE_RECT r=bounds(w);
    const REDE_CONTROL *c=&w->control;
    if (c->type==REDE_SPLIT) {
        rede_fill(p,c->x,c->y,c->w,c->h,FACE);
        rede_edges(p,c->x,c->y,c->w,c->h,0,0);
        return;
    }
    rede_fill(p,c->x,c->y,c->w,c->h,LIGHT);
    rede_edges(p,c->x,c->y,c->w,c->h,1,0);
    const report_view *data=w->report;
    if (!data) return;
    const REDE_VIEWPORT *v=&data->view;
    int right=r.right-2-REDE_VIEW_BAR;
    if (c->type==REDE_REPORT && paint_rect.top<r.top+2+REDE_VIEW_HEADER) {
        int left=r.left+2;
        for (unsigned i=0;i<v->columns;++i) {
            int edge=i+1<v->columns?r.left+(int)v->edge[i]:r.right-2;
            if (edge<=left) continue;
            rede_fill(p,left,r.top+2,edge-left,REDE_VIEW_HEADER,FACE);
            rede_edges(p,left,r.top+2,edge-left,REDE_VIEW_HEADER,0,0);
            rede_text(p,left+6,r.top+2,edge-3,REDE_VIEW_HEADER,data->headings[i],INK);
            left=edge;
        }
    }
    for (unsigned i=0;i<v->count;++i) {
        REDE_RECT cell=report_row382(w,i);
        if (!overlaps(cell,paint_rect) || cell.bottom>r.bottom-2-REDE_VIEW_BAR) continue;
        int selected=v->selected==i, active=selected && v->focused;
        int x=cell.left;
        unsigned ink=active?LIGHT:INK;
        if (selected) rede_fill(p,x,cell.top,cell.right-x,REDE_VIEW_LINE,active?NAVY:FACE);
        const REDE_VIEWROWA *row=&data->rows[i];
        if (c->type==REDE_TREE) {
            int mark_x=r.left+tree_marker382(c,row->depth);
            if (row->branch && mark_x+9<right) {
                rede_fill(p,mark_x,cell.top+4,9,9,LIGHT);
                rede_edges(p,mark_x,cell.top+4,9,9,1,0);
                rede_fill(p,mark_x+2,cell.top+8,5,1,INK);
                if (row->branch==REDE_VIEW_CLOSED) rede_fill(p,mark_x+4,cell.top+6,1,5,INK);
            }
            report_text382(p,mark_x+14,cell.top,right,row->text[0],ink);
        } else {
            for (unsigned col=0;col<v->columns;++col) {
                int edge=col+1<v->columns?r.left+(int)v->edge[col]:right;
                report_text382(p,x+6,cell.top,edge-2,row->text[col],ink);
                x=edge;
            }
        }
    }
    report_draw_bar382(p,w,1);
    report_draw_bar382(p,w,0);
}

static void report_notify382(window *w,unsigned action,unsigned row,int x,int y,int value)
{
    REDE_VIEWNOTIFY n={action,row,w->control.x+x,w->control.y+y,value};
    SendMessageA(w->parent,REDE_WM_NOTIFY,w->control.id,(REDE_LPARAM)(uintptr_t)&n);
}

enum { DRAG_VERTICAL382=1, DRAG_HORIZONTAL382, DRAG_EDGE382, DRAG_SPLIT382 };

static int report_edge382(const window *w,int x,int y)
{
    if (w->control.type!=REDE_REPORT || !w->report || y<2 || y>=report_top382(w)) return -1;
    const REDE_VIEWPORT *v=&w->report->view;
    for (unsigned i=0;i+1<v->columns;++i)
        if ((unsigned)(x-(int)v->edge[i]+3)<=6) return (int)i;
    return -1;
}

static void bar_move382(window *w,int vertical,int position)
{
    report_view *r=w->report;
    view_bar382 b=report_bar382(w,vertical);
    int at=position-REDE_VIEW_BAR-r->grip;
    unsigned max=vertical?r->view.range:r->view.horizontal;
    if (!b.travel) return;
    if (at<0) at=0;
    if (at>b.travel) at=b.travel;
    unsigned value=((unsigned)at*max+(unsigned)b.travel/2)/(unsigned)b.travel;
    if (value!=(vertical?r->view.top:r->view.left))
        report_notify382(w,vertical?REDE_VIEW_VERTICAL:REDE_VIEW_HORIZONTAL,0,0,0,(int)value);
}

static void bar_press382(window *w,int vertical,int position)
{
    report_view *r=w->report;
    view_bar382 b=report_bar382(w,vertical);
    if (b.length<2*REDE_VIEW_BAR || !(vertical?r->view.range:r->view.horizontal)) return;
    unsigned action=vertical?REDE_VIEW_VERTICAL:REDE_VIEW_HORIZONTAL;
    if (position<REDE_VIEW_BAR || position>=b.length-REDE_VIEW_BAR) {
        report_notify382(w,action,0,0,0,position<REDE_VIEW_BAR?-1:-2);
        return;
    }
    if (!b.travel) return;
    int grip=position-REDE_VIEW_BAR-b.offset;
    r->grip=grip>=0 && grip<b.thumb?grip:b.thumb/2;
    r->drag=vertical?DRAG_VERTICAL382:DRAG_HORIZONTAL382;
    bar_move382(w,vertical,position);
}

static int report_input382(window *w,unsigned msg,REDE_WPARAM param,uint32_t point)
{
    report_view *r=report_get382(w);
    if (!r) return 0;
    int x=(int16_t)point, y=(int16_t)(point>>16);
    const REDE_CONTROL *c=&w->control;
    if (msg==REDE_WM_MOUSEMOVE || msg==REDE_WM_LBUTTONUP) {
        if (r->drag==DRAG_VERTICAL382) bar_move382(w,1,y-report_top382(w));
        if (r->drag==DRAG_HORIZONTAL382) bar_move382(w,0,x-2);
        if (r->drag==DRAG_EDGE382)
            report_notify382(w,REDE_VIEW_DIVIDER,r->click_row,x-r->grip,y,c->x+x-r->grip);
        if (r->drag==DRAG_SPLIT382)
            report_notify382(w,REDE_VIEW_SPLIT,0,x-r->grip,y,c->x+x-r->grip);
        if (msg==REDE_WM_LBUTTONUP) r->drag=0;
        return 0;
    }
    if (c->type==REDE_SPLIT) {
        if (msg==REDE_WM_LBUTTONDOWN) { r->drag=DRAG_SPLIT382; r->grip=x; }
        return 0;
    }
    const REDE_VIEWPORT *v=&r->view;
    int top=report_top382(w), bottom=c->h-2-REDE_VIEW_BAR, right=c->w-2-REDE_VIEW_BAR;
    if (msg==REDE_WM_MOUSEWHEEL) {
        int delta=(int16_t)((uint32_t)param>>16)*-3/120;
        int next=(int)v->top+delta;
        if (next<0) next=0;
        report_notify382(w,REDE_VIEW_VERTICAL,0,x,y,next);
        return 0;
    }
    if (msg==REDE_WM_RBUTTONDOWN && x>=2 && x<right && y>=top && y<bottom) {
        unsigned row=(unsigned)(y-top)/REDE_VIEW_LINE;
        r->click_row=UINT32_MAX;
        report_notify382(w,REDE_VIEW_CONTEXT,row<v->count?row:UINT32_MAX,x,y,0);
        return 0;
    }
    if (msg!=REDE_WM_LBUTTONDOWN) return 0;
    int edge=report_edge382(w,x,y);
    if (edge>=0) {
        r->click_row=(unsigned)edge;
        r->grip=x-(int)v->edge[edge];
        r->drag=DRAG_EDGE382;
        return 0;
    }
    if (x>=right && x<c->w-2 && y>=top && y<bottom) bar_press382(w,1,y-top);
    else if (y>=bottom && y<c->h-2 && x>=2 && x<right) bar_press382(w,0,x-2);
    else if (x>=2 && x<right && y>=top && y<bottom) {
        unsigned row=(unsigned)(y-top)/REDE_VIEW_LINE;
        if (row<v->count) {
            const REDE_VIEWROWA *item=&r->rows[row];
            int marker=tree_marker382(c,item->depth);
            unsigned action=REDE_VIEW_SELECT;
            if (c->type==REDE_TREE && item->branch && x>=marker && x<marker+9)
                action=REDE_VIEW_TOGGLE;
            if (c->type==REDE_REPORT) {
                if (row==r->click_row && pointer_time382-r->click_time<=50 &&
                    (unsigned)(x-r->click_x+4)<=8 && (unsigned)(y-r->click_y+4)<=8) action=REDE_VIEW_ACTIVATE;
                r->click_row=action==REDE_VIEW_ACTIVATE?UINT32_MAX:row;
                r->click_time=pointer_time382;
                r->click_x=x; r->click_y=y;
            }
            report_notify382(w,action,row,x,y,0);
        }
    }
    return 0;
}
