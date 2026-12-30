#include "display359_host.h"
#include "../src/drivers/video/video_control351.h"
static video351_catalog modes={
    .size=sizeof(video351_catalog),.abi=V351_ABI,.backend=2,
    .flags=V351_SWITCH,.count=2,.adapter=~0u,
    .modes={{1,800,600,16,1600,V351_RGB565},{2,1024,768,32,4096,V351_XRGB8888}}
};
static unsigned now351,save_count351,revision351,default_count;
static vs297_config persisted351;
static int query(void *ctx,video351_catalog *out){(void)ctx;*out=modes;return 0;}
static int set(void *ctx,const video351_mode *m){
    (void)ctx;
    for(unsigned i=0;i<modes.count;i++)if(v351_mode_eq(m,&modes.modes[i])){modes.active=i;return 0;}
    return -1;
}
static video351_control driver={.query=query,.set=set};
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
    if(r->op==R54_VIDEO_BEGIN351)r->result=v351_begin(&driver,1,now351,r->offset,r->flags);
    else if(r->op==R54_VIDEO_CANCEL351||r->op==R54_VIDEO_CONFIRM351)
        r->result=v351_finish(&driver,1,r->offset,now351,r->op==R54_VIDEO_CONFIRM351);
    else if(r->op==R54_VIDEO_DEFAULT){
        assert(!r->offset && !r->flags && driver.state==V351_IDLE);
        assert(!set(0,&modes.modes[0]));
        ++default_count;
        r->result=V351_DEFAULT_RESTORED;
    }
    else assert(r->op==R54_VIDEO_QUERY351);
    v351_view(&driver,1,now351,(video351_view*)(uintptr_t)r->buffer);
    return 0;
}

int main(void)
{
    persisted351=display350_default();
    event(0,0,0);
    assert(capabilities351.catalog.count==2);
    assert(label_has(MONITOR,"Standard Monitor"));
    strcpy(modes.monitor_name,"Test Monitor");
    display351_poll();
    tick(0);
    assert(label_has(MONITOR,"Test Monitor"));
    key('M',0); assert(draft350.monitors[0].width==1024 && draft350.bpp==32);
    click(50,352); assert(modes.active==1 && view==MODE_TRIAL && label_has(TRIAL_COUNTDOWN,"20 seconds"));
    now351=100; tick(now351); assert(label_has(TRIAL_COUNTDOWN,"19 seconds"));
    key('S',0); assert(!save_count351 && owned351);
    click(150,212); assert(!owned351 && modes.active==0 && status_has("restored"));
    key('V',0); now351+=V351_TIMEOUT-1; tick(now351);
    assert(label_has(TRIAL_COUNTDOWN,"1 second."));
    ++now351; tick(now351);
    assert(!owned351 && modes.active==0 && status_has("expired"));
    key('V',0); click(255,212);
    assert(modes.active==1 && !owned351 && status_has("kept and saved") && !save_count351);
    key('S',0); key(13,0x1c); assert(save_count351==1 && persisted351.bpp==32);
    key('M',0); assert(draft350.bpp==16);
    key('V',0); assert(modes.active==0);
    key(27,1); assert(modes.active==1 && save_count351==1);
    event(7,0,0);
    assert(!test_allocations);
    persisted351=display350_default();
    driver.last=V351_RESTORED;
    event(0,0,0);
    assert(draft350.monitors[0].width==1024 && label_has(DIMENSIONS,"1024 x 768"));
    assert(status_has("Saved display mode restored"));
    click(180,352);
    assert(default_count==1 && modes.active==0 && view==SETTINGS && !owned351);
    assert(label_has(DIMENSIONS,"800 x 600") && label_has(ACTIVE,"800 x 600"));
    assert(status_has("saved mode cleared") && save_count351==1);
    event(7,0,0);
    assert(!test_allocations);
    puts("Project 351: DISPLAY selection, timed trial and default reset OK");
}
