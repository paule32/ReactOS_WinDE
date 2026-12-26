#define REDE_DISPLAY350
#define APP160_ROLE 10
#include "../src/userland/win32/apps160.c"
#include "../src/drivers/video/video_control351.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
void *VirtualAlloc(void *a,uint32_t size,uint32_t type,uint32_t protection)
{ (void)a; (void)type; (void)protection; return calloc(1,size); }
int VirtualFree(void *a,uint32_t size,uint32_t type)
{ (void)size; (void)type; free(a); return 1; }
int MessageBoxA(uint32_t owner,const char *text,const char *caption,uint32_t type)
{ (void)owner; (void)text; (void)caption; (void)type; return IDOK; }
static video351_catalog modes={
    .size=sizeof(video351_catalog),.abi=V351_ABI,.backend=2,
    .flags=V351_SWITCH,.count=2,.adapter=~0u,
    .modes={{1,800,600,16,1600,V351_RGB565},{2,1024,768,32,4096,V351_XRGB8888}}
};
static unsigned now351,save_count351,revision351;
static vs297_config persisted351;
static int query(void *ctx,video351_catalog *out){(void)ctx;*out=modes;return 0;}
static int set(void *ctx,const video351_mode *m){
    (void)ctx;
    for(unsigned i=0;i<modes.count;i++)if(v351_mode_eq(m,&modes.modes[i])){modes.active=i;return 0;}
    return -1;
}
static video351_control control={.query=query,.set=set};
uint32_t RedeFsCall(rede_request54 *r){
    assert(r->version==REDE54_ABI);
    if(r->op==R54_GRAPHICS_GET350||r->op==R54_GRAPHICS_SET350){
        assert(r->length==sizeof(vs297_config));
        vs297_config *v=(vs297_config*)(uintptr_t)r->buffer;
        if(r->op==R54_GRAPHICS_GET350){*v=persisted351;r->offset=revision351;}
        else{assert(r->offset==revision351);persisted351=*v;r->offset=++revision351;save_count351++;}
        return 0;
    }
    assert(r->length==sizeof(video351_view));
    if(r->op==R54_VIDEO_BEGIN351)r->result=v351_begin(&control,1,now351,r->offset,r->flags);
    else if(r->op==R54_VIDEO_CANCEL351||r->op==R54_VIDEO_CONFIRM351)
        r->result=v351_finish(&control,1,r->offset,now351,r->op==R54_VIDEO_CONFIRM351);
    else assert(r->op==R54_VIDEO_QUERY351);
    v351_view(&control,1,now351,(video351_view*)(uintptr_t)r->buffer);
    return 0;
}
static display358_request wire;
static void ev(unsigned op,unsigned key){
    wire.panel.version=PANEL159_ABI;wire.panel.kind=10;wire.panel.op=op;wire.panel.a=key;assert(!panel_entry159(&wire.panel));
}
static void mouse354(unsigned control,unsigned now)
{
    wire.panel.b=now;
    ev(2,control);
    wire.panel.b=0;
}

static void test_tabs354(void)
{
    assert(wire.panel.help==1 && wire.panel.focus==D354_SETTINGS);
    mouse354(D356_DEPTH,0);
    assert(wire.panel.selected==1);
    mouse354(D356_DEPTH_FIRST+2,0);
    assert(!wire.panel.selected && draft350.bpp==32 && !save_count351);
    mouse354(D356_DEPTH,0);
    mouse354(D356_DISMISS,0);
    assert(!wire.panel.selected && draft350.bpp==32);
    mouse354(D356_DEPTH,0);
    wire.panel.b=0x48;
    ev(3,0);
    ev(3,0);
    wire.panel.b=0;
    ev(3,13);
    assert(!wire.panel.selected && draft350.bpp==16);
    mouse354(D356_ADVANCED,0);
    assert(wire.panel.adapter==1);
    mouse354(D355_SLIDER+6,0);
    assert(draft350.monitors[0].width==800);
    mouse354(D356_ADVANCED,0);
    assert(wire.panel.adapter==0);
    mouse354(D354_TAB+D354_BACKGROUND,0);
    mouse354(D354_CHOICE+2,0);
    assert(wire.panel.available==2 && !save_count351);
    mouse354(D354_COMMAND+'W',0);
    assert(draft350.monitors[0].width==800 && wire.panel.focus==D354_BACKGROUND);
    mouse354(D354_TAB+D354_APPEARANCE,0);
    mouse354(D354_CHOICE+1,0);
    assert(wire.panel.focus==D354_APPEARANCE && wire.panel.available==1);
    wire.panel.b=0x4b;
    ev(3,0);
    wire.panel.b=0;
    assert(wire.panel.focus==D354_SAVER);
    mouse354(D354_CHOICE+1,100);
    mouse354(D354_WAIT_MORE,100);
    mouse354(D354_PREVIEW,100);
    assert(wire.panel.selected==1 && !strcmp(wire.panel.fields[0],"2 min"));
    wire.panel.b=141;
    ev(1,0);
    wire.panel.b=0;
    assert(wire.panel.adapter==0 && wire.panel.fields[3][0]=='1');
    ev(3,9);
    assert(wire.panel.focus==D354_APPEARANCE && wire.panel.available==1 && !playing354);
    ev(3,'1');
    assert(wire.panel.focus==D354_BACKGROUND && wire.panel.available==2);
    mouse354(D354_TAB+D354_SETTINGS,0);
    assert(wire.panel.focus==D354_SETTINGS && !strcmp(wire.panel.fields[1],"800 x 600"));
    assert(wire.panel.fields[1][14]=='1');
    mouse354(D355_SLIDER+6,0);
    assert(draft350.monitors[0].width==1920 && draft350.monitors[0].height==1080);
    assert(wire.panel.fields[1][14]=='6' && !save_count351 && modes.active==0);
    mouse354(D355_SLIDER+1,0);
    assert(draft350.monitors[0].width==800);
    mouse354(D354_COMMAND+'S',0);
    assert(wire.panel.mode==1 && !save_count351);
    mouse354(D354_TAB,0);
    assert(wire.panel.focus==D354_SETTINGS && wire.panel.mode==1);
    mouse354(D355_SLIDER+6,0);
    assert(draft350.monitors[0].width==800 && wire.panel.mode==1);
    mouse354(D354_COMMAND+27,0);
    assert(!wire.panel.mode && !save_count351);
}

int main(void){
    persisted351=display350_default();
    ev(0,0);assert(strstr(wire.panel.lines[10],"Verified modes: 2"));
    test_tabs354();
    ev(3,'M');assert(draft350.monitors[0].width==1024&&draft350.bpp==32);
    mouse354(D354_COMMAND+'V',0);assert(modes.active==1&&strstr(wire.panel.lines[11],"15 s"));
    now351=100;ev(1,0);assert(strstr(wire.panel.lines[11],"14 s"));
    ev(3,'S');assert(!save_count351&&owned351); /* no registry write in trial */
    mouse354(D354_COMMAND+27,0);assert(!owned351&&modes.active==0&&strstr(wire.panel.status,"restored"));
    ev(3,'V');now351+=1500;ev(1,0);assert(!owned351&&modes.active==0&&strstr(wire.panel.status,"expired"));
    ev(3,'V');ev(3,13);assert(modes.active==1&&!owned351&&!save_count351);
    ev(3,'S');ev(3,13);assert(save_count351==1&&persisted351.bpp==32);
    ev(3,'M');assert(draft350.bpp==16);ev(3,'V');assert(modes.active==0);
    ev(3,27);assert(modes.active==1&&save_count351==1);
    puts("Project351: DISPLAY.EXE driver-mode selection, live-mock countdown, confirm, cancel, expiry and independent save OK");
}
