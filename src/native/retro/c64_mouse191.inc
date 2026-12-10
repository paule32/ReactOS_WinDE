/* Stage 191: cursor-free RGB565 scene is the back buffer in bitmap mode.
 * Pointer is a front-buffer overlay; no VIC RAM, sprite or color RAM changes. */
/* Stage 192 fix 1: the pointer lives in VIC pixels, not VESA pixels.
 * Every logical pixel (including the outline) occupies a 2x2 host block. */
#define C64_SCALE192 2
#define C64_WIDTH192 (C64_COLS*8)
#define C64_HEIGHT192 (C64_ROWS*8)
#define C64_LPW192 12
#define C64_LPH192 16
#define C64_PW191 (C64_LPW192*C64_SCALE192)
#define C64_PH191 (C64_LPH192*C64_SCALE192)
#define C64_RIGHT191 (C64_X + C64_WIDTH192*C64_SCALE192)
#define C64_BOTTOM191 (C64_Y + C64_HEIGHT192*C64_SCALE192)
#define C64_MOUSE_X192 (C64_X+c64_mx191*C64_SCALE192)
#define C64_MOUSE_Y192 (C64_Y+c64_my191*C64_SCALE192)
static int c64_mx191, c64_my191, c64_rx191, c64_ry191, c64_mouse_drawn191;
static const u16 c64_pointer191[C64_LPH192] = {
    0x8000,0xc000,0xe000,0xf000,0xf800,0xfc00,0xfe00,0xff00,
    0xff80,0xffc0,0xfe00,0xde00,0x8f00,0x0f00,0x0780,0x0300
};
static int c64_graphics191(void) { return !!(vic[17] & 32u); }
static int c64_limit191(int n,int lo,int hi)
{
    return n<lo?lo:n>hi?hi:n;
}
static void c64_mouse_reset191(void)
{
    c64_mx191=C64_WIDTH192/2; c64_my191=C64_HEIGHT192/2;
    c64_rx191=c64_ry191=c64_mouse_drawn191=0;
}
static int c64_pointer_bit191(int x,int y)
{
    return x>=0 && x<C64_LPW192 && y>=0 && y<C64_LPH192 &&
           (c64_pointer191[y] & (0x8000u>>x));
}
/* Compose each dirty rectangle straight from the clean back buffer. The
 * mouse is never written to scene, so moving cannot leave trails. */
static void c64_mouse_blit191(int x,int y,int w,int h,int overlay)
{
    int right=c64_limit191(x+w,C64_X,C64_RIGHT191);
    int bottom=c64_limit191(y+h,C64_Y,C64_BOTTOM191);
    for(int py=c64_limit191(y,C64_Y,C64_BOTTOM191);py<bottom;py++)
        for(int px=c64_limit191(x,C64_X,C64_RIGHT191);px<right;px++) {
            u16 color=scene[py*W+px];
            int i=px-C64_MOUSE_X192,j=py-C64_MOUSE_Y192;
            if(overlay && i>=0 && j>=0 && i<C64_PW191 && j<C64_PH191 &&
               c64_pointer_bit191(i/C64_SCALE192,j/C64_SCALE192)) {
                i/=C64_SCALE192; j/=C64_SCALE192;
                int inner=c64_pointer_bit191(i-1,j)&&c64_pointer_bit191(i+1,j)&&
                          c64_pointer_bit191(i,j-1)&&c64_pointer_bit191(i,j+1);
                color=inner?WHITE:BLACK;
            }
            screen[(u32)py*stride+px]=color;
        }
}
static void c64_mouse_erase191(void)
{
    if(!c64_mouse_drawn191) return;
    c64_mouse_blit191(C64_MOUSE_X192,C64_MOUSE_Y192,C64_PW191,C64_PH191,0);
    c64_mouse_drawn191=0;
}
static void c64_mouse_overlay191(void)
{
    c64_mouse_blit191(C64_MOUSE_X192,C64_MOUSE_Y192,C64_PW191,C64_PH191,1);
    c64_mouse_drawn191=1;
}
static int c64_mouse_intersects191(int col,int row)
{
    int x=C64_X+col*16,y=C64_Y+row*16;
    return x<C64_MOUSE_X192+C64_PW191 && x+16>C64_MOUSE_X192 &&
           y<C64_MOUSE_Y192+C64_PH191 && y+16>C64_MOUSE_Y192;
}
/* Retain signed sub-cell motion. Discard excess at boundaries, no scroll. */
static int c64_mouse_cell191(int pos,int *rem,int delta,int max)
{
    int value=*rem+c64_limit191(delta,-1024,1024);
    int next=pos+value/16;
    *rem=value%16;
    if(next<0 || (next==0 && *rem<0)) { *rem=0; return 0; }
    if(next>max || (next==max && *rem>0)) { *rem=0; return max; }
    return next;
}
static void c64_mouse_event191(int dx,int dy,int editable)
{
    if(c64_graphics191())
    {
        int lx=c64_limit191(c64_mx191+c64_limit191(dx,-C64_WIDTH192,C64_WIDTH192),0,C64_WIDTH192-1);
        int ly=c64_limit191(c64_my191+c64_limit191(dy,-C64_HEIGHT192,C64_HEIGHT192),0,C64_HEIGHT192-1);
        if(lx==c64_mx191 && ly==c64_my191) return;
        int ox=C64_MOUSE_X192,oy=C64_MOUSE_Y192;
        c64_mx191=lx; c64_my191=ly;
        int x=C64_MOUSE_X192,y=C64_MOUSE_Y192;
        if(c64_mouse_drawn191 && x<ox+C64_PW191 && ox<x+C64_PW191 &&
           y<oy+C64_PH191 && oy<y+C64_PH191) {
            /* Overlap: one composited update, no erase-then-draw flicker. */
            int l=x<ox?x:ox,t=y<oy?y:oy;
            int r=(x>ox?x:ox)+C64_PW191,b=(y>oy?y:oy)+C64_PH191;
            c64_mouse_blit191(l,t,r-l,b-t,1);
        } else {
            if(c64_mouse_drawn191) c64_mouse_blit191(ox,oy,C64_PW191,C64_PH191,0);
            c64_mouse_overlay191();
        }
        c64_mouse_drawn191=1;
        return;
    }
    if(!editable || (!dx && !dy)) return;
    int x=c64_mouse_cell191(c64_cx,&c64_rx191,dx,C64_COLS-1);
    int y=c64_mouse_cell191(c64_cy,&c64_ry191,dy,C64_ROWS-1);
    if(x==c64_cx && y==c64_cy) return;
    c64_mark(c64_cx,c64_cy);
    c64_cx=x; c64_cy=y; c64_pending_wrap=0;
    c64_cursor_on=1;
    c64_mark(x,y);
    c64_present();
}
