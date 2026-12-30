#ifndef REDE_DISPLAY_MODEL350_H
#define REDE_DISPLAY_MODEL350_H
#include "display350.h"
#include "../shell32/fsproxy.h"
#include "../../drivers/video/video_modes351.h"

static unsigned pci_display350, pci_ids350, pci_partial350;
static vs297_config draft350, saved350, previous350;
static unsigned monitor350, generation350, loaded350, confirm350, undo350;
static const char *status350;
static video351_view capabilities351;
static unsigned owned351;
static const char *display351_status(unsigned rc){
    switch(rc){
    case V351_OK:return "Display mode test started";
    case V351_SAME:return "This is already the active mode";
    case V351_STALE:return "Mode list changed; select again";
    case V351_UNSUPPORTED:return "Live switch is not supported by this backend";
    case V351_BUSY:return "Another mode change is in progress";
    case V351_NOT_OWNER:return "This window does not own the mode trial";
    case V351_APPLY_FAILED:return "Switch failed; previous mode verified";
    case V351_CANCELLED:return "Previous mode restored";
    case V351_EXPIRED:return "Time expired; previous mode restored";
    case V351_CONFIRMED:return "Display mode kept and saved";
    case V351_CONFIRMED_UNSAVED:return "Display mode kept for this session; registry save failed";
    case V351_RESTORED:return "Saved display mode restored";
    case V351_SAVED_MODE_UNAVAILABLE:return "Saved display mode unavailable; using the current mode";
    case V351_DEFAULT_RESTORED:return "Default 800 x 600 restored; saved mode cleared";
    case V351_DEFAULT_UNSAVED:return "800 x 600 active; could not clear the saved mode";
    case V351_DEFAULT_UNAVAILABLE:return "The 800 x 600 default mode is unavailable";
    case V351_RECOVERY_FAILED:return "Recovery failed; switching disabled until reboot";
    case V351_LOST:return "Mode changed unexpectedly; previous mode restored";
    default:return "Mode unavailable or invalid";
    }
}
static unsigned display351_call(unsigned op,unsigned offset,unsigned flags){
    rede_request54 r={0};
    r.version=REDE54_ABI;r.op=op;r.offset=offset;r.flags=flags;
    r.buffer=(uint32_t)(uintptr_t)&capabilities351;r.length=sizeof capabilities351;
    if(RedeFsCall(&r)){
        capabilities351=(video351_view){0};
        return V351_UNAVAILABLE;
    }
    if(!v351_catalog_valid(&capabilities351.catalog))capabilities351.catalog=(video351_catalog){0};
    return r.result;
}
/* Only a single matching scanout may be tested. Logical multi-monitor
 * preferences remain separate from actual driver mode requests. */
static unsigned display351_match(void){
    const video351_catalog *c=&capabilities351.catalog;
    const vm293_monitor *m=&draft350.monitors[0];
    if(!v351_catalog_valid(c)||draft350.count!=1||m->adapter!=c->adapter||m->scanout!=c->scanout)
        return V351_MAX;
    for(unsigned i=0;i<c->count;i++)if(m->width==c->modes[i].width&&
        m->height==c->modes[i].height&&draft350.bpp==c->modes[i].bpp)return i;
    return V351_MAX;
}
static int display351_draft(unsigned index)
{
    const video351_catalog *c=&capabilities351.catalog;
    if(index>=c->count || draft350.count!=1) return -1;
    vm293_monitor *m=&draft350.monitors[0];
    m->width=c->modes[index].width;
    m->height=c->modes[index].height;
    m->adapter=c->adapter;
    m->scanout=c->scanout;
    draft350.bpp=c->modes[index].bpp;
    return 0;
}
static void display351_restore_default(void)
{
    unsigned rc=display351_call(R54_VIDEO_DEFAULT,0,0);
    if (rc==V351_DEFAULT_RESTORED || rc==V351_DEFAULT_UNSAVED)
        (void)display351_draft(capabilities351.catalog.active);
    status350=display351_status(rc);
}
static void display351_select(void){
    const video351_catalog *c=&capabilities351.catalog;
    if(!v351_catalog_valid(c)||draft350.count!=1){
        status350="Driver modes require a single logical monitor";return;
    }
    unsigned i=display351_match();
    i=i<c->count?(i+1)%c->count:c->active;
    (void)display351_draft(i);
    status350="Verified driver mode selected; V to test";
}
static void display350_load(void) {
    rede_request54 r={0};
    r.version=REDE54_ABI;r.op=R54_GRAPHICS_GET350;
    r.buffer=(uint32_t)(uintptr_t)&saved350;r.length=sizeof saved350;
    saved350=display350_default();
    loaded350=!RedeFsCall(&r)&&vs297_valid(&saved350);
    if(!loaded350)saved350=display350_default();
    draft350=saved350;generation350=r.offset;monitor350=confirm350=undo350=0;
    status350=loaded350?(r.result?"Default preference (not saved)":"Saved preference loaded"):
        "Registry unavailable; reload with R before saving";
}
static void display350_save(void) {
    rede_request54 r={0};
    confirm350=0;
    if(!loaded350||!vs297_valid(&draft350)){status350="Save refused; reload with R";return;}
    r.version=REDE54_ABI;r.op=R54_GRAPHICS_SET350;r.offset=generation350;
    r.buffer=(uint32_t)(uintptr_t)&draft350;r.length=sizeof draft350;
    if(RedeFsCall(&r)){
        status350=r.result==2?"Registry changed; R to reload":"Save failed; R to reload (verify disk)";
        loaded350=0;return;
    }
    previous350=saved350;undo350=1;saved350=draft350;generation350=r.offset;
    status350=r.flags?"Saved; backup hive needs repair":"Saved preference; hardware unchanged";
}

static void display351_poll(void)
{
    unsigned query=display351_call(R54_VIDEO_QUERY351,0,0);
    if(owned351&&query==V351_OK&&capabilities351.state!=V351_TRIAL)
        status350=display351_status(capabilities351.last);
    owned351=capabilities351.state==V351_TRIAL&&capabilities351.owned;
}

static void display350_command(unsigned key)
{
    if(owned351){
        if(key==13||key==27){
            unsigned rc=display351_call(key==13?R54_VIDEO_CONFIRM351:R54_VIDEO_CANCEL351,capabilities351.token,0);
            status350=display351_status(rc);
            owned351=capabilities351.state==V351_TRIAL&&capabilities351.owned;
        }
    }else if(confirm350){
        if(key==13)display350_save();
        else {confirm350=0;status350="Save cancelled; draft retained";}
    }else if(key=='R')display350_load();
    else if(key=='M')display351_select();
    else if(key=='V'){
        unsigned i=display351_match();
        if(i==V351_MAX)status350="This resolution and color depth cannot be tested";
        else{
            unsigned rc=display351_call(R54_VIDEO_BEGIN351,capabilities351.generation,i);
            status350=display351_status(rc);
            owned351=capabilities351.state==V351_TRIAL&&capabilities351.owned;
        }
    }else if(key=='S'){
        if(loaded350&&vs297_valid(&draft350)){confirm350=1;status350="Enter to save the preference";}
        else status350="Save unavailable; reload with R";
    }else if(key=='U'){
        if(undo350){draft350=previous350;monitor350=0;status350="Previous preference restored as draft; S to save";}
        else status350="No previous save in this window";
    }else if(key=='F'){
        draft350=display350_default();monitor350=0;status350="BIOS defaults in draft; S to save";
    }else if(key=='N'||key=='P'){
        monitor350=key=='N'?(monitor350+1)%draft350.count:(monitor350+draft350.count-1)%draft350.count;
    }else {
        int rc=0;
        switch(key) {
        case 'W': rc=display350_resolution(&draft350,monitor350); break;
        case 'B': draft350.bpp=draft350.bpp==16?24:draft350.bpp==24?32:16; break;
        case 'T': rc=vs297_primary(&draft350,monitor350); break;
        case 'A': case 'D': case 'I': case 'K':
            rc=display350_move(&draft350,monitor350,key=='A'?-100:key=='D'?100:0,key=='I'?-100:key=='K'?100:0);
            break;
        default: return;
        }
        status350=rc?"Change refused (primary or limits)":"Draft changed; S to save";
    }
}
#endif
