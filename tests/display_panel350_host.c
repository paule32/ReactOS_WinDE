#define REDE_DISPLAY350
#define APP160_ROLE 10
#include "../src/userland/win32/apps160.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
void *VirtualAlloc(void *a,uint32_t size,uint32_t type,uint32_t protection)
{ (void)a; (void)type; (void)protection; return calloc(1,size); }
int VirtualFree(void *a,uint32_t size,uint32_t type)
{ (void)size; (void)type; free(a); return 1; }
static vs297_config persisted350;
static unsigned writes350,revision350=12,fail350;
uint32_t RedeFsCall(rede_request54 *r){
    assert(r->version==REDE54_ABI);
    if(r->op==R54_VIDEO_QUERY351||r->op==R54_VIDEO_BEGIN351){
        assert(r->length==sizeof(video351_view));
        video351_view *v=(video351_view*)(uintptr_t)r->buffer;
        *v=(video351_view){0};
        v->catalog=(video351_catalog){.size=sizeof(video351_catalog),.abi=V351_ABI,
          .backend=V351_BIOS,.count=1,.adapter=~0u,.modes={{1,800,600,16,1600,V351_RGB565}}};
        v->generation=1;r->result=r->op==R54_VIDEO_QUERY351?V351_OK:V351_SAME;
        return 0;
    }
    assert(r->length==sizeof(vs297_config));
    vs297_config *c=(vs297_config*)(uintptr_t)r->buffer;
    if(r->op==R54_GRAPHICS_GET350){*c=persisted350;r->offset=revision350;r->result=0;return 0;}
    assert(r->op==R54_GRAPHICS_SET350);
    if(fail350||r->offset!=revision350){r->result=2;return REDE54_ERR;}
    persisted350=*c;writes350++;r->offset=++revision350;r->flags=0;return 0;
}
static display358_request wire;
static unsigned about_calls;
int MessageBoxA(uint32_t owner,const char *text,const char *caption,uint32_t type)
{
    assert(owner==wire.panel.slot && strstr(text,"Screen Saver"));
    assert(!strcmp(caption,"About Display Settings") && type==MB_ICONINFORMATION);
    ++about_calls;
    return IDOK;
}
static void event(unsigned op,unsigned key){
    wire.panel.version=PANEL159_ABI;wire.panel.kind=10;wire.panel.op=op;wire.panel.a=key;assert(!panel_entry159(&wire.panel));
}
int main(void){
    persisted350=display350_default();wire.pci.count=1;wire.pci.rows[0]=(dev295_record){0,0x11111234,0x03000000,0};
    event(0,0);assert(strstr(wire.panel.lines[2],"1234:1111"));assert(draft350.bpp==16);
    assert(strstr(wire.panel.lines[1],"BIOS 800 x 600"));assert(strstr(wire.panel.lines[10],"fixed scanout"));
    assert(wire.menu.x==4 && wire.menu.y==23 && wire.menu.width==432 && wire.menu.height==20);
    assert(!strcmp(wire.menu.heading[0],"File") && !strcmp(wire.menu.heading[1],"Help"));
    assert(!strcmp(wire.menu.label[0],"Close") && !strcmp(wire.menu.key[0],"Alt + F4"));
    assert(!strcmp(wire.menu.label[1],"About") && !strcmp(wire.menu.key[1],"F1"));
    assert(wire.menu.command[0]==1 && wire.menu.command[1]==56);
    event(2,390); assert(about_calls==1);
    wire.panel.b=0x3b;
    event(3,0); assert(about_calls==2);
    wire.panel.b=0;
    event(3,'V');assert(strstr(wire.panel.status,"already the active"));
    event(3,'W');event(3,'V');assert(strstr(wire.panel.status,"not a verified"));
    event(3,'M');assert(draft350.monitors[0].width==800);
    event(3,'w');assert(draft350.monitors[0].width==1024);
    event(3,'b');assert(draft350.bpp==24);
    event(3,'s');event(1,0);assert(!writes350&&confirm350);
    event(3,27);assert(!confirm350&&!writes350);
    event(3,'s');event(3,13);assert(writes350==1&&persisted350.bpp==24);
    event(3,'u');assert(draft350.bpp==16);
    event(3,'s');event(3,13);assert(writes350==2&&persisted350.bpp==16);
    event(3,'b');event(3,'r');assert(draft350.bpp==16);
    event(3,'b');fail350=1;event(3,'s');event(3,13);assert(writes350==2&&!loaded350);
    event(3,'s');assert(!confirm350);
    puts("Project350: panel detected PCI ID, draft, confirm/cancel, undo, reload and failed save OK");
}
