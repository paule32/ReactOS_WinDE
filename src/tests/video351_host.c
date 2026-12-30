#include "../drivers/video/monitor_edid.h"
/* Real supervisor transport plus deterministic mock mode backend.
 * No host graphics hardware is touched. */
#define main storage_main351
#include "storage115_host.c"
#undef main
typedef struct {
    video351_catalog cat;
    unsigned sets,fail_switch,fail_restore,fail_query,wrong_readback;
} fake351;
static video351_catalog catalog351(void){
    return (video351_catalog){.size=sizeof(video351_catalog),.abi=V351_ABI,
        .backend=2,.flags=V351_SWITCH,.count=2,.active=0,.adapter=0x1000,
        .modes={{1,800,600,16,1600,V351_RGB565},{2,1024,768,32,4096,V351_XRGB8888}}};
}
static int query351(void *ctx,video351_catalog *out){
    fake351 *f=ctx;if(f->fail_query)return -1;
    *out=f->cat;return 0;
}
static int set351(void *ctx,const video351_mode *mode){
    fake351 *f=ctx;f->sets++;
    if(mode->id==1&&f->fail_restore)return -1;
    if(mode->id==2&&f->wrong_readback)return 0;
    for(unsigned i=0;i<f->cat.count;i++)if(v351_mode_eq(mode,&f->cat.modes[i])){
        f->cat.active=i;
        if(mode->id==2&&f->fail_switch)return -1; /* partial write */
        if(mode->id==1)f->fail_query=0;
        return 0;
    }
    return -1;
}
static void monitor_edid391(void)
{
    uint8_t edid[128]={0,255,255,255,255,255,255,0};
    char name[16];
    edid[18]=1;
    edid[57]=0xfc;
    memcpy(edid+59,"Test Monitor\n",13);
    for(unsigned i=0;i<127;++i) edid[127]-=edid[i];
    monitor_edid_name(edid,name);
    assert(!strcmp(name,"Test Monitor"));
    ++edid[99];
    monitor_edid_name(edid,name);
    assert(!name[0]);
    --edid[99];
    --edid[57];
    ++edid[127];
    monitor_edid_name(edid,name);
    assert(!name[0]);
}
static void transactions351(void){
    fake351 f={.cat=catalog351()};
    video351_control c={.ctx=&f,.query=query351,.set=set351};video351_view v;
    v351_view(&c,7,0,&v);assert(v351_catalog_valid(&v.catalog)&&v.catalog.count==2);
    unsigned gen=v.generation;
    assert(v351_begin(&c,7,0,gen+1,1)==V351_STALE&&!f.sets);
    assert(v351_begin(&c,7,0,gen,2)==V351_INVALID&&!f.sets);
    assert(v351_begin(&c,7,0,gen,0)==V351_SAME&&!f.sets);
    assert(v351_begin(&c,7,0,gen,1)==V351_OK&&f.cat.active==1);
    v351_view(&c,7,100,&v);assert(v.owned&&v.token&&v.remaining==V351_TIMEOUT-100);
    uint32_t token=v.token;
    v351_view(&c,8,100,&v);assert(!v.owned&&!v.token&&v.state==V351_TRIAL);
    assert(v351_begin(&c,8,100,c.generation,0)==V351_BUSY);
    assert(v351_finish(&c,8,token,100,1)==V351_NOT_OWNER);
    assert(v351_finish(&c,7,token+1,100,1)==V351_STALE);
    assert(v351_finish(&c,7,token,100,0)==V351_CANCELLED&&f.cat.active==0);
    uint32_t start=0xffffff00u;
    assert(v351_begin(&c,7,start,c.generation,1)==V351_OK);
    assert(v351_poll(&c,start+V351_TIMEOUT-1)==V351_OK&&f.cat.active==1);
    assert(v351_poll(&c,start+V351_TIMEOUT)==V351_EXPIRED&&f.cat.active==0);
    assert(v351_begin(&c,7,2000,c.generation,1)==V351_OK);
    assert(v351_finish(&c,7,c.token,2001,1)==V351_CONFIRMED&&f.cat.active==1);
    assert(v351_begin(&c,7,2002,c.generation,0)==V351_OK);
    v351_drop(&c,8);assert(f.cat.active==0&&c.state==V351_TRIAL);
    v351_drop(&c,7);assert(f.cat.active==1&&c.state==V351_IDLE);
    assert(v351_begin(&c,7,2100,c.generation,0)==V351_OK);
    assert(v351_finish(&c,7,c.token,2101,1)==V351_CONFIRMED);
    f.fail_switch=1;assert(v351_begin(&c,7,2200,c.generation,1)==V351_APPLY_FAILED&&f.cat.active==0);
    f.fail_switch=0;f.wrong_readback=1;
    assert(v351_begin(&c,7,2300,c.generation,1)==V351_APPLY_FAILED&&f.cat.active==0);
    f.wrong_readback=0;
    assert(v351_begin(&c,7,2400,c.generation,1)==V351_OK);
    f.fail_query=1;assert(v351_poll(&c,2401)==V351_LOST&&f.cat.active==0&&!f.fail_query);
    assert(v351_begin(&c,7,2500,c.generation,1)==V351_OK);
    f.fail_restore=1;assert(v351_poll(&c,2500+V351_TIMEOUT)==V351_RECOVERY_FAILED&&c.state==V351_FAULT);
    unsigned calls=f.sets;
    assert(v351_begin(&c,7,2500+V351_TIMEOUT+1,c.generation,0)==V351_RECOVERY_FAILED&&f.sets==calls);
    /* Fixed BIOS provider and malformed capability entries. */
    f.cat=catalog351();f.cat.count=1;f.cat.active=0;f.sets=0;
    c=(video351_control){.ctx=&f,.query=query351};
    v351_view(&c,1,0,&v);assert(v.catalog.count==1&&!(v.catalog.flags&V351_SWITCH));
    assert(v351_begin(&c,1,0,v.generation,0)==V351_SAME&&!f.sets);
    f.cat.count=2;f.cat.modes[1].pitch=1;v351_view(&c,1,0,&v);assert(!v.catalog.count);
    f.cat=catalog351();f.cat.modes[1]=f.cat.modes[0];v351_view(&c,1,0,&v);assert(!v.catalog.count);
}
static uint32_t ticks351;
static const u32 buffer351=0x63100000u;
static void req351(rede_request54 *r,unsigned op351,unsigned offset,unsigned flags){
    op(r,op351);r->buffer=buffer351;r->length=sizeof(video351_view);r->offset=offset;r->flags=flags;
}
static video351_view response351(void){
    video351_view v;assert(ul_copy46(&p,space,buffer351,&v,sizeof v,0));return v;
}
int main(void){
    monitor_edid391();
    transactions351();
    ul_backend b;assert(ul_platform_backend(&p,&b)&&b.create(b.ctx,&space));
    assert(b.map(b.ctx,space,req,0,4096,0xc0000000u));
    assert(b.map(b.ctx,space,buffer351,0,4096,0xc0000000u));
    fake351 f={.cat=catalog351()};
    service.video351=(video351_control){.ctx=&f,.query=query351,.set=set351};
    service.video_ticks351=&ticks351;
    rede_request54 r;req351(&r,R54_VIDEO_QUERY351,0,0);assert(!call(&r));
    video351_view v=response351();assert(v.catalog.count==2);
    unsigned gen=v.generation;
    req351(&r,R54_VIDEO_BEGIN351,gen,1);assert(call(&r)&&!f.sets); /* no privileged scope */
    service.video_ui_space351=space;
    req351(&r,R54_VIDEO_BEGIN351,gen,1);r.buffer=0;assert(call(&r)&&!f.sets);
    req351(&r,R54_VIDEO_BEGIN351,gen,1);r.length--;assert(call(&r)&&!f.sets);
    req351(&r,R54_VIDEO_BEGIN351,gen,1);r.buffer=req;assert(call(&r)&&!f.sets);
    req351(&r,R54_VIDEO_BEGIN351,gen,1);memcpy(r.path,"C:",3);assert(call(&r)&&!f.sets);
    req351(&r,R54_VIDEO_BEGIN351,gen,1);assert(!call(&r)&&r.result==V351_OK&&f.cat.active==1);
    v=response351();assert(v.owned&&v.state==V351_TRIAL);
    service.video_ui_space351=0;req351(&r,R54_VIDEO_CONFIRM351,v.token,0);assert(call(&r));
    ticks351=V351_TIMEOUT;req351(&r,R54_VIDEO_QUERY351,0,0);assert(!call(&r));
    v=response351();assert(v.last==V351_EXPIRED&&v.state==V351_IDLE&&f.cat.active==0);
    service.video_ui_space351=space;
    req351(&r,R54_VIDEO_BEGIN351,v.generation,1);assert(!call(&r));v=response351();
    req351(&r,R54_VIDEO_CONFIRM351,v.token,0);assert(!call(&r)&&r.result==V351_CONFIRMED&&f.cat.active==1);
    puts("Project351: verified catalog, owner/token, stale/invalid, confirmation, timeout wrap, rollback, failure latch and real syscall isolation OK");
}
