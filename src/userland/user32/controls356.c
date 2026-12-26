#include "paint358.h"
#include "bitmap356.h"

_Static_assert(sizeof(REDE_CONTROL)==92,"control list ABI");

static const GDICOLOR colors[BRUSH_COUNT]={
    GDI_RGB(210,214,220), GDI_RGB(255,255,255), GDI_RGB(109,115,128),
    GDI_RGB(22,28,40), GDI_RGB(0,103,112), GDI_RGB(105,111,118),
    GDI_RGB(0,0,128)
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

void rede_glyph(control_painter *p,int x,int y,unsigned char ch,unsigned color,
    int width,int height,int right)
{
    const unsigned char *rows=glyph(ch);
    if (!rows) rows=glyph('?');
    if (!rows) return;
    for (int j=0;j<height;++j)
        for (int k=0;k<width && x+k<right;++k)
            if (rows[j*7/height]&(16u>>(k*5/width)))
                (void)SetPixel(p->dc,x+k,y+j,colors[color]);
}

void rede_text(control_painter *p,int x,int y,int right,const char *s,unsigned color)
{
    for (unsigned i=0;i<64 && s[i] && s[i]!='\t' && x+5<=right && !p->failed;++i,x+=6)
        rede_glyph(p,x,y,(unsigned char)s[i],color,5,7,right);
}

int rede_text_width(const char *s)
{
    int n=0;
    while (s[n] && s[n]!='\t') ++n;
    return n*6;
}

void rede_draw_control(control_painter *p,const REDE_CONTROL *c)
{
    int x=c->x,y=c->y,w=c->w,h=c->h;
    int text_x=x+4,text_y=y+(h-7)/2;
    unsigned ink=(c->flags&REDE_CONTROL_DISABLED)?MUTED:INK;
    rede_fill(p,x,y,w,h,c->type==REDE_EDIT?LIGHT:FACE);
    switch (c->type) {
    case REDE_BUTTON: {
        int length=0;
        while (length<64 && c->text[length]) ++length;
        if (w>=6*length+8) text_x=x+(w-6*length)/2;
        int down=!!(c->flags&REDE_CONTROL_PRESSED);
        rede_edges(p,x,y,w,h,down,0);
        text_x+=down; text_y+=down;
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
    rede_text(p,text_x,text_y,x+w-3,c->text,ink);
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
