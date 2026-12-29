/* Optional graphical desktop host, independent of the dBASE shell. Only
 * hash-bound PE images from the ISO are admitted. It owns no hardware
 * mappings, and has no access to the shell's disk/network/clipboard API. */
#include "../../../userland/wdm/wdm.h"
_Static_assert(sizeof(wdm_request153) == 68, "WDM153 wire layout");
/* Normal GUI boot uses the primary loader. A live text-to-GUI handoff
 * prepares a separate WDM host before the text shell is retired. */
static app_slot117 desktop_policy219;
static int gui_policy_prepare219(shell_state54 *s);
static void gui_policy_abort219(shell_state54 *s);
static ul32 desktop_syscall153(void *ctx, ul_platform43 *p, ul32 space, ul32 fn, ul32 a, ul32 b)
{
    shell_state54 *s = ctx;
    ul_loader50 *loader=s?(desktop_policy219.loader?desktop_policy219.loader:&s->loader):0;
    if (loader && fn==REDE_MESSAGEBOX193 && space==loader->space)
        return ul_shell_service54(&s->service,p,space,fn,a,b);
    return loader && space == loader->space && fn == REDE_WDM153_VERSION && !a && !b ? WDM153_ABI
                                                                                  : REDE54_ERR;
}
static int boot_video_query351(void *ctx,video351_catalog *out){
    boot_env50 *e=ctx;return e->video_catalog351?e->video_catalog351(out):-1;
}
static void boot_video_init351(shell_state54 *s){
    s->service.video351=(video351_control){0};
    s->service.video351.ctx=s->env;s->service.video351.query=boot_video_query351;
    s->service.video_ticks351=s->env->ticks;
    /* No set callback until compositor and driver can switch atomically. */
}
static void desktop_stop153(shell_state54 *s)
{
    boot_env50 *e = s->env;
    v351_drop(&s->service.video351,0);
    wallpaper_drop361(s);
    ul_transfer_drop300(&s->service,&s->shared.platform);
#ifdef REDE_RDP278
    remote_stop278(s);
#endif
    desktop153 = 0;
    if (s->pid)
    {
        ul_process *p = ul_process_find(&s->processes, s->pid);
        if (p)
        {
            ul32 pid = p->pid;
            if (p->state != UL_EXITED)
                ul_process_exit(&s->processes, pid, 0);
            (void)ul_loader_destroy50(&s->loader);
            (void)ul_process_reap(&s->processes, pid);
        }
    }
    e->idt[0x80 * 2] = s->gate_lo;
    e->idt[0x80 * 2 + 1] = s->gate_hi;
    e->idt[0x21*2]=s->dos21_lo287;e->idt[0x21*2+1]=s->dos21_hi287;
    boot_dos_cleanup288(s);
    if (s->sata.pa)
        ahci_release56(e, &s->sata);
    cache_stop291();
    release(e, s);
    if(kmods_cleanup91(e)) arena_stop(e);
}
static int desktop_exchange153(shell_state54 *s, wdm_request153 *r)
{
    ul_process *p = ul_process_find(&s->processes, desktop_policy219.pid?desktop_policy219.pid:s->pid);
    ul_invoker50 *invoke=desktop_policy219.pid?&desktop_policy219.invoke:&s->invoke;
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
    if (!p || !ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 1) ||
        !ul_call_entry50(invoke, p->pid, p->entry, &va, 1, 0, &result) || result)
        return 0;
    wdm_request153 q;
    if (!ul_copy46(&s->shared.platform, p->space, va, &q, sizeof q, 0))
        return 0;
    /* The process cannot change the identity or inputs of a kernel request. */
    const ul8 *a = (const ul8 *)r, *b = (const ul8 *)&q;
    for (unsigned i = 0; i < 48; i++)
        if (a[i] != b[i])
            return 0;
    r->result = q.result;
    r->rx = q.rx;
    r->ry = q.ry;
    r->rw = q.rw;
    r->rh = q.rh;
    return 1;
}
static int desktop_rect153(const wdm_request153 *r)
{
    return r->rx >= 0 && r->rx <= WDM153_MAX_X && r->ry >= 0 && r->ry <= WDM153_MAX_Y &&
           r->rw >= 64 && r->rw <= WDM153_WORK_W && r->rh >= 26 && r->rh <= 600;
}
static int desktop_reply153(const wdm_request153 *r)
{
    unsigned n = (unsigned)r->result;
    switch (r->op)
    {
    case WDM153_WHEEL:
        return r->a >= -128 && r->a <= 127 && r->result == r->a * 3;
    case WDM153_FRAME:
        return n <= 3 || (!r->flags && n > 16 && n < 32 && (n & 3u) != 3u && (n & 12u) != 12u);
    case WDM153_TOGGLE:
        return n == 1 && desktop_rect153(r) &&
               (r->flags ? (r->rx == r->a && r->ry == r->b && r->rw == r->c && r->rh == r->d)
                         : (!r->rx && !r->ry && r->rw == 800 && r->rh == 566));
    case WDM153_MOVE:
        return n <= 1 && desktop_rect153(r) && r->rw == r->w && r->rh == r->h;
    case WDM153_SIZE:
        return n == 1 && desktop_rect153(r) && r->rw >= r->c && r->rh >= r->d;
    case WDM153_CYCLE:
        return n <= WDM155_MAX_WINDOWS && (n ? wdm_cycle_visible238(r,n) : !(r->a || r->b || r->c || r->d || r->flags));
    default:
        return 0;
    }
}
/* Atlas address shared with compositor.asm; only kernel-owned memory. */
#define UI_ATLAS156 ((ul8*)0x54722000u)
#define UI_BYTES156 (3u*95u*257u)
/* All three destinations live in existing compositor slots, not the PE process. */
#define UI_ICON16_157 ((ul8*)0x5432a000u)
#define UI_ICON32_157 ((ul8*)0x54356000u)
#define UI_ICONS_READY157 ((ul8*)0x5435f000u)
#define UI_BRAND157 ((ul8*)0x54353000u)
#define UI_BRAND_BYTES157 (24u*240u)
static int desktop_asset157(shell_state54 *s, const char *path, const char *magic, ul8 *out,
                            ul32 bytes, ul32 payload)
{
    iso_node55 f;
    ul8 hdr[4];
    if (!iso_lookup55(&s->iso, path, &f) || (f.flags & 2) || f.size != payload + 4u || bytes > payload ||
        !iso_read55(&s->iso, &f, 0, hdr, 4))
        return 0;
    for (ul32 i = 0; i < 4; i++)
        if (hdr[i] != (ul8)magic[i])
            return 0;
    return iso_read55(&s->iso, &f, 4, out, bytes);
}
static void desktop_assets157(shell_state54 *s)
{
    *UI_ICONS_READY157 = 0;
    UI_BRAND157[UI_BRAND_BYTES157] = 0;
    if (desktop_asset157(s, "/WIN32/ICONS/desktop16.rgb", "IC57", UI_ICON16_157,
                         18u * 16u * 16u * 2u, 18u * 16u * 16u * 2u) &&
        desktop_asset157(s, "/WIN32/ICONS/desktop32.rgb", "IC57", UI_ICON32_157,
                         18u * 32u * 32u * 2u, 18u * 32u * 32u * 2u))
    {
        *UI_ICONS_READY157 = 1;
        message("UI157 ISO ICON CACHE READY\n");
    }
    if (desktop_asset157(s, "/WIN32/FONTS/brand.a8", "BR57", UI_BRAND157, UI_BRAND_BYTES157, UI_BRAND_BYTES157))
    {
        UI_BRAND157[UI_BRAND_BYTES157] = 1;
        message("UI157 SMOOTH BRAND READY\n");
    }
}
static void desktop_arial221(shell_state54 *s)
{
    ul8 *atlas=(ul8*)0x54835000u;
    atlas[UI_BYTES156]=0;
    /* Same 10 pt strike loaded by USER32. Share the existing regular slot. */
    const ul32 regular_bytes=UI_BYTES156/3u;
    if (desktop_asset157(s, "/WIN32/FONTS/ui10.a8", "UI10",
                         atlas+2u*regular_bytes, regular_bytes, 224u*257u)) {
        atlas[UI_BYTES156]=1;
        return;
    }
    const volatile ul32 *n=(const volatile ul32*)NATIVE_LOAD_BASE;
    iso_node55 f;
    if(n[0]!=0x344e4452u || n[1]!=1 || n[0x9c/4]!=0x36464e55u ||
       n[0xa0/4]<NATIVE_LOAD_BASE || n[0xa0/4]>=NATIVE_CODE_END ||
       !iso_lookup55(&s->iso,"/WIN32/FONTS/arial.ttf",&f) || (f.flags&2) || !f.size || f.size>1024u*1024u){
        message("UI221 ARIAL.TTF unavailable - dialog font fallback\n");return;
    }
    ul8 *bytes=allocate(s->env,f.size);
    if(!bytes)return;
    int ok=iso_read55(&s->iso,&f,0,bytes,f.size) &&
        ((int (*)(ul8 *,const ul8 *,ul32))(uintptr_t)n[0xa0/4])(atlas,bytes,f.size)>0;
    release(s->env,bytes);
    atlas[UI_BYTES156]=(ul8)!!ok;
}
static void desktop_font156(shell_state54 *s)
{
    desktop_arial221(s);
    const volatile ul32 *n = (const volatile ul32 *)NATIVE_LOAD_BASE;
    UI_ATLAS156[UI_BYTES156] = 0;
    if (n[0] != 0x344e4452u || n[1] != 1 || n[0x9c / 4] != 0x36464e55u ||
        n[0xa0 / 4] < NATIVE_LOAD_BASE || n[0xa0 / 4] >= NATIVE_CODE_END)
        return;
    iso_node55 f;
    if ((!iso_lookup55(&s->iso, "/WIN32/FONTS/microsoft sans serif.ttf", &f) &&
         !iso_lookup55(&s->iso, "/WIN32/FONTS/micross.ttf", &f)) ||
        (f.flags & 2) || !f.size || f.size > 1024u * 1024u)
    {
        message("UI156 MICROSS.TTF MISSING - BITMAP FALLBACK\n");
        return;
    }
    ul8 *bytes = allocate(s->env, f.size);
    if (!bytes)
        return;
    int ok =
        iso_read55(&s->iso, &f, 0, bytes, f.size) &&
        ((int (*)(ul8 *, const ul8 *, ul32))(uintptr_t)n[0xa0 / 4])(UI_ATLAS156, bytes, f.size) > 0;
    release(s->env, bytes);
    if (ok)
    {
        UI_ATLAS156[UI_BYTES156] = 1;
        message("UI156 MICROSOFT SANS SERIF READY\n");
    }
    else
        message("UI156 FONT INVALID - BITMAP FALLBACK\n");
}
/* Dedicated 12px fixed-cell editor font. Prefer real bold faces; keep the
 * existing atlas ABI. Regular faces receive one pixel of synthetic weight. */
static void desktop_mono_weight163(ul8 *atlas)
{
    for (unsigned c = 0; c < 95; c++)
        for (unsigned y = 0; y < 16; y++)
        {
            ul8 *row = atlas + c * 257u + 1u + y * 16u;
            for (unsigned x = 8; x > 0; x--)
                if (row[x - 1] > row[x])
                    row[x] = row[x - 1];
        }
}
typedef int (*desktop_mono_raster163)(ul8 *, const ul8 *, ul32);
static void desktop_mono_load163(shell_state54 *s, ul8 *atlas, desktop_mono_raster163 raster)
{
    atlas[95u * 257u] = 0;
    static const struct
    {
        const char *path;
        const char *label;
        unsigned synthetic;
    } names[] = {{"/WIN32/FONTS/CONSOLAS.TTF", "CONSOLAS", 0},
                 {"/WIN32/FONTS/consola.ttf", "CONSOLAS", 0},
                 {"/WIN32/FONTS/consolas-bold.ttf", "CONSOLAS BOLD", 0},
                 {"/WIN32/FONTS/consolas bold.ttf", "CONSOLAS BOLD", 0},
                 {"/WIN32/FONTS/consolab.ttf", "CONSOLAS BOLD", 0},
                 {"/WIN32/FONTS/courier new bold.ttf", "COURIER NEW BOLD", 0},
                 {"/WIN32/FONTS/courier-new-bold.ttf", "COURIER NEW BOLD", 0},
                 {"/WIN32/FONTS/courbd.ttf", "COURIER NEW BOLD", 0},
                 {"/WIN32/FONTS/courier new.ttf", "COURIER NEW", 1},
                 {"/WIN32/FONTS/cour.ttf", "COURIER NEW", 1},
                 {"/WIN32/FONTS/LIBMONO.TTF", "LIBERATION MONO", 0}};
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        iso_node55 f;
        if (!iso_lookup55(&s->iso, names[i].path, &f))
            continue;
        message("EDITOR FONT FILE: ");
        message(names[i].path);
        message("\n");
        if ((f.flags & 2) || !f.size || f.size > 1024u * 1024u)
        {
            message("EDITOR FONT: INVALID FILE SIZE OR TYPE\n");
            continue;
        }
        ul8 *bytes = allocate(s->env, f.size);
        if (!bytes)
        {
            message("EDITOR FONT: ALLOCATION FAILED\n");
            continue;
        }
        int ok = iso_read55(&s->iso, &f, 0, bytes, f.size) && raster(atlas, bytes, f.size) > 0;
        release(s->env, bytes);
        if (ok)
        {
            if (names[i].synthetic && atlas != (ul8 *)0x54619000u)
                desktop_mono_weight163(atlas);
            atlas[95u * 257u] = 1;
            message("UI158 MONOSPACE READY\nEDITOR FONT: ");
            message(names[i].label);
            if (names[i].synthetic && atlas != (ul8 *)0x54619000u)
                message(" (SYNTHETIC BOLD)");
            message("\n");
            return;
        }
        message("EDITOR FONT: READ OR RASTER FAILED\n");
    }
    message("EDITOR FONT: BITMAP FALLBACK (no usable TTF in /WIN32/FONTS)\n");
}
static void desktop_mono158(shell_state54 *s)
{
    ul8 *atlas = (ul8 *)0x54379000u;
    ul8 *code243 = (ul8 *)0x54619000u; /* after COMP_CON_CELLS, before COMP_PING_IMAGE */
    code243[95u * 257u] = 0;
    atlas[95u * 257u] = 0;
    const volatile ul32 *n = (const volatile ul32 *)NATIVE_LOAD_BASE;
    if (n[0xd0 / 4] != 0x38354445u || n[0xd8 / 4] < NATIVE_LOAD_BASE ||
        n[0xd8 / 4] >= NATIVE_CODE_END)
    {
        message("EDITOR FONT: BITMAP FALLBACK (native font API unavailable)\n");
        return;
    }
    desktop_mono_load163(s, atlas, (desktop_mono_raster163)(uintptr_t)n[0xd8 / 4]);
    if (atlas[95u * 257u])
        desktop_mono_load163(s, code243, (desktop_mono_raster163)(uintptr_t)n[0xd8 / 4]);
}
static int boot_desktop153(boot_env50 *e)
{
    if (desktop153)
        return 1;
    if (started || !valid_env(e))
        return 0;
    started = 1;
    if (!arena_start(e))
        return 0;
    shell_state54 *s = allocate(e, sizeof(*s));
    if (!s)
    {
        arena_stop(e);
        return 0;
    }
    zero(s, sizeof(*s));
    s->env = e;
    cache_start291(e);
    install_gate(s);
    kmods_boot91(e);
    const volatile ul32 *audio_native=(const volatile ul32 *)NATIVE_LOAD_BASE;
    if(audio_native[0]==0x344e4452u&&audio_native[1]==1&&audio_native[0xe4/4]>=NATIVE_LOAD_BASE&&audio_native[0xe4/4]<NATIVE_CODE_END) {
        void *(*exchange)(unsigned)=(void *(*)(unsigned))(uintptr_t)audio_native[0xe4/4];
        uintptr_t entry=(uintptr_t)exchange(8),bind=(uintptr_t)exchange(10);
        if(entry>=NATIVE_LOAD_BASE&&entry<NATIVE_CODE_END) s->service.pcm_call187=(int (*)(rede_pcm187 *,const int16_t *))entry;
        if(bind>=NATIVE_LOAD_BASE&&bind<NATIVE_CODE_END) audio_bind189=(int (*)(const audio189_service *))bind;
    }
    ul_platform43 raw = {e, e->directory, BOOT_PA_FN291(e), e->pf, phys, allocate, release};
    if (!ul_shared_init50(&s->shared, &raw) || !ul_process_init(&s->processes, &s->shared.backend))
        goto fail;
    s->invoke.service.platform = &s->shared.platform;
    s->invoke.service.processes = &s->processes;
    s->invoke.service.loader = &s->loader;
    s->invoke.service.extension = desktop_syscall153;
    s->invoke.service.extension_ctx = s;
    s->invoke.enter = ul_cpu_enter46;
    s->invoke.esp0 = e->esp0;
    s->cd = (atapi55){0x170, 0x376, 0, 0, 0};
    int iso =
        atapi_probe55(&s->cd) && iso_mount_capacity55(&s->iso, &s->cd, atapi_read55, s->cd.blocks);
    if(iso)s->iso.read_batch295=atapi_read295;
    if (!iso && ahci_boot56(e, &s->sata))
        iso = iso_mount_capacity55(&s->iso, &s->sata, ahci_read56, s->sata.blocks);
    if (!iso)
    {
        message("EDITOR FONT: BITMAP FALLBACK (ISO mount failed)\n");
        goto fail;
    }
    network_bindings231(s);
    kmods_iso91(e, &s->iso);
    s->service.cd = &s->iso;
    s->service.net_tracking117 = 1;
    s->service.disk = &s->disk;
    s->service.registry_live336=(u8 *)(uintptr_t)0x30000u;
    s->service.registry_next336=e->registry_next336;
    s->service.read = ata_pio_read;
    s->service.write = ata_pio_write;
    s->service.probe = probe;
    /* Match dBASE: report ATA errors and allow the bounded read-only retry. */
    s->service.ata_diag115 = ata_pio_diagnostic;
    s->service.date = date;
    s->service.time296 = fat_time296;
    s->service.beep = beep;
    s->service.messagebox193 = e->messagebox193;
    if (ul_network_restore231(&s->service))
        message("NET231 REGISTRY RESTORED\n");
    desktop_font156(s);
    desktop_assets157(s);
    desktop_mono158(s);
    if (!gui_policy_prepare219(s))
        goto fail;
    s->service.shell_space70 = desktop_policy219.loader->space;
    boot_video_init351(s);
    wallpaper_restore336(s);
    desktop153 = s;
    message("WDM153 RING3 READY\n");
    return 1;
fail:
    message("WDM153 ISO HOST UNAVAILABLE - KERNEL FALLBACK\n");
    desktop_stop153(s);
    return 0;
}
static int desktop_policy_failed159;
static int boot_desktop_event153(wdm_request153 *r)
{
    if (desktop_policy_failed159 || !desktop153 || !r || r->version != WDM153_ABI ||
        r->op < WDM153_WHEEL || r->op > WDM153_CYCLE)
        return 0;
    if (desktop_exchange153(desktop153, r) && desktop_reply153(r))
        return 1;
    message("WDM153 HOST FAILED - KERNEL FALLBACK\n");
    desktop_policy_failed159 = 1;
    return 0;
}
