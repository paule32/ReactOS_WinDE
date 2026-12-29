/* A single-line editor shared by EDIT and SpinEdit. Indices address bytes in
 * the existing ANSI control text. The caret remains within the text well. */
enum { EDIT_MARGIN=2, SPIN_ARROWS=14, EDIT_DOUBLE_TICKS=50, EDIT_DOUBLE_DISTANCE=4 };
static unsigned default_font=REDE_UI_LINE_HEIGHT, default_decoration;
static int shift_down,ctrl_down,alt_down;
static struct {
    REDE_HWND target;
    uint32_t time;
    unsigned first,last;
    int x,y;
} edit_click;
static REDE_HWND edit_double_press;

static int is_edit(const window *w)
{
    return w->control.type==REDE_EDIT || w->control.type==REDE_SPIN;
}
static unsigned edit_capacity(const window *w)
{
    return w->style&REDE_ES_TEXT192 ? sizeof w->edit_text : sizeof w->control.text;
}

static unsigned text_length(const char *text)
{
    unsigned n=0;
    while (text[n]) ++n;
    return n;
}

static int font_height(const window *w)
{
    return (int)(w->font_height ? w->font_height : default_font);
}

static int edit_text_width(const window *w,unsigned count)
{
    int height=font_height(w), width=0;
    for (unsigned i=0;i<count;++i)
        width+=rede_char_width((unsigned char)w->edit_text[i],height);
    return width;
}

static int edit_right(const window *w)
{
    return w->control.w-EDIT_MARGIN-(w->control.type==REDE_SPIN ? SPIN_ARROWS : 0);
}

static void reveal_caret(window *w)
{
    int available=edit_right(w)-EDIT_MARGIN-1;
    int x=edit_text_width(w,w->caret);
    if (available<0) available=0;
    if (x<w->text_scroll) w->text_scroll=x;
    if (x>w->text_scroll+available) w->text_scroll=x-available;
    int maximum=edit_text_width(w,text_length(w->edit_text))-available;
    if (maximum<0) maximum=0;
    if (w->text_scroll>maximum) w->text_scroll=maximum;
}

static void resize_edit(window *w)
{
    mark(bounds(w));
    w->control.h=font_height(w)+2*EDIT_MARGIN;
    reveal_caret(w);
    mark(bounds(w));
}

int REDE_GDI_CALL RedeSetControlFont(REDE_HWND h,unsigned height,unsigned flags)
{
    if (flags&~(REDE_FONT_UNDERLINE|REDE_FONT_OVERLINE) ||
        (height && (height<7 || height>48)) || (!h && !height)) return 0;
    if (h) {
        window *w=get(h);
        if (!w || !is_edit(w)) return 0;
        w->font_height=height;
        w->font_flags=flags;
        resize_edit(w);
    } else {
        default_font=height; default_decoration=flags;
        for (unsigned i=0;i<WINDOW_COUNT;++i)
            if (windows[i].live && is_edit(&windows[i]) && !windows[i].font_height)
                resize_edit(&windows[i]);
    }
    return 1;
}

static unsigned selection_start(const window *w) { return w->caret<w->anchor?w->caret:w->anchor; }
static unsigned selection_end(const window *w) { return w->caret>w->anchor?w->caret:w->anchor; }

static void select_text(window *w,unsigned anchor,unsigned caret)
{
    if (anchor==w->anchor && caret==w->caret) return;
    w->anchor=anchor; w->caret=caret;
    reveal_caret(w);
    mark(bounds(w));
}

static unsigned mouse_character(const window *w,int x,int nearest)
{
    int position=x-EDIT_MARGIN+w->text_scroll;
    unsigned i=0;
    for (;w->edit_text[i];++i) {
        int step=rede_char_width((unsigned char)w->edit_text[i],font_height(w));
        if (position<(nearest?(step+1)/2:step)) break;
        position-=step;
    }
    return i;
}

static int near_edit_click(int x,int y)
{
    return (unsigned)(x-edit_click.x+EDIT_DOUBLE_DISTANCE)<=2*EDIT_DOUBLE_DISTANCE &&
           (unsigned)(y-edit_click.y+EDIT_DOUBLE_DISTANCE)<=2*EDIT_DOUBLE_DISTANCE;
}

static int edit_word_byte(unsigned char c)
{
    return (c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='_' || c>=128;
}

static void edit_press(REDE_HWND h,window *w,int x,int y)
{
    unsigned cursor=mouse_character(w,x,1);
    unsigned character=mouse_character(w,x,0);
    int in_text=x>=EDIT_MARGIN && x<edit_right(w) && w->edit_text[character];
    edit_double_press=0;
    if (pointer_time_known && edit_click.target==h && near_edit_click(x,y) &&
        pointer_time382-edit_click.time<=EDIT_DOUBLE_TICKS && in_text && !shift_down) {
        if (character>=edit_click.first && character<edit_click.last)
            select_text(w,0,text_length(w->edit_text));
        else if (w->edit_text[character]==' ' || w->edit_text[character]=='\t')
            select_text(w,cursor,cursor);
        else {
            unsigned first=character,last=character+1;
            if (edit_word_byte((unsigned char)w->edit_text[character])) {
                while (first && edit_word_byte((unsigned char)w->edit_text[first-1])) --first;
                while (edit_word_byte((unsigned char)w->edit_text[last])) ++last;
            }
            select_text(w,first,last);
        }
        edit_click.target=0;
        edit_double_press=h;
    } else {
        edit_click.target=pointer_time_known && in_text && !shift_down?h:0;
        edit_click.time=pointer_time382;
        edit_click.x=x; edit_click.y=y;
        edit_click.first=selection_start(w); edit_click.last=selection_end(w);
        select_text(w,shift_down?w->anchor:cursor,cursor);
    }
}

static void replace_selection(window *w,const char *paste,unsigned count)
{
    unsigned first=selection_start(w),last=selection_end(w);
    unsigned length=text_length(w->edit_text);
    unsigned room=edit_capacity(w)-1-(length-last+first);
    if (count>room) count=room;
    if (first==last && !count) return;
    if (edit_click.target==handle(w)) edit_click.target=0;
    char *text=w->edit_text;
    unsigned tail=length-last+1;
    if (first+count>last) {
        for (unsigned i=tail;i>0;--i) text[first+count+i-1]=text[last+i-1];
    } else {
        for (unsigned i=0;i<tail;++i) text[first+count+i]=text[last+i];
    }
    for (unsigned i=0;i<count;++i) text[first+i]=paste[i];
    w->anchor=w->caret=first+count;
    reveal_caret(w);
    mark(bounds(w));
}

static int32_t spin_value(const window *w,int *valid)
{
    const char *s=w->edit_text;
    unsigned negative=*s=='-';
    if (negative || *s=='+') ++s;
    *valid=*s>='0' && *s<='9';
    uint32_t limit=negative ? 0x80000000u : 0x7fffffffu, magnitude=0;
    while (*s>='0' && *s<='9') {
        unsigned digit=(unsigned)(*s++-'0');
        if (magnitude>(limit-digit)/10u) magnitude=limit;
        else magnitude=magnitude*10u+digit;
    }
    if (*s) *valid=0;
    int32_t value=negative ? (int32_t)(0u-magnitude) : (int32_t)magnitude;
    if (value<w->spin_min) return w->spin_min;
    if (value>w->spin_max) return w->spin_max;
    return value;
}

static void set_spin(window *w,int32_t value)
{
    char reversed[10];
    unsigned n=0, out=0;
    if (value<w->spin_min) value=w->spin_min;
    if (value>w->spin_max) value=w->spin_max;
    uint32_t magnitude=(uint32_t)value;
    if (value<0) { w->edit_text[out++]='-'; magnitude=0u-magnitude; }
    do {
        reversed[n++]=(char)('0'+magnitude%10u);
        magnitude/=10u;
    } while (magnitude);
    while (n) w->edit_text[out++]=reversed[--n];
    w->edit_text[out]=0;
    w->anchor=w->caret=out;
    reveal_caret(w);
    mark(bounds(w));
}

static void step_spin(window *w,int step)
{
    int valid;
    int32_t value=spin_value(w,&valid);
    if (step>0 && value<w->spin_max) ++value;
    if (step<0 && value>w->spin_min) --value;
    set_spin(w,value);
}

static int spin_arrow(const window *w,int x,int y)
{
    if (w->control.type!=REDE_SPIN || x<w->control.w-SPIN_ARROWS ||
        x>=w->control.w || y<0 || y>=w->control.h) return 0;
    return y<w->control.h/2 ? 1 : -1;
}

static void edit_delete(window *w,int backward)
{
    if (w->caret==w->anchor) {
        if (backward && w->caret) w->anchor=w->caret-1;
        if (!backward && w->caret<text_length(w->edit_text)) w->anchor=w->caret+1;
    }
    replace_selection(w,0,0);
}

static int clipboard_edit(window *w,unsigned msg)
{
    unsigned first=selection_start(w), n=selection_end(w)-first;
    if (msg==REDE_WM_COPY || msg==REDE_WM_CUT) {
        if (!n || !RedeClipboardSet(w->edit_text+first,n)) return 0;
        if (msg==REDE_WM_CUT) replace_selection(w,0,0);
    } else if (msg==REDE_WM_CLEAR) {
        replace_selection(w,0,0);
    } else {
        n=RedeClipboardSize();
        if (!n || n>65536) return 0;
        char local[64],*data=local;
        if (n>sizeof local) data=VirtualAlloc(0,n,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if (!data) return 0;
        int ok=RedeClipboardGet(data,n);
        if (ok) {
            unsigned len=0, limit=edit_capacity(w)-1;
            while (len<n && len<limit && (unsigned char)data[len]>=32) ++len;
            if (len) replace_selection(w,data,len);
        }
        if (data!=local) VirtualFree(data,0,MEM_RELEASE);
        return ok;
    }
    return 1;
}

static void edit_context(REDE_HWND h,window *w,int x,int y)
{
    if (!edit_menu) {
        edit_menu=CreatePopupMenu();
        if (!edit_menu) return;
        AppendMenuA(edit_menu,0,REDE_EM_SETSEL,"Select All\tCtrl+A");
        AppendMenuA(edit_menu,0,REDE_WM_CUT,"Cut\tCtrl+X");
        AppendMenuA(edit_menu,0,REDE_WM_COPY,"Copy\tCtrl+C");
        AppendMenuA(edit_menu,0,REDE_WM_PASTE,"Paste\tCtrl+V");
        AppendMenuA(edit_menu,0,REDE_WM_CLEAR,"Delete\tDel");
    }
    menu *m=get_menu(edit_menu);
    int selected=w->caret!=w->anchor;
    m->item[0].flags=w->edit_text[0]?0:REDE_MF_GRAYED;
    m->item[1].flags=m->item[2].flags=m->item[4].flags=selected?0:REDE_MF_GRAYED;
    m->item[3].flags=RedeClipboardSize()?0:REDE_MF_GRAYED;
    RedeOpenPopupMenu(h,edit_menu,x+w->control.x,y+w->control.y);
}

static int edit_key(REDE_HWND h,window *w,unsigned key)
{
    unsigned n=text_length(w->edit_text);
    unsigned cursor=w->caret;
    if (key==45 && (ctrl_down || shift_down)) {
        clipboard_edit(w,ctrl_down?REDE_WM_COPY:REDE_WM_PASTE);
        return 1;
    }
    if (ctrl_down) {
        if (key=='A') { select_text(w,0,n); return 1; }
        if (key=='X'||key=='C'||key=='V') {
            clipboard_edit(w,key=='X'?REDE_WM_CUT:key=='C'?REDE_WM_COPY:REDE_WM_PASTE);
            return 1;
        }
    }
    if (key==46) { edit_delete(w,0); return 1; }
    if (key==36) cursor=0;
    else if (key==35) cursor=n;
    else if (key==37) cursor=!shift_down && cursor!=w->anchor ? selection_start(w) : cursor?cursor-1:0;
    else if (key==39) cursor=!shift_down && cursor!=w->anchor ? selection_end(w) : cursor<n?cursor+1:n;
    else if (w->control.type==REDE_SPIN && (key==38 || key==40)) {
        step_spin(w,key==38?1:-1);
        SendMessageA(w->parent,REDE_WM_COMMAND,w->control.id,(REDE_LPARAM)h);
        return 1;
    } else return 0;
    select_text(w,shift_down?w->anchor:cursor,cursor);
    return 1;
}

static REDE_LPARAM edit_message(REDE_HWND h,window *w,unsigned m,REDE_WPARAM a,REDE_LPARAM b)
{
    int x=(int16_t)b,y=(int16_t)((uint32_t)b>>16);
    switch (m) {
    case REDE_WM_LBUTTONDOWN:
        w->spin_pressed=spin_arrow(w,x,y);
        if (w->spin_pressed) { edit_click.target=0; mark(bounds(w)); break; }
        edit_press(h,w,x,y);
        break;
    case REDE_WM_LBUTTONUP:
        if (w->spin_pressed) {
            int step=w->spin_pressed;
            w->spin_pressed=0;
            mark(bounds(w));
            if (spin_arrow(w,x,y)==step) {
                step_spin(w,step);
                SendMessageA(w->parent,REDE_WM_COMMAND,w->control.id,(REDE_LPARAM)h);
            }
            break;
        }
        if (edit_double_press==h) { edit_double_press=0; break; }
        if (edit_click.target==h && !near_edit_click(x,y)) edit_click.target=0;
        if (capture==h) select_text(w,w->anchor,mouse_character(w,x,1));
        break;
    case REDE_WM_CANCELMODE:
        if (w->spin_pressed) { w->spin_pressed=0; mark(bounds(w)); }
        break;
    case REDE_WM_MOUSEMOVE:
        if (edit_click.target==h && !near_edit_click(x,y)) edit_click.target=0;
        if (capture==h && !w->spin_pressed && edit_double_press!=h)
            select_text(w,w->anchor,mouse_character(w,x,1));
        break;
    case REDE_WM_RBUTTONDOWN: case REDE_WM_RBUTTONUP:
        edit_click.target=0;
        if (w->caret==w->anchor) {
            unsigned cursor=mouse_character(w,x,1);
            select_text(w,cursor,cursor);
        }
        edit_context(h,w,x,y);
        break;
    case REDE_WM_KEYDOWN:
        edit_click.target=0;
        return edit_key(h,w,(unsigned)a);
    case REDE_WM_CHAR:
        if (a==8) edit_delete(w,1);
        else if (a>=32 && a<=255 && !ctrl_down && !alt_down) {
            char ch=(char)a;
            replace_selection(w,&ch,1);
        }
        break;
    case REDE_EM_GETSEL: {
        unsigned first=selection_start(w),last=selection_end(w);
        if (a) *(uint32_t *)(uintptr_t)a=first;
        if (b) *(uint32_t *)(uintptr_t)b=last;
        return first|(last<<16);
    }
    case REDE_EM_SETSEL: {
        if (edit_click.target==h) edit_click.target=0;
        unsigned n=text_length(w->edit_text);
        if ((intptr_t)a==-1) select_text(w,w->caret,w->caret);
        else select_text(w,a<n?(unsigned)a:n,b>=0 && (uintptr_t)b<n?(unsigned)b:n);
        break;
    }
    case REDE_WM_CUT: case REDE_WM_COPY: case REDE_WM_PASTE: case REDE_WM_CLEAR:
        return clipboard_edit(w,m);
    }
    return 0;
}

static void arrow_glyph(control_painter *p,int x,int y,int up,unsigned ink)
{
    for (int j=0;j<4;++j) {
        int n=up?j:3-j;
        rede_fill(p,x-n,y+j,2*n+1,1,ink);
    }
}

static void paint_edit(control_painter *p,const window *w,REDE_HWND h)
{
    const REDE_CONTROL *c=&w->control;
    int right=c->x+edit_right(w), lh=font_height(w);
    int x=c->x+EDIT_MARGIN-w->text_scroll, y=c->y+EDIT_MARGIN;
    unsigned flags=w->font_height ? w->font_flags : default_decoration;
    unsigned first=selection_start(w),last=selection_end(w);
    rede_fill(p,c->x,c->y,c->w,c->h,LIGHT);
    rede_edges(p,c->x,c->y,c->w,c->h,1,0);
    /* Intersect the text well with the enclosing paint region. */
    REDE_RECT text=intersection(paint_rect,(REDE_RECT){c->x+EDIT_MARGIN,c->y+1,right,c->y+c->h-1});
    RedeSetClipRect(p->dc,&text);
    /* Paint selection behind the entire run before drawing glyphs: Arial
       can extend a little past the advance of the preceding character. */
    if (first!=last) {
        int start=edit_text_width(w,first), end=edit_text_width(w,last);
        rede_fill(p,x+start,y-1,end-start,lh+2,h==focus?NAVY:MUTED);
    }
    for (unsigned i=0;w->edit_text[i] && x<right;++i) {
        unsigned char ch=(unsigned char)w->edit_text[i];
        int advance=rede_char_width(ch,lh);
        int selected=i>=first && i<last;
        unsigned ink=selected ? LIGHT : (w->style&REDE_WS_DISABLED)?MUTED:INK;
        if (x+lh>text.left) rede_glyph(p,x,y,ch,ink,lh,right);
        if (flags&REDE_FONT_UNDERLINE) rede_fill(p,x,y+lh,advance,1,ink);
        if (flags&REDE_FONT_OVERLINE) rede_fill(p,x,y-1,advance,1,ink);
        x+=advance;
    }
    if (focus==h) {
        int caret=c->x+EDIT_MARGIN+edit_text_width(w,w->caret)-w->text_scroll;
        rede_fill(p,caret,y,1,lh,INK);
    }
    RedeSetClipRect(p->dc,&paint_rect);
    if (c->type==REDE_SPIN) {
        int xx=c->x+c->w-SPIN_ARROWS, half=c->h/2;
        for (int i=0;i<2;++i) {
            int yy=c->y+i*half, hh=i?c->h-half:half;
            rede_fill(p,xx,yy,SPIN_ARROWS,hh,FACE);
            rede_edges(p,xx,yy,SPIN_ARROWS,hh,w->spin_pressed==(i?-1:1),0);
            arrow_glyph(p,xx+SPIN_ARROWS/2,yy+(hh-4)/2,!i,INK);
        }
    }
}
