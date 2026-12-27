#include "../src/userland/win32/mdi240.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

uint32_t panel_entry159(panel159_wire *);

static int allocations;
void *VirtualAlloc(void *address,uint32_t size,uint32_t type,uint32_t protect)
{
    assert(address==0 && type==0x3000 && protect==4);
    void *p=calloc(1,size);
    if(p) ++allocations;
    return p;
}
int VirtualFree(void *p,uint32_t size,uint32_t type)
{
    assert(p && !size && type==0x8000 && allocations>0);
    free(p);
    --allocations;
    return 1;
}

static mdi240 wire;
static void event(unsigned op,unsigned a,unsigned b)
{
    wire.panel.version=PANEL159_ABI;
    wire.panel.kind=HOSTWIN357;
    wire.panel.op=op;
    wire.panel.a=a;
    wire.panel.b=b;
    assert(panel_entry159(&wire.panel)==0);
    if (op!=7 && !wire.panel.mode) assert(wire.count==1 && wire.items[0].style==3 && wire.panel.adapter);
}
static unsigned checksum(void)
{
    const uint16_t *p=(const uint16_t *)(uintptr_t)wire.panel.adapter;
    unsigned h=0;
    for (unsigned y=24;y<wire.items[0].h+24u;++y)
        for (unsigned x=4;x<wire.items[0].w+4u;++x)
            h=h*31+p[440*y+x];
    return h;
}
int main(void)
{
    event(0,0,0);
    event(1,440,300);
    assert(wire.items[0].w==432 && wire.items[0].h==272);
    unsigned initial=checksum();
    event(MDI_KEY,'a',0x1e);
    assert(checksum()!=initial);
    event(MDI_KEY,8,0x0e);
    assert(checksum()==initial);
    event(MDI_KEY,0,0x11e);
    event(MDI_DOWN,(116u<<16)|25u,0); /* CheckBox within client. */
    assert(wire.panel.focus==1);
    event(MDI_MOVE,(118u<<16)|26u,0);
    assert(wire.panel.focus==1 && wire.panel.fields[0][0]);
    event(MDI_UP,(118u<<16)|26u,0);
    assert(!wire.panel.focus && checksum()!=initial);
    /* The desktop sends right-button presses through MDI_DOWN with b=-1.
     * Closed rasters produce no damage, and a wheel on an open list does. */
    event(MDI_DOWN,(88u<<16)|28u,UINT32_MAX);
    assert(wire.panel.selected && !wire.panel.focus);
    event(MDI_KEY,27,1);
    assert(wire.panel.selected);
    event(MDI_DOWN,(151u<<16)|315u,0);
    event(MDI_UP,(151u<<16)|315u,0);
    event(MDI_WHEEL,(uint32_t)-2,(181u<<16)|188u);
    assert(wire.panel.available>>16==166 && wire.panel.selected>>16==287);
    event(MDI_DOWN,UINT32_MAX,0);
    assert(wire.panel.mode==1 && !wire.panel.selected && !wire.count);
    event(7,0,0);
    assert(!allocations);
    puts("Project 357: catalog app event adapter paints its client and forwards real panel event shapes");
}
