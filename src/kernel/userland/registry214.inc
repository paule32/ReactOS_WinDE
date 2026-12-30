#include "../../native/registry214.h"
static u8 registry_scratch214[REG214_SIZE];
static int settings_registry214(ul_shell54 *s,rede_request54 *r,int display){
    u8 *snap=registry_scratch214;u32 seq=0;int which=0;
    int write=r->op==R54_DISPLAY_SET213||r->op==R54_PRINT_SET209;
    if(s->format_pending||(display&&(*r->path||(write&&r->offset>=DISPLAY213_COUNT))))return -1;
    print_settings209 cfg;
    if(write&&!display){reg214_copy(&cfg,r->path,sizeof cfg);if(!psvalid209(&cfg))return -1;}
    if(!s->mounted){rede_request54 q={0};if(mount(s,&q))return -1;}
    int load=reg214_open(&s->fs,snap,&seq,&which);if(load<0)return -1;
    if(write){
        if(display){u8 mode[4];reg214_put(mode,r->offset);if(reg214_set(snap,"DisplayMode",4,mode,4))return -1;}
        else if(reg214_print_set(snap,&cfg))return -1;
        if(reg214_commit(&s->fs,snap,seq,which)<0)return -1;
    }else if(display){u8 *v=reg214_value(snap,"DisplayMode",0);if(!v||reg214_get(v+4)!=4||reg214_get(v+8)!=4||reg214_get(v+44)>=DISPLAY213_COUNT)return -1;r->offset=reg214_get(v+44);}
    else {if(reg214_print_get(snap,&cfg))return -1;reg214_copy(r->path,&cfg,sizeof cfg);}
#if defined(REDE_FREESTANDING) && defined(__i386__)
    /* Keep CM's live values synchronized without overwriting unrelated keys. */
    u8 *live=(u8*)(uintptr_t)0x30000u;u8 *tmp=snap;reg214_copy(tmp+4,live,REG214_CM);reg214_put(tmp,33);
    if(display){u8 mode[4];reg214_put(mode,r->offset);if(!reg214_set(tmp,"DisplayMode",4,mode,4))reg214_copy(live+32*40,tmp+4+32*40,32*108);}
    else if(!reg214_print_set(tmp,&cfg))reg214_copy(live+32*40,tmp+4+32*40,32*108);
#endif
    return 0;
}
static int print_registry209(ul_shell54 *s,rede_request54 *r){return settings_registry214(s,r,0);}
static int display_registry213(ul_shell54 *s,rede_request54 *r){return settings_registry214(s,r,1);}

#include "../../native/registry_blob214.h"
typedef struct {ul_platform43 *p;ul32 space,base;} reg214_user_buffer;
static int reg214_user_read(void *c,u32 off,void *b,u32 n){reg214_user_buffer *u=c;return !ul_copy46(u->p,u->space,u->base+off,b,n,0);}
static int ftp_registry214(ul_shell54 *s,ul_platform43 *p,ul32 space,rede_request54 *r){
    int write=r->op==R54_FTP_SET214;
    if(*r->path||s->format_pending||!r->length||r->length>REG214_BLOB_CAP||
       (write&&r->length==REG214_BLOB_CAP)||!ul_user_range(p,space,r->buffer,r->length,!write))return -1;
    if(!s->mounted){rede_request54 q={0};if(mount(s,&q))return -1;}
    fatfile f;reg214_blob blob;int which=0;
    if(write){
        u32 seq=0;int cmwhich=0;
        int load=reg214_open(&s->fs,registry_scratch214,&seq,&cmwhich);
        if(load<0||(cmwhich&8))return -1;
        if(load==1&&reg214_commit(&s->fs,registry_scratch214,seq,cmwhich)!=0)return -1;
        /* Ensure both CM records exist before extending their files. */
        if(load==0&&(cmwhich&4))return -1;
        reg214_user_buffer u={p,space,r->buffer};int rc=reg214_blob_save(&s->fs,r->length,reg214_user_read,&u);
        if(rc<0)return -1;
        if(!rc){(void)fat_delete(&s->fs,"DBASE      /SHARE   INI");(void)fat_delete(&s->fs,"DBASE      /SHARE   TMP");}
        r->result=r->length;return 0;
    }
    int rc=reg214_blob_load(&s->fs,&f,&blob,&which);
    if(rc==1){r->result=0;return 0;}
    if(rc<0||blob.len>=r->length)return -1;
    if((which&4)&&!(which&8)&&s->fs.write){const char *other=(which&3)==1?REG214_B:REG214_A;
        if(!reg214_blob_commit_one(&s->fs,other,&blob,reg214_blob_source,&f))(void)fat_delete(&s->fs,"DBASE      /SHARE   INI");}
    u8 b[512];for(u32 off=0;off<blob.len;off+=512){u32 n=blob.len-off;if(n>512)n=512;if(reg214_blob_source(&f,off,b,n)||!ul_copy46(p,space,r->buffer+off,b,n,1))return -1;}
    r->result=blob.len;return 0;
}

/* Shutdown requires BOTH copies, not just one successful commit. Never replace
 * two existing invalid hives with defaults as a side effect of power off. */
int ul_registry_flush228(ul_shell54 *s)
{
    u8 *snap=registry_scratch214;u32 seq=0;int which=0;fatfile f;
    if(!s || s->format_pending || s->locked)return 0;
    if(!s->mounted){rede_request54 q={0};if(mount(s,&q))return 0;}
    if(!s->fs.write)return 0;
    int rc=reg214_load(&s->fs,snap,&seq,&which);
    if(rc==-1){
        if(!fat_open(&s->fs,REG214_A,&f)||!fat_open(&s->fs,REG214_B,&f))return 0;
        rc=reg214_open(&s->fs,snap,&seq,&which);
    }
    if(rc<0||(which&8))return 0;
    if(reg214_commit(&s->fs,snap,seq,which)!=0)return 0;
    /* The independent large FTP record must also have two good copies. */
    reg214_blob blob;rc=reg214_blob_load(&s->fs,&f,&blob,&which);
    if(rc<0||(which&8))return 0;
    if(!rc){
        const char *other=(which&3)==1?REG214_B:REG214_A;
        if(reg214_blob_commit_one(&s->fs,other,&blob,reg214_blob_source,&f))return 0;
    }
    return 1;
}

#include "../../native/registry_graphics350.h"
/* Graphics preferences have a separate ABI from the legacy text mode.
 * Like other HKCU preferences these are not hardware-control privileges. */
static int graphics_registry350(ul_shell54 *s,ul_platform43 *p,ul32 space,rede_request54 *r){
    int write=r->op==R54_GRAPHICS_SET350;vs297_config cfg,old;
    if(*r->path||r->length!=DISPLAY350_BYTES||s->format_pending||
       (write&&(s->locked||ul_transfer_busy300(s)))||
       !ul_user_range(p,space,r->buffer,r->length,!write))return -1;
    if(write&&(!ul_copy46(p,space,r->buffer,&cfg,sizeof cfg,0)||!vs297_valid(&cfg)))return -1;
    if(!s->mounted){rede_request54 q={0};if(mount(s,&q))return -1;}
    u8 *snap=registry_scratch214;u32 seq;int which;
    int rc=reg214_load(&s->fs,snap,&seq,&which);
    if(rc==-1){
        fatfile f;
        /* Never replace an existing invalid pair with defaults. */
        if(!fat_open(&s->fs,REG214_A,&f)||!fat_open(&s->fs,REG214_B,&f))return -1;
        rc=reg214_open(&s->fs,snap,&seq,&which);
    }
    if(rc<0||(which&8))return -1;
    int loaded=rg350_get(snap,&old);
    if(loaded<0)return -1;
    if(!write){
        r->offset=seq;r->result=(u32)loaded;r->flags=0;
        return ul_copy46(p,space,r->buffer,&old,sizeof old,1)?0:-1;
    }
    /* Reject stale drafts, even if another registry client changed a
     * different setting. The caller must reload and confirm again. */
    if(r->offset!=seq){r->result=2;return -1;}
    if(s->locked||!s->fs.write||rg350_set(snap,&cfg))return -1;
    rc=reg214_commit(&s->fs,snap,seq,which);
    if(rc<0)return -1;
    r->offset=seq+1;r->result=0;r->flags=rc?1u:0u;
#if defined(REDE_FREESTANDING) && defined(__i386__)
    /* Merge just the graphics values into the live CM view. The persistent
     * snapshot may contain other values that the running kernel owns. */
    u8 *live=(u8*)(uintptr_t)0x30000u;
    reg214_copy(snap+4,live,REG214_CM);reg214_put(snap,33);
    if(!rg350_set(snap,&cfg))
        reg214_copy(live+32*40,snap+4+32*40,32*108);
#endif
    return 0;
}

#include "../../native/registry_import378.h"
static u8 registry_live_stage378[REG214_SIZE];
static int regedit_mount377(ul_shell54 *s)
{
    if (s->format_pending || s->locked || ul_transfer_busy300(s))
        return 0;
#if defined(REDE_FREESTANDING) && defined(REDE_KMOD91) && defined(__i386__)
    ul_ftp_disk_sync370();
#endif
    if (!s->mounted)
    {
        rede_request54 request={0};
        if (mount(s,&request)) return 0;
    }
    return 1;
}

unsigned ul_registry_edit375(ul_shell54 *s, u8 *live, const reg375_edit *edit)
{
    return regedit_mount377(s) ? reg375_store(&s->fs,live,registry_scratch214,edit) : REG375_STORAGE;
}

unsigned ul_registry_manage377(ul_shell54 *s, u8 *live, u32 *next, const reg375_edit *edit)
{
    return regedit_mount377(s) ? reg377_store(&s->fs,live,next,registry_scratch214,registry_live_stage378,edit) :
                               REG375_STORAGE;
}

unsigned ul_registry_import378(ul_shell54 *s, u8 *live, u32 *next, const u8 *data, unsigned size)
{
    return regedit_mount377(s) ? reg378_import(&s->fs,live,next,registry_scratch214,
                                             registry_live_stage378,data,size) : REG378_IO;
}

/* Only a confirmed live mode is eligible at startup. The independent
 * GraphicsConfig values still hold the editor's logical preferences. */
#define VIDEO_MODE_VALUE394 "ConfirmedDesktopMode"
enum { VIDEO_MODE_VERSION394=1, VIDEO_MODE_BYTES394=28 };

static int video_clear_saved(ul_shell54 *s)
{
    u8 *live=s->registry_live336, *snap=registry_scratch214;
    u32 seq;
    int which;
    if (!live || !regedit_mount377(s) || !reg375_load_stage(&s->fs,live,snap,&seq,&which))
        return -1;

    reg214_copy(registry_live_stage378+4,live,REG160_BYTES);
    u8 *memory_value=reg214_value(registry_live_stage378,VIDEO_MODE_VALUE394,0);
    u8 *disk_value=reg214_value(snap,VIDEO_MODE_VALUE394,0);
    if (disk_value) {
        reg214_zero(disk_value,108);
        if (reg214_commit(&s->fs,snap,seq,which)<0) return -1;
    }
    if (memory_value) {
        reg214_zero(memory_value,108);
        reg214_copy(live,registry_live_stage378+4,REG160_BYTES);
    }
    return 0;
}

static unsigned video_mode_index394(const video351_catalog *catalog,const u8 *record)
{
    if (reg214_get(record)!=VIDEO_MODE_VERSION394 || reg214_get(record+4)!=catalog->backend ||
        reg214_get(record+8)!=catalog->adapter || reg214_get(record+12)!=catalog->scanout)
        return V351_MAX;
    for (unsigned i=0;i<catalog->count;++i) {
        const video351_mode *mode=&catalog->modes[i];
        if (reg214_get(record+16)==mode->width && reg214_get(record+20)==mode->height &&
            reg214_get(record+24)==mode->bpp)
            return i;
    }
    return V351_MAX;
}

void ul_video_restore394(ul_shell54 *s)
{
    video351_control *control=&s->video351;
    if (!s->video_ticks351 || control->state!=V351_IDLE || s->format_pending) return;
    if (!s->mounted) {
        rede_request54 request={0};
        if (mount(s,&request)) return;
    }
    u32 seq;
    int which;
    if (reg214_load(&s->fs,registry_scratch214,&seq,&which)) return;
    const u8 *value=reg214_value(registry_scratch214,VIDEO_MODE_VALUE394,0);
    if (!value) return;
    control->last=V351_SAVED_MODE_UNAVAILABLE;
    if (reg214_get(value+4)!=REG336_BINARY || reg214_get(value+8)!=VIDEO_MODE_BYTES394 ||
        v351_refresh(control))
        return;

    unsigned mode=video_mode_index394(&control->catalog,value+44);
    if (mode>=control->catalog.count) return;
    if (mode==control->catalog.active) {
        control->last=V351_RESTORED;
        return;
    }

    /* Use the same verified transition and rollback as Test Mode. This is
     * an internal request for a mode the user has already confirmed. */
    unsigned now=*s->video_ticks351;
    unsigned rc=v351_begin(control,UINT32_MAX,now,control->generation,mode);
    if (rc==V351_OK)
        rc=v351_finish(control,UINT32_MAX,control->token,now,1);
    control->last=rc==V351_CONFIRMED?V351_RESTORED:
        rc==V351_RECOVERY_FAILED?rc:V351_SAVED_MODE_UNAVAILABLE;
}
