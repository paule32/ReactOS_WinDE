#include "paint358.h"
#include "bitmap356.h"
#include "../shell32/abi.h"

_Static_assert(sizeof(REDE_CONTROL)==92,"control list ABI");

static const GDICOLOR colors[BRUSH_COUNT]={
    GDI_RGB(210,214,220), GDI_RGB(255,255,255), GDI_RGB(109,115,128),
    GDI_RGB(22,28,40), GDI_RGB(0,103,112), GDI_RGB(105,111,118),
    GDI_RGB(0,0,128), GDI_RGB(255,215,48)
};

static int valid_control(const REDE_CONTROL *c)
{
    return c->id && c->type>=REDE_BUTTON && c->type<=REDE_TAB &&
        !(c->flags&~(REDE_CONTROL_SELECTED|REDE_CONTROL_PRESSED|REDE_CONTROL_DISABLED)) &&
        c->w>=8 && c->w<=4096 && c->h>=9 && c->h<=4096 &&
        c->x>=-4096 && c->x<=4096 && c->y>=-4096 && c->y<=4096;
}

static int valid_list(const REDE_CONTROL *list,uint32_t count)
{
    if ((!list && count) || count>REDE_CONTROL_LIMIT) return 0;
    for (uint32_t i=0; i<count; ++i)
        if (!valid_control(&list[i])) return 0;
    return 1;
}

uint32_t REDE_GDI_CALL RedeHitTestControls(const REDE_CONTROL *list,uint32_t count,int32_t x,int32_t y)
{
    if (!valid_list(list,count)) return 0;
    while (count) {
        const REDE_CONTROL *c=&list[--count];
        if (x>=c->x && x<c->x+c->w && y>=c->y && y<c->y+c->h)
            return c->flags&REDE_CONTROL_DISABLED ? 0 : c->id;
    }
    return 0;
}

void rede_fill(control_painter *p,int x,int y,int w,int h,unsigned color)
{
    if (w<=0 || h<=0 || p->failed) return;
    if (!SelectObject(p->dc,p->brushes[color]) || !PatBlt(p->dc,x,y,w,h,GDI_PATCOPY))
        p->failed=1;
}

void rede_edges(control_painter *p,int x,int y,int w,int h,int recessed,int open_bottom)
{
    unsigned top=recessed?SHADE:LIGHT, bottom=recessed?LIGHT:SHADE;
    rede_fill(p,x,y,w,1,top);
    rede_fill(p,x,y,1,h,top);
    rede_fill(p,x+w-1,y,1,h,bottom);
    if (!open_bottom) rede_fill(p,x,y+h-1,w,1,bottom);
}

static const unsigned char *glyph(unsigned char ch)
{
    unsigned lo=0, hi=sizeof bitmap356/sizeof bitmap356[0];
    while (lo<hi) {
        unsigned middle=lo+(hi-lo)/2;
        if (bitmap356[middle].ch==ch) return bitmap356[middle].rows;
        if (bitmap356[middle].ch<ch) lo=middle+1;
        else hi=middle;
    }
    return 0;
}

/* The desktop ISO carries one rasterized Arial Regular face. The 16px line
 * contains a 10pt em (13 1/3px at 96 DPI) and coverage for Windows-1252. */
enum { GLYPH_COUNT=224, GLYPH_STRIDE=1+REDE_UI_LINE_HEIGHT*REDE_UI_LINE_HEIGHT };
static uint8_t arial[GLYPH_COUNT][GLYPH_STRIDE];
static int font_checked, arial_ready;

static void load_font(void)
{
    if (font_checked) return;
    font_checked=1;
    static uint8_t header[4];
    rede_cd56 read={.path="D:/WIN32/FONTS/ui10.a8", .length=sizeof header,
                    .buffer=(uint32_t)(uintptr_t)header};
    if (RedeCdRead(&read) || read.result!=sizeof header ||
        read.size!=sizeof arial+sizeof header ||
        header[0]!='U' || header[1]!='I' || header[2]!='1' || header[3]!='0') return;
    for (unsigned off=0;off<sizeof arial;) {
        unsigned n=sizeof arial-off;
        if (n>REDE54_IO) n=REDE54_IO;
        read.offset=sizeof header+off;
        read.length=n;
        read.buffer=(uint32_t)(uintptr_t)((uint8_t *)arial+off);
        if (RedeCdRead(&read) || read.result!=n) return;
        off+=n;
    }
    for (unsigned i=0;i<GLYPH_COUNT;++i)
        if (!arial[i][0] || arial[i][0]>REDE_UI_LINE_HEIGHT) return;
    arial_ready=1;
}

int rede_char_width(unsigned char ch,int height)
{
    load_font();
    if (ch<32) ch='?';
    int base=arial_ready ? arial[ch-32][0] : 6;
    int width=(base*height+REDE_UI_LINE_HEIGHT/2)/REDE_UI_LINE_HEIGHT;
    return width>0 ? width : 1;
}

static GDICOLOR mix(GDICOLOR ink,GDICOLOR paper,unsigned coverage)
{
    GDICOLOR result=0;
    for (unsigned shift=0;shift<24;shift+=8) {
        unsigned a=(ink>>shift)&255u,b=(paper>>shift)&255u;
        result|=((a*coverage+b*(255u-coverage)+127u)/255u)<<shift;
    }
    return result;
}

static void paint_glyph(control_painter *p,int x,int y,unsigned char ch,unsigned color,
    int height,int right,int first_row,int last_row)
{
    GDICOLOR ink=colors[color];
    if (arial_ready) {
        if (ch<32) ch='?';
        const uint8_t *mask=arial[ch-32]+1;
        for (int j=first_row;j<last_row;++j) {
            unsigned row=(unsigned)(j*REDE_UI_LINE_HEIGHT/height)*REDE_UI_LINE_HEIGHT;
            for (int k=0;k<height && x+k<right;++k) {
                unsigned a=mask[row+k*REDE_UI_LINE_HEIGHT/height];
                if (a) {
                    GDICOLOR pixel=a==255 ? ink : mix(ink,GetPixel(p->dc,x+k,y+j),a);
                    (void)SetPixel(p->dc,x+k,y+j,pixel);
                }
            }
        }
        return;
    }
    const unsigned char *rows=glyph(ch);
    if (!rows) rows=glyph('?');
    if (!rows) return;
    int width=rede_char_width(ch,height);
    if (width>1) --width;
    for (int j=first_row;j<last_row;++j) {
        int row=j*REDE_UI_LINE_HEIGHT/height-4;
        if (row<0 || row>=7) continue;
        for (int k=0;k<width && x+k<right;++k)
            if (rows[row]&(16u>>(k*5/width)))
                (void)SetPixel(p->dc,x+k,y+j,ink);
    }
}

void rede_glyph(control_painter *p,int x,int y,unsigned char ch,unsigned color,int height,int right)
{
    load_font();
    paint_glyph(p,x,y,ch,color,height,right,0,height);
}

void rede_text(control_painter *p,int x,int y,int right,int height,const char *s,unsigned color)
{
    if (height<=0) return;
    int top=(height-REDE_UI_LINE_HEIGHT)/2;
    int first=top<0 ? -top : 0;
    int end=height-top;
    if (end>REDE_UI_LINE_HEIGHT) end=REDE_UI_LINE_HEIGHT;
    for (unsigned i=0;i<64 && s[i] && s[i]!='\t' && !p->failed;++i) {
        unsigned char ch=(unsigned char)s[i];
        int advance=rede_char_width(ch,REDE_UI_LINE_HEIGHT);
        if (x+advance>right) break;
        paint_glyph(p,x,y+top,ch,color,REDE_UI_LINE_HEIGHT,right,first,end);
        x+=advance;
    }
}

int rede_text_width(const char *s)
{
    int width=0;
    for (unsigned i=0;i<64 && s[i] && s[i]!='\t';++i)
        width+=rede_char_width((unsigned char)s[i],REDE_UI_LINE_HEIGHT);
    return width;
}

void rede_draw_control(control_painter *p,const REDE_CONTROL *c)
{
    int x=c->x,y=c->y,w=c->w,h=c->h;
    int text_x=x+4,text_y=y+1,text_height=h-2;
    unsigned ink=(c->flags&REDE_CONTROL_DISABLED)?MUTED:INK;
    rede_fill(p,x,y,w,h,c->type==REDE_EDIT?LIGHT:FACE);
    switch (c->type) {
    case REDE_BUTTON: {
        int label_width=rede_text_width(c->text);
        text_x=x+(w>label_width ? (w-label_width)/2 : 2);
        int down=!!(c->flags&REDE_CONTROL_PRESSED);
        rede_edges(p,x,y,w,h,down,0);
        break;
    }
    case REDE_EDIT:
        rede_edges(p,x,y,w,h,1,0);
        break;
    case REDE_CHECKBOX:
        if (w>=16 && h>=13) {
            int box_y=y+(h-13)/2;
            int pressed=!!(c->flags&REDE_CONTROL_PRESSED);
            rede_fill(p,x+2,box_y,13,13,pressed?FACE:LIGHT);
            rede_edges(p,x+2,box_y,13,13,1,0);
            if (c->flags&REDE_CONTROL_SELECTED) {
                for (int i=0; i<3; ++i) rede_fill(p,x+4+i,box_y+6+i,1,2,ink);
                for (int i=0; i<5; ++i) rede_fill(p,x+6+i,box_y+8-i,1,2,ink);
            }
            text_x=x+19;
        }
        break;
    case REDE_TAB: {
        int selected=!!(c->flags&REDE_CONTROL_SELECTED);
        rede_edges(p,x,y,w,h,0,selected);
        if (selected) {
            rede_fill(p,x+3,y+3,2,h-6,MARK);
            text_x+=4;
        }
        break;
    }
    }
    rede_text(p,text_x,text_y,x+w-3,text_height,c->text,ink);
}

int rede_painter_open(control_painter *p,GDIHANDLE dc)
{
    *p=(control_painter){.dc=dc};
    while (p->count<BRUSH_COUNT) {
        GDIHANDLE h=CreateSolidBrush(colors[p->count]);
        if (!h) break;
        p->brushes[p->count++]=h;
    }
    if (p->count==BRUSH_COUNT) p->original=SelectObject(dc,p->brushes[0]);
    p->failed=!p->original;
    return !p->failed;
}

int rede_painter_close(control_painter *p)
{
    if (p->original && !SelectObject(p->dc,p->original)) p->failed=1;
    while (p->count)
        if (!DeleteObject(p->brushes[--p->count])) p->failed=1;
    return !p->failed;
}

int REDE_GDI_CALL RedeDrawControls(GDIHANDLE dc,const REDE_CONTROL *list,uint32_t count)
{
    if (!dc || !valid_list(list,count)) return 0;
    if (!count) return 1;
    control_painter p;
    if (rede_painter_open(&p,dc))
        for (uint32_t i=0;i<count && !p.failed;++i) rede_draw_control(&p,&list[i]);
    return rede_painter_close(&p);
}
