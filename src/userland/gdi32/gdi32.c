#define REDE_GDI_BUILD 1
#include "gdi32.h"
#include "../shell32/heap.h"

_Static_assert(sizeof(GDI_BITMAPINFOHEADER) == 40, "PE32 DIB header layout");

enum { GDI_FREE, GDI_DC, GDI_DIB, GDI_BRUSH };
enum { GDI_SLOTS = 64, GDI_MAX_SIDE = 4096, GDI_DIB_BUDGET = 16*1024*1024 };
#define DEFAULT_DIB UINT32_C(0x00010000)
#define DEFAULT_BRUSH UINT32_C(0x00020000)

typedef struct {
    uint32_t kind, generation, references;
    union {
        struct { GDIHANDLE dib, brush; GDI_RECT clip; int clipped; } dc;
        struct { uint32_t *pixels, width, height; unsigned top_down; } dib;
        GDICOLOR brush;
    } value;
} gdi_object;

/* This DLL lives in the process address space. A slot handle consists of its
 * generation and index; no kernel address is returned to the caller. */
static gdi_object objects[GDI_SLOTS];
static uint32_t dib_bytes;

static GDIHANDLE new_object(unsigned kind)
{
    for (unsigned i=0; i<GDI_SLOTS; ++i) {
        gdi_object *o=&objects[i];
        if (o->kind!=GDI_FREE) continue;
        o->generation=(o->generation+1u)&0x00ffffffu;
        if (!o->generation) o->generation=1;
        o->kind=kind;
        o->references=0;
        return (o->generation<<8)|(i+1u);
    }
    return 0;
}

static gdi_object *lookup(GDIHANDLE h,unsigned kind)
{
    unsigned slot=(h&255u);
    if (!slot || slot>GDI_SLOTS) return 0;
    gdi_object *o=&objects[slot-1];
    if (!o->kind || (kind && o->kind!=kind) || o->generation!=(h>>8)) return 0;
    return o;
}

GDIHANDLE REDE_GDI_CALL CreateCompatibleDC(GDIHANDLE source)
{
    if (source && !lookup(source,GDI_DC)) return 0;
    GDIHANDLE id=new_object(GDI_DC);
    gdi_object *o=lookup(id,GDI_DC);
    if (o) {
        o->value.dc.dib=DEFAULT_DIB;
        o->value.dc.brush=DEFAULT_BRUSH;
        o->value.dc.clipped=0;
    }
    return id;
}

static void deselect(GDIHANDLE h)
{
    gdi_object *o=lookup(h,0);
    if (o && o->references) --o->references;
}

int REDE_GDI_CALL DeleteDC(GDIHANDLE h)
{
    gdi_object *o=lookup(h,GDI_DC);
    if (!o) return 0;
    deselect(o->value.dc.dib);
    deselect(o->value.dc.brush);
    o->kind=GDI_FREE;
    return 1;
}

GDIHANDLE REDE_GDI_CALL CreateDIBSection(GDIHANDLE dc,const GDI_BITMAPINFOHEADER *info,
    uint32_t usage,void **bits,GDIHANDLE section,uint32_t offset)
{
    if (!bits) return 0;
    *bits=0;
    if ((dc && !lookup(dc,GDI_DC)) || !info || info->size!=sizeof *info ||
        usage!=GDI_DIB_RGB_COLORS || section || offset || info->planes!=1 ||
        info->bit_count!=32 || info->compression!=GDI_BI_RGB ||
        info->width<1 || info->width>GDI_MAX_SIDE ||
        info->height < -GDI_MAX_SIDE || info->height>GDI_MAX_SIDE || !info->height)
        return 0;
    uint32_t width=(uint32_t)info->width;
    unsigned top_down=info->height<0;
    uint32_t height=(uint32_t)(top_down ? -info->height : info->height);
    uint32_t size=width*height*4u;
    if (size>GDI_DIB_BUDGET-dib_bytes) return 0;
    GDIHANDLE h=new_object(GDI_DIB);
    gdi_object *o=lookup(h,GDI_DIB);
    if (!o) return 0;
    uint32_t *pixels=VirtualAlloc(0,size,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if (!pixels) {
        o->kind=GDI_FREE;
        return 0;
    }
    o->value.dib.pixels=pixels;
    o->value.dib.width=width;
    o->value.dib.height=height;
    o->value.dib.top_down=top_down;
    dib_bytes+=size;
    *bits=pixels;
    return h;
}

GDIHANDLE REDE_GDI_CALL CreateSolidBrush(GDICOLOR color)
{
    GDIHANDLE h=new_object(GDI_BRUSH);
    gdi_object *o=lookup(h,GDI_BRUSH);
    if (o) o->value.brush=color&0xffffffu;
    return h;
}

GDIHANDLE REDE_GDI_CALL SelectObject(GDIHANDLE context,GDIHANDLE h)
{
    gdi_object *dc=lookup(context,GDI_DC);
    gdi_object *o=lookup(h,0);
    if (!dc) return 0;
    unsigned kind=h==DEFAULT_DIB ? GDI_DIB : h==DEFAULT_BRUSH ? GDI_BRUSH : o ? o->kind : 0;
    if (kind!=GDI_DIB && kind!=GDI_BRUSH) return 0;
    GDIHANDLE *active=kind==GDI_DIB ? &dc->value.dc.dib : &dc->value.dc.brush;
    GDIHANDLE previous=*active;
    if (h==previous) return previous;
    if (kind==GDI_DIB && o && o->references) return 0;
    deselect(previous);
    if (o) ++o->references;
    *active=h;
    return previous;
}

int REDE_GDI_CALL DeleteObject(GDIHANDLE h)
{
    gdi_object *o=lookup(h,0);
    if (!o || o->kind==GDI_DC || o->references) return 0;
    if (o->kind==GDI_DIB) {
        if (!VirtualFree(o->value.dib.pixels,0,MEM_RELEASE)) return 0;
        dib_bytes-=o->value.dib.width*o->value.dib.height*4u;
    }
    o->kind=GDI_FREE;
    return 1;
}

static uint32_t *row(gdi_object *bitmap,uint32_t y)
{
    if (!bitmap->value.dib.top_down) y=bitmap->value.dib.height-1-y;
    return bitmap->value.dib.pixels+y*bitmap->value.dib.width;
}

static gdi_object *surface(GDIHANDLE context)
{
    gdi_object *dc=lookup(context,GDI_DC);
    return dc ? lookup(dc->value.dc.dib,GDI_DIB) : 0;
}

static uint32_t *pixel(GDIHANDLE context,int32_t x,int32_t y)
{
    gdi_object *dib=surface(context);
    if (!dib || (uint32_t)x>=dib->value.dib.width || (uint32_t)y>=dib->value.dib.height) return 0;
    return row(dib,(uint32_t)y)+x;
}

/* COLORREF stores red in the low byte. A BI_RGB DIB stores blue first. */
static uint32_t swap_red_blue(uint32_t color)
{
    return ((color&255u)<<16)|(color&0xff00u)|((color>>16)&255u);
}

GDICOLOR REDE_GDI_CALL GetPixel(GDIHANDLE h,int32_t x,int32_t y)
{
    uint32_t *p=pixel(h,x,y);
    return p ? swap_red_blue(*p) : GDI_CLR_INVALID;
}

int REDE_GDI_CALL RedeSetClipRect(GDIHANDLE h,const GDI_RECT *r)
{
    gdi_object *dc=lookup(h,GDI_DC);
    if (!dc) return 0;
    dc->value.dc.clipped=r!=0;
    if (r) dc->value.dc.clip=*r;
    return 1;
}

GDICOLOR REDE_GDI_CALL SetPixel(GDIHANDLE h,int32_t x,int32_t y,GDICOLOR color)
{
    uint32_t *p=pixel(h,x,y);
    if (!p) return GDI_CLR_INVALID;
    const gdi_object *dc=lookup(h,GDI_DC);
    const GDI_RECT *r=&dc->value.dc.clip;
    if (dc->value.dc.clipped && (x<r->left || x>=r->right || y<r->top || y>=r->bottom))
        return GDI_CLR_INVALID;
    *p=swap_red_blue(color);
    return color&0xffffffu;
}

typedef struct { int32_t x,y,w,h; int64_t left,top; } gdi_rect;

/* Clip in wide arithmetic so INT32_MIN origins do not overflow. After
 * clipping, destination coordinates and extents fit the selected bitmap. */
static int clip(gdi_rect *r,const gdi_object *dst,const gdi_object *dc)
{
    if (r->w<=0 || r->h<=0) return 0;
    int64_t right=(int64_t)r->x+r->w, bottom=(int64_t)r->y+r->h;
    int32_t x=r->x<0 ? 0 : r->x, y=r->y<0 ? 0 : r->y;
    if (right>dst->value.dib.width) right=dst->value.dib.width;
    if (bottom>dst->value.dib.height) bottom=dst->value.dib.height;
    if (dc->value.dc.clipped) {
        const GDI_RECT *c=&dc->value.dc.clip;
        if (x<c->left) x=c->left;
        if (y<c->top) y=c->top;
        if (right>c->right) right=c->right;
        if (bottom>c->bottom) bottom=c->bottom;
    }
    if (right<=x || bottom<=y) return 0;
    r->left=(int64_t)x-r->x; r->top=(int64_t)y-r->y;
    r->x=x; r->y=y;
    r->w=(int32_t)right-x; r->h=(int32_t)bottom-y;
    return 1;
}

int REDE_GDI_CALL BitBlt(GDIHANDLE dest,int32_t dx,int32_t dy,int32_t w,int32_t h,
    GDIHANDLE source,int32_t sx,int32_t sy,uint32_t operation)
{
    gdi_object *dst=surface(dest),*src=surface(source);
    if (!dst || !src || operation!=GDI_SRCCOPY || w<0 || h<0) return 0;
    gdi_rect r={dx,dy,w,h,0,0};
    if (!clip(&r,dst,lookup(dest,GDI_DC))) return 1;
    int64_t x=(int64_t)sx+r.left,y=(int64_t)sy+r.top;
    if (x<0 || y<0 || x+r.w>src->value.dib.width || y+r.h>src->value.dib.height) return 0;
    for (int32_t i=0; i<r.h; ++i) {
        int32_t j=src==dst && r.y>y ? r.h-1-i : i;
        uint32_t *to=row(dst,(uint32_t)(r.y+j))+r.x;
        uint32_t *from=row(src,(uint32_t)y+j)+(uint32_t)x;
        if (src==dst && r.x>x)
            for (int32_t k=r.w; k>0; --k) to[k-1]=from[k-1];
        else
            for (int32_t k=0; k<r.w; ++k) to[k]=from[k];
    }
    return 1;
}

int REDE_GDI_CALL PatBlt(GDIHANDLE dest,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t operation)
{
    gdi_object *dst=surface(dest),*dc=lookup(dest,GDI_DC);
    if (!dst || !dc || operation!=GDI_PATCOPY || w<0 || h<0) return 0;
    gdi_object *brush=lookup(dc->value.dc.brush,GDI_BRUSH);
    uint32_t color=brush ? swap_red_blue(brush->value.brush) : 0xffffffu;
    gdi_rect r={x,y,w,h,0,0};
    if (!clip(&r,dst,dc)) return 1;
    for (int32_t j=0; j<r.h; ++j) {
        uint32_t *to=row(dst,(uint32_t)(r.y+j))+r.x;
        for (int32_t i=0; i<r.w; ++i) to[i]=color;
    }
    return 1;
}
