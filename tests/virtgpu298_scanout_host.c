#include <assert.h>
#include "../src/drivers/video/virtgpu298_scanout.h"
static _Alignas(4096) unsigned char mem[2][4096];static unsigned next,freed;
static int alloc(void *ctx,unsigned n,vg288_dma *m){(void)ctx;if(n>4096||next>=2)return -1;*m=(vg288_dma){mem[next],0x100000+next*4096,4096};next++;return 0;}
static void release(void *ctx,vg288_dma *m){(void)ctx;(void)m;freed++;}
int main(void){unsigned resp[102]={VG289_OK_DISPLAY};vg298_display d[16];resp[8]=16;resp[9]=16;resp[10]=1;resp[14]=16;resp[15]=16;resp[16]=1;
 assert(vg298_displays(resp,407,d)==-1);assert(!vg298_displays(resp,408,d));assert(d[1].enabled==1);
 vg298_context c={0};vg288_ops ops={0,alloc,release};assert(!vg298_reserve(&c,0,&d[0],&ops));assert(!vg298_reserve(&c,1,&d[1],&ops));assert(c.slots[0].resource.id==1&&c.slots[1].resource.id==2);assert(vg298_reserve(&c,0,&d[0],&ops)==-1);
 vm293_monitor m={-16,0,16,16,7,1,0};vg289_rect local;assert(vg298_dirty(&c,7,&m,(vm293_rect){-8,2,8,10},&local)==1);assert(local.x==8&&local.y==2&&local.w==8&&local.h==8);assert(vg298_dirty(&c,7,&m,(vm293_rect){0,0,8,8},&local)==0);
 assert(vg298_release(&c,1,&ops,0)==-1);assert(!vg290_commit(&c.slots[1].resource,VG289_CREATE,0));assert(vg298_release(&c,1,&ops,1)==-1);assert(!vg290_commit(&c.slots[1].resource,VG289_UNREF,0));assert(!vg298_release(&c,1,&ops,1));assert(freed==1);return 0;}
