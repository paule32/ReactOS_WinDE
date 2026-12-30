#include "display359_host.h"
#include "../src/kernel/userland/invoke.h"
#include "../src/userland/shell32/savefile362_wire.h"
#include "../src/userland/win32/registry160.h"

/* Stand-ins for process switching, guest-address copies and arena allocation.
 * The test compiles the production mdi_panel240 body and Display Settings. */
typedef struct { ul32 *ticks; } boot_env50;
typedef struct {
    boot_env50 *env;
    struct { ul_platform43 platform; } shared;
    ul_processes processes;
    int service;
} shell_state54;
typedef struct {
    union { mdi240 mdi; panel159_wire panel; };
    struct { ul_invoker50 invoke; ul_process *loader; ul32 pid; } app;
    void *pixels247;
    unsigned pixel_capacity392;
    unsigned origin247,pid247,kind,view_w168,view_h168;
    char catalog247[96];
} graph_slot159;

static graph_slot159 *graph159[124];
static ul_process guest={.pid=1,.space=0x1000,.entry=0x40001000};
static uint16_t compositor_pixels[800*600];
static unsigned entry_calls, pixel_copies, released;
static wallpaper361_request guest_wall;
static uint16_t guest_tile[16*16];
static int fail_wall_copy;
static rede_savefile362 guest_save;
static rede_file_dialog363 helper_config;
static REDE_OPENFILEA guest_open;
static rede_save_options364 guest_save_as;
static rede_save_payload364 guest_payload,helper_payload;
static REDE_OPENFILE_RESULTA helper_selection,owner_selection;
static uint8_t owner_bytes[4]={1,2,3,4}, helper_bytes[4];
static rede_request54 guest_save_result;
static const unsigned helper_space=0x2000;
static rede_app_dialog379 app_request={.buttons=2,.input=1,.title="Find in Registry",
    .label="Search text",.caption={"Find Next","Cancel"},
    .checks={.count=4,.selected=7,.required_any=7,.label={"Keys","Value names","Data","Whole string"}}};
static rede_dialog_answer379 submitted={.choice=1,.checked=10,.text="a registry value"}, received;


static const ul32 guest_request=UL_STACK_TOP-UL_STACK_SIZE;
static struct { unsigned slot,pid,fresh; char path[96],catalog[96]; } pendingPaint247;

uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op==R54_GRAPHICS_GET350) {
        *(vs297_config *)(uintptr_t)r->buffer=display350_default();
        r->result=0;
        return 0;
    }
    if (r->op==R54_WALLPAPER361) {
        const wallpaper361_request *data=(const void *)(uintptr_t)r->buffer;
        assert(data->mode==WALL361_NONE && !data->pixels);
        return 0;
    }
    assert(r->op==R54_VIDEO_QUERY351);
    *(video351_view *)(uintptr_t)r->buffer=(video351_view){0};
    r->result=V351_UNAVAILABLE;
    return 0;
}

int ul_user_range(ul_platform43 *platform,ul32 space,ul32 va,ul32 n,int write)
{
    (void)platform;
    if (space==helper_space && write)
        return (va==(uintptr_t)&helper_config && n==sizeof helper_config) ||
               (va==(uintptr_t)helper_bytes && n==sizeof helper_bytes) ||
               (va==(uintptr_t)&guest_save_result && n==sizeof guest_save_result) ||
               (va==(uintptr_t)&helper_payload && n==sizeof helper_payload);
    if (space==helper_space)
        return (va==(uintptr_t)&helper_selection && n==sizeof helper_selection) ||
               (va==(uintptr_t)&submitted && n==sizeof submitted);
    if (space!=guest.space) return 0;
    if (write) return (va==(uintptr_t)&guest_save_result && n==sizeof guest_save_result) ||
                      (va==(uintptr_t)&owner_selection && n==sizeof owner_selection) ||
                      (va==(uintptr_t)&received && n==sizeof received);
    return (va==(uintptr_t)&guest_wall && n==sizeof guest_wall) ||
           (va==(uintptr_t)guest_tile && n<=sizeof guest_tile) ||
           (va==(uintptr_t)&guest_save && n==sizeof guest_save) ||
           (va==(uintptr_t)&guest_open && n==sizeof guest_open) ||
           (va==(uintptr_t)&app_request && n==sizeof app_request) ||
           (va==(uintptr_t)&guest_save_as && n==sizeof guest_save_as) ||
           (va==(uintptr_t)&guest_payload && n==sizeof guest_payload) ||
           (va==(uintptr_t)owner_bytes && n==sizeof owner_bytes);
}

int ul_copy46(ul_platform43 *platform,ul32 space,ul32 va,void *buf,ul32 n,int to_user)
{
    (void)platform;
    if (ul_user_range(platform,space,va,n,to_user)) {
        if (fail_wall_copy && va==(uintptr_t)guest_tile) return 0;
        if (to_user) memcpy((void *)(uintptr_t)va,buf,n);
        else memcpy(buf,(const void *)(uintptr_t)va,n);
        return 1;
    }
    assert(space==guest.space);
    uintptr_t raster=(uintptr_t)frame;
    assert(raster<=UINT32_MAX);
    if (!to_user && va>=raster && va-raster<sizeof frame &&
        n<=sizeof frame-(va-raster)) {
        memcpy(buf,(const void *)(uintptr_t)va,n);
        ++pixel_copies;
        return 1;
    }
    if (va<guest_request || va-guest_request>sizeof test_packet ||
        n>sizeof test_packet-(va-guest_request)) return 0;
    unsigned char *address=(unsigned char *)&test_packet+(va-guest_request);
    if (to_user) memcpy(address,buf,n);
    else memcpy(buf,address,n);
    return 1;
}

int ul_call_entry50(ul_invoker50 *invoke,ul32 pid,ul32 entry,const ul32 *args,
                    ul32 count,int dll,ul32 *result)
{
    (void)invoke;
    assert(pid==guest.pid && entry==guest.entry && count==1 && !dll && args[0]==guest_request);
    ++entry_calls;
    *result=panel_entry159(&test_packet.view.panel);
    return 1;
}

ul_process *ul_process_find(ul_processes *processes,ul32 pid)
{
    (void)processes;
    return pid==guest.pid?&guest:0;
}

static void *allocate(boot_env50 *env,ul32 n)
{
    (void)env;
    if (n!=DISPLAY359_WIDTH*DISPLAY359_HEIGHT*2u && n!=500u*450u*2u) return malloc(n);
    memset(compositor_pixels,0,sizeof compositor_pixels);
    return compositor_pixels;
}

static void release(boot_env50 *env,void *block)
{
    (void)env;
    if (block!=compositor_pixels) free(block);
}
static int deny_pattern_write336;
static wallpaper336_pattern durable_pattern336;
static unsigned ul_registry_api336(int *s,rede_registry336 *r,int create_on_set)
{
    (void)s;
    if (r->operation==REG336_SET) {
        assert(create_on_set && r->key==REDE_HKCU336 && !strcmp(r->path,WALL336_KEY) &&
               !strcmp(r->name,WALL336_VALUE) && r->size==sizeof durable_pattern336);
        if (deny_pattern_write336) return REG336_WRITE_FAULT;
        memcpy(&durable_pattern336,r->data,r->size);
        return REG336_OK;
    }
    if (!durable_pattern336.version) return REG336_NOT_FOUND;
    if (r->operation==REG336_OPEN) return REG336_OK;
    assert(r->operation==REG336_QUERY);
    r->type=REG336_BINARY;
    r->size=sizeof durable_pattern336;
    memcpy(r->data,&durable_pattern336,r->size);
    return REG336_OK;
}
#include "../src/kernel/userland/boot/wallpaper361.inc"

static void graph_release159(shell_state54 *s,graph_slot159 *g)
{
    (void)s;
    ++released;
    g->app.loader=0;
    g->pixels247=0;
    g->pixel_capacity392=0;
}

static void zero(void *buffer,ul32 n) { memset(buffer,0,n); }
static void pci_snapshot359(dev295_snapshot *snapshot) { zero(snapshot,sizeof *snapshot); }
static void message(const char *text) { fputs(text,stderr); }
static void path247(char *dst,const char *src) { snprintf(dst,96,"%s",src); }
static void mdi_run240(shell_state54 *s,graph_slot159 *g) { (void)s; (void)g; abort(); }

#define GRAPH_LIMIT238 (sizeof graph159/sizeof graph159[0])
#include "../src/kernel/userland/boot/savefile362.inc"
#include "mdi_panel360_fixture.inc"

static panel159_wire *request(shell_state54 *s,graph_slot159 *g,unsigned op,unsigned a,unsigned b)
{
    g->panel.version=PANEL159_ABI;
    g->panel.op=op;
    g->panel.kind=DISPLAY359;
    g->panel.slot=4;
    g->panel.a=a;
    g->panel.b=b;
    return mdi_panel240(s,g,&guest,guest_request);
}

static void check_raster(unsigned width,unsigned height)
{
    for (unsigned y=24;y<height-4;++y) {
        unsigned offset=y*width+4;
        assert(!memcmp(compositor_pixels+offset,frame+offset,(width-8)*sizeof *frame));
    }
}

static void check_wallpaper(shell_state54 *s)
{
    ul_platform43 *p=&s->shared.platform;
    ul32 va=(ul32)(uintptr_t)&guest_wall;
    guest_tile[0]=1; guest_tile[1]=2;
    guest_wall=(wallpaper361_request){.mode=WALL361_CENTER,.width=2,.height=1,
                                     .pixels=(ul32)(uintptr_t)guest_tile,
                                     .pattern={.version=WALL336_PATTERN_VERSION}};
    assert(!wallpaper_set361(s,p,guest.space,va));
    guest_tile[0]=9;
    uint16_t out[30]={0};
    wallpaper_paint361(out,4,3,6);
    assert(out[7]==1 && out[8]==2 && !out[6] && !out[9] && !out[10]);
    fail_wall_copy=1;
    assert(wallpaper_set361(s,p,guest.space,va)==REDE54_ERR);
    wallpaper_paint361(out,4,3,6);
    assert(out[7]==1);
    fail_wall_copy=0;
    guest_wall.mode=WALL361_STRETCH;
    assert(!wallpaper_set361(s,p,guest.space,va));
    wallpaper_paint361(out,4,3,6);
    assert(out[0]==9 && out[1]==9 && out[2]==2 && out[3]==2 && out[14]==2);
    guest_wall.mode=WALL361_CROP;
    assert(!wallpaper_set361(s,p,guest.space,va));
    wallpaper_paint361(out,2,4,6);
    assert(out[0]==9 && out[1]==9 && out[19]==9);
    guest_wall.mode=WALL361_TILE;
    assert(wallpaper_set361(s,p,guest.space,va)==REDE54_ERR);
    guest_wall.width=guest_wall.height=16;
    guest_wall.pixels=0;
    guest_wall.pattern.flags=WALL336_READY|WALL336_ACTIVE;
    guest_wall.pattern.bits[0]=1;
    deny_pattern_write336=1;
    assert(wallpaper_set361(s,p,guest.space,va)==WALL336_REGISTRY_FAILED);
    assert(wallpaper361.mode==WALL361_CROP);
    deny_pattern_write336=0;
    assert(!wallpaper_set361(s,p,guest.space,va));
    wallpaper_paint361(out,18,1,18);
    assert(out[0]==0xffff && out[1]==0 && out[16]==0xffff && out[17]==0);
    wallpaper_drop361(s);
    wallpaper_restore336(s);
    assert(wallpaper361.mode==WALL361_TILE && wallpaper361.pixels[0]==0xffff);
    guest_wall=(wallpaper361_request){.pattern={.version=WALL336_PATTERN_VERSION,.flags=WALL336_READY,
                                                .bits={1}}};
    assert(!wallpaper_set361(s,p,guest.space,va) && !wallpaper361.pixels);
    wallpaper_restore336(s);
    assert(!wallpaper361.pixels && durable_pattern336.flags==WALL336_READY && durable_pattern336.bits[0]==1);
}

static void check_save_broker(shell_state54 *s,graph_slot159 *owner)
{
    graph159[0]=owner;
    ul_platform43 *p=&s->shared.platform;
    ul32 result=(ul32)(uintptr_t)&guest_save_result;
    guest_save=(rede_savefile362){.options={.caption="Save Pattern",.filename="TILE.BMP",
        .extension="BMP"},.data=(ul32)(uintptr_t)owner_bytes,.size=sizeof owner_bytes};
    rede_request54 r={.version=REDE54_ABI,.offset=SAVE362_START,
                      .length=sizeof guest_save,.buffer=(ul32)(uintptr_t)&guest_save};
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,guest.space,result,&r)==0 && save362.owner==4);
    owner_bytes[0]=0;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    save362.helper=5; save362.helper_space=helper_space; save362.opening=0;
    r.offset=SAVE362_CONFIG; r.buffer=(ul32)(uintptr_t)&helper_config; r.length=sizeof helper_config;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,helper_space,result,&r)==0 && helper_config.size==4);
    assert(!strcmp(helper_config.options.save.filename,"TILE.BMP"));
    r.offset=SAVE362_READ; r.buffer=(ul32)(uintptr_t)helper_bytes; r.length=sizeof helper_bytes;
    assert(save_service362(s,p,helper_space,result,&r)==0 && helper_bytes[0]==1);
    r.offset=SAVE362_COMPLETE; r.length=REDE_SAVE_WRITTEN;
    assert(save_service362(s,p,helper_space,result,&r)==0);
    save_window_closed362(s,5);
    r.offset=SAVE362_RESULT; r.length=0;
    assert(save_service362(s,p,guest.space,result,&r)==0 &&
           guest_save_result.result==REDE_SAVE_WRITTEN && !save362.owner);
}

static void check_open_broker(shell_state54 *s)
{
    ul_platform43 *p=&s->shared.platform;
    ul32 result=(ul32)(uintptr_t)&guest_save_result;
    guest_open=(REDE_OPENFILEA){.caption="Browse Wallpaper",.extensions={"BMP","PNG"}};
    rede_request54 r={.version=REDE54_ABI,.offset=OPEN363_START,
                      .length=sizeof guest_open,.buffer=(ul32)(uintptr_t)&guest_open};
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,guest.space,result,&r)==0 && save362.owner==4);
    guest_open.caption[0]='X';
    save362.helper=5; save362.helper_space=helper_space; save362.opening=0;
    r.offset=SAVE362_CONFIG; r.buffer=(ul32)(uintptr_t)&helper_config; r.length=sizeof helper_config;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,helper_space,result,&r)==0 && helper_config.open==1 &&
           !strcmp(helper_config.options.open.caption,"Browse Wallpaper"));
    r.offset=SAVE362_READ; r.length=0;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    r.offset=OPEN363_SELECT;
    r.buffer=(ul32)(uintptr_t)&helper_selection; r.length=sizeof helper_selection;
    helper_selection=(REDE_OPENFILE_RESULTA){.drive='E',.generation=37,.path="TILE    BMP"};
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    helper_selection.path[0]=0;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    helper_selection.path[0]='T';
    assert(save_service362(s,p,helper_space,result,&r)==0);
    helper_selection.path[0]='X';
    r.offset=OPEN363_RESULT;
    r.buffer=(ul32)(uintptr_t)&owner_selection; r.length=sizeof owner_selection;
    assert(save_service362(s,p,guest.space,result,&r)==0 &&
           guest_save_result.result==REDE_OPEN_WAITING);
    save_window_closed362(s,5);
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    r.buffer=result;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR && save362.owner==4);
    r.buffer=(ul32)(uintptr_t)&owner_selection;
    assert(save_service362(s,p,guest.space,result,&r)==0 &&
           guest_save_result.result==REDE_OPEN_SELECTED && !save362.owner);
    assert(owner_selection.drive=='E' && owner_selection.generation==37 &&
           !strcmp(owner_selection.path,"TILE    BMP"));
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
}

static void check_deferred_broker(shell_state54 *s,graph_slot159 *owner)
{
    owner->kind=PAINT247;
    ul_platform43 *p=&s->shared.platform;
    ul32 result=(ul32)(uintptr_t)&guest_save_result;
    guest_save_as=(rede_save_options364){.choices={.caption="Save Picture As"},.extension="BMP"};
    rede_request54 r={.version=REDE54_ABI,.offset=SAVE364_START,
                      .length=sizeof guest_save_as,.buffer=(ul32)(uintptr_t)&guest_save_as};
    assert(save_service362(s,p,guest.space,result,&r)==0 && file_dialog_mode364(4)==SAVE362_OPEN_MODE);
    save362.helper=5; save362.helper_space=helper_space; save362.opening=0;
    helper_selection=(REDE_OPENFILE_RESULTA){.drive='C',.path="DRAWING BMP"};
    r.offset=SAVE364_PICK; r.buffer=(ul32)(uintptr_t)&helper_selection; r.length=sizeof helper_selection;
    assert(save_service362(s,p,helper_space,result,&r)==0 && save362.prepare==1);
    r.offset=SAVE364_TARGET; r.buffer=(ul32)(uintptr_t)&owner_selection;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,guest.space,result,&r)==0 && !strcmp(owner_selection.path,"DRAWING BMP"));
    guest_payload=(rede_save_payload364){.size=sizeof owner_bytes,.data=(ul32)(uintptr_t)owner_bytes};
    owner_bytes[0]=23;
    r.offset=SAVE364_SUPPLY; r.buffer=(ul32)(uintptr_t)&guest_payload; r.length=sizeof guest_payload;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,guest.space,result,&r)==0 && save362.prepare==2);
    owner_bytes[0]=0;
    r.offset=SAVE364_STATUS; r.buffer=(ul32)(uintptr_t)&helper_payload; r.length=sizeof helper_payload;
    assert(save_service362(s,p,helper_space,result,&r)==0 && helper_payload.size==sizeof owner_bytes &&
           !helper_payload.data);
    r.offset=SAVE362_READ; r.buffer=(ul32)(uintptr_t)helper_bytes; r.length=sizeof helper_bytes;
    assert(save_service362(s,p,helper_space,result,&r)==0 && helper_bytes[0]==23);
    r.offset=SAVE364_RESET; r.length=0;
    assert(save_service362(s,p,helper_space,result,&r)==0 && !save362.data && !save362.prepare);
    save_window_closed362(s,5);
    r.offset=SAVE362_RESULT;
    assert(save_service362(s,p,guest.space,result,&r)==0 && guest_save_result.result==REDE_SAVE_CANCELLED);
    owner->kind=DISPLAY359;
}

static void check_owner_writer365(shell_state54 *s,graph_slot159 *owner)
{
    ul_platform43 *p=&s->shared.platform;
    ul32 result=(ul32)(uintptr_t)&guest_save_result;
    guest_save_as=(rede_save_options364){.choices={.caption="Save dBASE File As"},.extension="DBF",
        .flags=REDE_FILE_NEW_ONLY365|REDE_FILE_OWNER_WRITES365,.drives=1u<<('C'-'A')};
    rede_request54 r={.version=REDE54_ABI,.offset=SAVE364_START,
                      .length=sizeof guest_save_as,.buffer=(ul32)(uintptr_t)&guest_save_as};
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    owner->kind=IDE240;
    assert(save_service362(s,p,guest.space,result,&r)==0 && file_dialog_mode364(4)==SAVE362_OPEN_MODE);
    save362.helper=5; save362.helper_space=helper_space; save362.opening=0;
    helper_selection=(REDE_OPENFILE_RESULTA){.drive='C',.path="TABLE   DBF"};
    r.offset=SAVE364_PICK; r.buffer=(ul32)(uintptr_t)&helper_selection; r.length=sizeof helper_selection;
    assert(save_service362(s,p,helper_space,result,&r)==0 && save362.prepare==1);
    guest_payload=(rede_save_payload364){0};
    r.offset=SAVE364_SUPPLY; r.buffer=(ul32)(uintptr_t)&guest_payload; r.length=sizeof guest_payload;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    r.offset=SAVE365_PUBLISHED;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,guest.space,result,&r)==0 && save362.prepare==2 && !save362.data);
    r.offset=SAVE362_READ; r.length=0;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    save_window_closed362(s,5);
    r.offset=SAVE362_RESULT;
    assert(save_service362(s,p,guest.space,result,&r)==0 && guest_save_result.result==REDE_SAVE_WRITTEN);
    owner->kind=DISPLAY359;
}

static void check_folder_broker366(shell_state54 *s,graph_slot159 *owner)
{
    owner->kind=IDE240;
    ul_platform43 *p=&s->shared.platform;
    ul32 result=(ul32)(uintptr_t)&guest_save_result;
    guest_save_as=(rede_save_options364){.choices={.caption="Project Folder"},
        .initial_file={.drive='C',.path="WORK       "},
        .drives=1u<<('C'-'A'),.flags=REDE_FILE_FOLDER366};
    rede_request54 r={.version=REDE54_ABI,.offset=OPEN364_START,
                      .length=sizeof guest_save_as,.buffer=(ul32)(uintptr_t)&guest_save_as};
    assert(save_service362(s,p,guest.space,result,&r)==0 &&
           file_dialog_mode364(4)==FOLDER366_OPEN_MODE);
    save362.helper=5; save362.helper_space=helper_space; save362.opening=0;
    helper_selection=(REDE_OPENFILE_RESULTA){.drive='C'}; /* Volume root. */
    r.offset=OPEN363_SELECT;
    r.buffer=(ul32)(uintptr_t)&helper_selection; r.length=sizeof helper_selection;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,helper_space,result,&r)==0);
    save_window_closed362(s,5);
    r.offset=OPEN363_RESULT;
    r.buffer=(ul32)(uintptr_t)&owner_selection; r.length=sizeof owner_selection;
    assert(save_service362(s,p,guest.space,result,&r)==0 &&
           guest_save_result.result==REDE_OPEN_SELECTED && owner_selection.drive=='C' &&
           !owner_selection.path[0]);
    owner->kind=DISPLAY359;
}

static void check_application_broker379(shell_state54 *s,graph_slot159 *owner)
{
    owner->kind=REG160_KIND;
    ul_platform43 *p=&s->shared.platform;
    ul32 result=(ul32)(uintptr_t)&guest_save_result;
    rede_request54 r={.version=REDE54_ABI,.offset=APP379_START,
                      .length=sizeof app_request,.buffer=(ul32)(uintptr_t)&app_request};
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    app_request.checks.selected=16;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    app_request.checks.selected=7;
    assert(save_service362(s,p,guest.space,result,&r)==0 && file_dialog_mode364(4)==APP380_OPTIONS_MODE);
    save362.helper=5; save362.helper_space=helper_space; save362.opening=0;
    r.offset=APP379_SUBMIT;
    r.length=sizeof submitted;
    r.buffer=(ul32)(uintptr_t)&submitted;
    assert(save_service362(s,p,guest.space,result,&r)==REDE54_ERR);
    submitted.checked=8;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    submitted.checked=17;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    submitted.checked=10;
    assert(save_service362(s,p,helper_space,result,&r)==0);
    r.offset=APP379_RESULT;
    r.buffer=(ul32)(uintptr_t)&received;
    assert(save_service362(s,p,helper_space,result,&r)==REDE54_ERR);
    assert(save_service362(s,p,guest.space,result,&r)==0 && !guest_save_result.result);
    save_window_closed362(s,5);
    assert(save_service362(s,p,guest.space,result,&r)==0 &&
           guest_save_result.result==REDE_SAVE_WRITTEN && received.choice==1 &&
           received.checked==10 && !strcmp(received.text,submitted.text) && !save362.owner);
    owner->kind=DISPLAY359;
}

int main(void)
{
    static boot_env50 env;
    static shell_state54 shell={.env=&env};
    static graph_slot159 graph={.app={.loader=&guest,.pid=1},.kind=DISPLAY359};

    check_wallpaper(&shell);
    check_save_broker(&shell,&graph);
    check_open_broker(&shell);
    check_deferred_broker(&shell,&graph);
    check_owner_writer365(&shell,&graph);
    check_folder_broker366(&shell,&graph);
    check_application_broker379(&shell,&graph);
    panel159_wire *opened=request(&shell,&graph,0,0,0);
    assert(opened && graph.mdi.count==1 && entry_calls==1 && pixel_copies>0);
    assert(opened->adapter==(uintptr_t)compositor_pixels && opened->automatic==DISPLAY359_WIDTH);
    unsigned button_edge=(293+24)*DISPLAY359_WIDTH+278+4;
    assert(compositor_pixels[button_edge]==0xffffu);
    check_raster(DISPLAY359_WIDTH,DISPLAY359_HEIGHT);
    unsigned first_copies=pixel_copies;

    /* Immediately after op 0, panel_draw159 asks for op 1 at the window's
     * existing geometry. The already-rendered frame must survive this. */
    panel159_wire *painted=request(&shell,&graph,1,DISPLAY359_WIDTH,DISPLAY359_HEIGHT);
    assert(painted==opened && !released && graph.mdi.count==1);
    assert(entry_calls==1 && pixel_copies==first_copies);
    assert(painted->adapter==(uintptr_t)compositor_pixels && painted->automatic==DISPLAY359_WIDTH);
    check_raster(DISPLAY359_WIDTH,DISPLAY359_HEIGHT);

    /* A real resize repaints the complete client, including the new stride. */
    assert(request(&shell,&graph,1,500,450)==opened);
    assert(entry_calls==2 && pixel_copies>first_copies);
    assert(opened->automatic==500 && graph.mdi.items[0].w==492 && graph.mdi.items[0].h==422);
    check_raster(500,450);
    unsigned resize_copies=pixel_copies;
    assert(request(&shell,&graph,1,500,450)==opened);
    assert(entry_calls==2 && pixel_copies==resize_copies && !released);

    /* A control event still invalidates pixels after both requests. */
    unsigned button=(301+4)|((302+24)<<16);
    assert(request(&shell,&graph,MDI_DOWN,button,0)==opened && opened->focus);
    assert(request(&shell,&graph,MDI_UP,button,0)==opened && !opened->focus);
    assert(view==ADVANCED && graph.mdi.count==1 && !released && pixel_copies>resize_copies);
    unsigned back=client_point(330,350), tab=client_point(46,27), apply=client_point(351,353);
    assert(request(&shell,&graph,MDI_DOWN,back,0) && request(&shell,&graph,MDI_UP,back,0));
    assert(request(&shell,&graph,MDI_DOWN,tab,0) && request(&shell,&graph,MDI_UP,tab,0));
    assert(view==BACKGROUND && request(&shell,&graph,MDI_DOWN,apply,0));
    panel159_wire *full=request(&shell,&graph,MDI_UP,apply,0);
    assert(full && full->mode==4 && graph.mdi.count==1 && !released);
    event(7,0,0);
    assert(!test_allocations);
    puts("Project 360: DISPLAY first desktop paint reuses a complete frame and real resizes repaint");
}
