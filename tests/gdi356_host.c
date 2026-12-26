#include "../src/userland/gdi32/gdi32.h"
#include "../src/userland/user32/controls356.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned allocations, fail_alloc;
void *VirtualAlloc(void *address,uint32_t size,uint32_t type,uint32_t protect)
{
    assert(!address && type==0x3000 && protect==4);
    if (fail_alloc) return 0;
    void *result=calloc(1,size);
    if (result) ++allocations;
    return result;
}
int VirtualFree(void *address,uint32_t size,uint32_t type)
{
    assert(address && !size && type==0x8000 && allocations);
    free(address);
    --allocations;
    return 1;
}

static GDIHANDLE new_dib(GDIHANDLE dc,int32_t w,int32_t h,void **bits)
{
    GDI_BITMAPINFOHEADER info={0};
    info.size=sizeof info;
    info.width=w;
    info.height=h;
    info.planes=1;
    info.bit_count=32;
    return CreateDIBSection(dc,&info,GDI_DIB_RGB_COLORS,bits,0,0);
}

static void test_gdi(void)
{
    const GDICOLOR red=GDI_RGB(255,0,0), blue=GDI_RGB(0,0,255);
    GDIHANDLE dst=CreateCompatibleDC(0), src=CreateCompatibleDC(dst);
    assert(dst && src && !CreateCompatibleDC(42));
    assert(GetPixel(dst,0,0)==GDI_CLR_INVALID);
    void *dst_bits=0,*src_bits=0;
    GDIHANDLE dest=new_dib(dst,8,4,&dst_bits), source=new_dib(src,8,-4,&src_bits);
    assert(dest && source && dst_bits && src_bits);
    assert(!new_dib(dst,8,INT_MIN,&src_bits) && !src_bits);
    fail_alloc=1;
    assert(!new_dib(dst,8,4,&src_bits) && !src_bits);
    fail_alloc=0;
    GDIHANDLE stock_dest=SelectObject(dst,dest), stock_source=SelectObject(src,source);
    assert(stock_dest && stock_source);
    assert(!SelectObject(dst,source) && !DeleteObject(dest) && !DeleteObject(dst));
    assert(SetPixel(dst,0,0,red)==red && GetPixel(dst,0,0)==red);
    assert(((uint32_t*)dst_bits)[24]==0xff0000u);
    assert(SetPixel(dst,8,0,red)==GDI_CLR_INVALID);
    for (int rel=0; rel<8; ++rel)
        assert(SetPixel(src,rel,0,GDI_RGB(rel,6,9))==GDI_RGB(rel,6,9));
    assert(BitBlt(dst,-2,0,8,1,src,0,0,GDI_SRCCOPY));
    assert(GetPixel(dst,0,0)==GDI_RGB(2,6,9));
    assert(GetPixel(dst,5,0)==GDI_RGB(7,6,9));
    assert(!BitBlt(dst,0,0,8,1,src,1,0,GDI_SRCCOPY));
    assert(!BitBlt(dst,0,0,8,1,src,0,0,GDI_PATCOPY));
    assert(BitBlt(src,1,0,7,1,src,0,0,GDI_SRCCOPY));
    assert(GetPixel(src,1,0)==GDI_RGB(0,6,9));
    assert(GetPixel(src,7,0)==GDI_RGB(6,6,9));
    SetPixel(dst,0,1,blue);
    assert(BitBlt(dst,0,1,8,3,dst,0,0,GDI_SRCCOPY));
    assert(GetPixel(dst,0,1)==GDI_RGB(2,6,9));
    assert(GetPixel(dst,0,2)==blue);
    assert(BitBlt(dst,INT_MIN,INT_MAX,8,1,src,0,0,GDI_SRCCOPY));
    GDIHANDLE brush=CreateSolidBrush(red);
    GDIHANDLE stock_brush=SelectObject(dst,brush);
    assert(stock_brush && SelectObject(src,brush) && !DeleteObject(brush));
    assert(PatBlt(dst,6,2,4,4,GDI_PATCOPY) && GetPixel(dst,7,3)==red);
    assert(SelectObject(dst,stock_brush)==brush && !DeleteObject(brush));
    assert(SelectObject(dst,stock_dest)==dest && DeleteObject(dest));
    assert(!SelectObject(dst,dest));
    assert(DeleteDC(src) && DeleteObject(source) && DeleteObject(brush));
    assert(DeleteDC(dst) && !allocations);
}

static void test_user32(void)
{
    GDIHANDLE dc=CreateCompatibleDC(0);
    void *bits=0;
    GDIHANDLE bitmap=new_dib(dc,160,-140,&bits);
    assert(bits && SelectObject(dc,bitmap));
    REDE_CONTROL controls[] = {
        { REDE_BUTTON, 1, 0, 10,10,60,22, "Anwenden" },
        { REDE_EDIT, 2, 0, 10,38,120,23, "Hosttest" },
        { REDE_CHECKBOX, 3, REDE_CONTROL_SELECTED, 10,68,100,20, "Aktiv" },
        { REDE_TAB, 4, REDE_CONTROL_SELECTED, 10,96,60,23, "Anzeige" },
        { REDE_TAB, 5, REDE_CONTROL_DISABLED, 72,96,60,23, "Gesperrt" },
    };
    GDICOLOR white=GDI_RGB(255,255,255), paper=GDI_RGB(210,214,220);
    GDIHANDLE brush=CreateSolidBrush(GDI_RGB(1,2,3));
    assert(SelectObject(dc,brush));
    assert(RedeDrawControls(dc,controls,5));
    assert(GetPixel(dc,20,10)==white && GetPixel(dc,11,11)==paper);
    assert(GetPixel(dc,11,39)==white);
    assert(GetPixel(dc,16,79)==GDI_RGB(22,28,40));
    assert(GetPixel(dc,13,100)==GDI_RGB(0,103,112));
    assert(RedeHitTestControls(controls,5,69,31)==1);
    assert(RedeHitTestControls(controls,5,70,31)==0);
    assert(RedeHitTestControls(controls,5,125,106)==0);
    assert(RedeHitTestControls(controls,5,30,106)==4);
    assert(PatBlt(dc,0,0,1,1,GDI_PATCOPY) && GetPixel(dc,0,0)==GDI_RGB(1,2,3));
    controls[0].w=INT_MAX;
    assert(!RedeDrawControls(dc,controls,5));
    assert(!RedeHitTestControls(controls,5,10,10));
    assert(DeleteDC(dc) && DeleteObject(bitmap) && DeleteObject(brush));
    assert(!allocations);
}

int main(void)
{
    test_gdi();
    test_user32();
    puts("Project 356: GDI32 DCs, DIBs, brush and copy operations, USER32 control faces and hit tests OK");
}
