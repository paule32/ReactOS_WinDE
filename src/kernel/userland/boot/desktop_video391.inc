#include "../../../drivers/video/monitor_edid.h"

/* The Bochs adapter owns a virtual display. Restrict its modes to the
 * RGB565 output sizes handled by the compositor's scanout scaler. */
static const struct { unsigned width,height; } bochs_resolutions391[]={
    {800,600},{1024,768},{1280,720},{1280,1024},{1600,900},{1920,1080}
};

static const bochs264_service *boot_video_driver391(boot_env50 *e)
{
    if(!boot_kmods || !e->video_prepare391 || e->video_prepare391(0)) return 0;
    const bochs264_service *driver=kmod_service_acquire91(&boot_kmods->broker,BOCHS263_SERVICE);
    if(!driver) return 0;
    if(driver->size==sizeof(*driver) && driver->abi==BOCHS264_ABI &&
       driver->get_mode && driver->get_caps && driver->set_mode) return driver;
    (void)kmod_service_release91(&boot_kmods->broker,BOCHS263_SERVICE);
    return 0;
}

static int boot_video_query351(void *ctx,video351_catalog *out)
{
    boot_env50 *e=ctx;
    if(!e->video_catalog351 || e->video_catalog351(out)) return -1;
    if(e->monitor_edid391) monitor_edid_name(e->monitor_edid391,out->monitor_name);
    const bochs264_service *driver=boot_video_driver391(e);
    if(!driver) return out->modes[0].width==800?0:-1;
    bochs264_mode live={.size=sizeof(live)};
    bochs264_caps caps={.size=sizeof(caps)};
    int ok=!driver->get_caps(&caps) && caps.dispi==0xb0c5 &&
        !driver->get_mode(&live) && (live.enable&0x41)==0x41 &&
        !(live.enable&~0xc1u) && live.bpp==16 && live.virtual_width==live.width &&
        live.virtual_height>=live.height && !live.x && !live.y;
    (void)kmod_service_release91(&boot_kmods->broker,BOCHS263_SERVICE);
    if(!ok || live.width!=out->modes[0].width || live.height!=out->modes[0].height)
        return out->modes[0].width==800?0:-1;
    unsigned count=0,active=V351_MAX;
    for(unsigned i=0;i<sizeof bochs_resolutions391/sizeof bochs_resolutions391[0];++i){
        unsigned w=bochs_resolutions391[i].width,h=bochs_resolutions391[i].height;
        if(w*h*2u>caps.vram_bytes) continue;
        if(w==live.width && h==live.height) active=count;
        ++count;
    }
    if(active==V351_MAX) return 0;
    out->backend=V351_BOCHS;
    out->flags=count>1?V351_SWITCH:0;
    out->count=count;
    out->active=active;
    count=0;
    for(unsigned i=0;i<sizeof bochs_resolutions391/sizeof bochs_resolutions391[0];++i){
        unsigned w=bochs_resolutions391[i].width,h=bochs_resolutions391[i].height;
        if(w*h*2u<=caps.vram_bytes)
            out->modes[count++]=(video351_mode){i+1,w,h,16,w*2u,V351_RGB565};
    }
    return 0;
}

static int boot_video_set391(void *ctx,const video351_mode *mode)
{
    boot_env50 *e=ctx;
    if(!mode->id || mode->id>sizeof bochs_resolutions391/sizeof bochs_resolutions391[0])
        return -1;
    unsigned n=mode->id-1,w=bochs_resolutions391[n].width,h=bochs_resolutions391[n].height;
    if(mode->width!=w || mode->height!=h || mode->bpp!=16 || mode->pitch!=2*w ||
       mode->format!=V351_RGB565) return -1;
    const bochs264_service *driver=boot_video_driver391(e);
    if(!driver) return -1;
    bochs264_caps caps={.size=sizeof(caps)};
    int result=-1;
    if(!driver->get_caps(&caps) && caps.dispi==0xb0c5 &&
       w*h*2u<=caps.vram_bytes && !e->video_prepare391(w*h*2u)){
        bochs264_mode next={sizeof(next),w,h,16,0x41,w,h,0,0};
        result=driver->set_mode(&next);
        if(!result) e->video_bind391(w,h);
    }
    (void)kmod_service_release91(&boot_kmods->broker,BOCHS263_SERVICE);
    return result;
}

static void boot_video_init351(shell_state54 *s)
{
    s->service.video351=(video351_control){.ctx=s->env,.query=boot_video_query351,
        .set=boot_video_set391};
    s->service.video_ticks351=s->env->ticks;
}

static int boot_video_reset391(shell_state54 *s)
{
    video351_control *control=&s->service.video351;
    v351_drop(control,0);
    if(!control->query) return 1;
    video351_catalog catalog={0};
    if(boot_video_query351(s->env,&catalog) || catalog.backend!=V351_BOCHS)
        return control->state!=V351_FAULT;
    if(catalog.active==0) return 1;
    return !boot_video_set391(s->env,&catalog.modes[0]);
}
