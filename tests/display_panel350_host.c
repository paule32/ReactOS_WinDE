#include "display359_host.h"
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

int main(void)
{
    persisted350=display350_default();
    test_packet.input.pci.count=1;
    test_packet.input.pci.rows[0]=(dev295_record){0,0x11111234,0x03000000,0};
    event(0,0,0);
    assert(draft350.bpp==16 && label_has(ACTIVE,"BIOS 800 x 600"));
    click(300,303);
    assert(view==ADVANCED && label_has(HARDWARE,"1234:1111"));
    click(335,355);
    assert(view==SETTINGS);
    click(50,6);
    click(50,27);
    assert(about_calls==1);
    key(0,0x3b);
    assert(about_calls==2);
    key('V',0); assert(status_has("already the active"));
    key('W',0); key('V',0); assert(status_has("not a verified"));
    key('M',0); assert(draft350.monitors[0].width==800);
    key('w',0); assert(draft350.monitors[0].width==1024);
    key('b',0); assert(draft350.bpp==24);
    key('s',0); assert(!writes350 && view==SAVE_PROMPT);
    key(27,1); assert(!confirm350 && !writes350);
    click(337,350); click(225,350);
    assert(writes350==1 && persisted350.bpp==24);
    key('u',0); assert(draft350.bpp==16);
    key('s',0); key(13,0x1c); assert(writes350==2 && persisted350.bpp==16);
    key('b',0); key('r',0); assert(draft350.bpp==16);
    key('b',0); fail350=1; key('s',0); key(13,0x1c); assert(writes350==2 && !loaded350);
    key('s',0); assert(!confirm350);
    event(7,0,0);
    assert(!test_allocations);
    puts("Project 350: DISPLAY PCI, draft, confirmation, undo, reload and failed save OK");
}
