/* Run only build-bound cooperative PE32 applications. Untrusted arbitrary
 * executables cannot run on the supervisor's application trampoline. */
enum { NET_DBASE232, NET_WIN232, NET_AMIGA232 };
static const char net_prefix232[][25] = {
    "DBASE      /NET        /", "WIN32      /NET        /", "AMIGA      /NET        /"
};
#define FORMAT_ISO_PATH197 "WIN32      /APPS       /FORMAT  EXE"
#define DISKINFO_ISO_PATH197 "WIN32      /APPS       /DISKINFOEXE"
#define CHKDSK_ISO_PATH197 "WIN32      /APPS       /CHKDSK  EXE"
#define PRINT_ISO_PATH207 "WIN32      /APPS       /PRINT   EXE"
#define SPOOL_ISO_PATH207 "WIN32      /APPS       /SPOOLSV EXE"
#define AUDIO_ISO_PATH189 "WIN32      /APPS       /AUDIOTSTEXE"
static int app_equal70(const char *a, const char *b)
{
    while (*a && *b && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
#include "../../../userland/shell32/filetools261.h"
static const char *fileImage261(const char *s, int byPath)
{
    static const char *const paths[] = {COMMANDS261(ISO261)};
    static const char *const packed[] = {COMMANDS261(PACKED261)};
    for (unsigned i = 0; i < sizeof packed / sizeof packed[0]; i++)
        if (app_equal70(s, byPath ? paths[i] : packed[i]))
            return byPath ? packed[i] : paths[i];
    return 0;
}
static const struct net_desc232 *network_app232(const char *name, int packed)
{
    for (unsigned i = 0; i < sizeof net_apps232 / sizeof net_apps232[0]; i++)
        if (app_equal70(name, packed ? net_apps232[i].packed[0] : net_apps232[i].name))
            return &net_apps232[i];
    return 0;
}
/* Resolve the public 8.3 path to the exact environment's build-bound image. */
static const char *network_image232(const char *path)
{
    for (unsigned e = 0; e < 3; e++)
    {
        unsigned j = 0;
        while (j < 24 && path[j] == net_prefix232[e][j])
            j++;
        if (j == 24)
        {
            const struct net_desc232 *app = network_app232(path + 24, 1);
            return app ? app->packed[e] : 0;
        }
    }
    return 0;
}
#define GUI_KERNEL_PATH386 "WIN32      /KERNEL32DLL"
#define DBASE_KERNEL_PATH386 "DBASE      /KERNEL32DLL"
#define DBASE_TUI350 "DBASE      /TUI        /"

static int app_image70(void *ctx, const char *path, const ul_backend *b, ul8 **out, ul32 *n)
{
    shell_state54 *s = ctx;
    const char *prefix = "DBASE      /";
    *out = 0;
    *n = 0;
    const char *packed = network_image232(path);
    unsigned tui = 0;
    while (tui < sizeof DBASE_TUI350 - 1 && path[tui] == DBASE_TUI350[tui])
        tui++;
    tui = tui == sizeof DBASE_TUI350 - 1;
    int text267 = app_equal70(path,"DBASE      /APPS       /DBASEC  EXE") ||
                  app_equal70(path,"DBASE      /APPS       /DBRUN   EXE");
    if (text267) packed=path+24;
    int textnc296=app_equal70(path,"DBASE      /APPS       /NC32    EXE") ||
                  app_equal70(path,DBASE_TUI350 "NC32    EXE");
    if(textnc296)packed="NCT32   EXE";
    if (tui && !packed)
    {
        const struct net_desc232 *app = network_app232(path + 24, 1);
        if (app) packed = app->packed[NET_DBASE232];
    }
#ifdef REDE_RDP278
    if(app_equal70(path,"WIN32      /APPS       /RDPSRV  EXE"))packed=path+24;
#endif
    if (app_equal70(path,GUI_KERNEL_PATH386))
        packed = "K32GUI  DLL";
    if (!packed)
        packed = fileImage261(path, 1);
    if (app_equal70(path, FORMAT_ISO_PATH197))
        packed = "FORMAT  EXE";
    else if (app_equal70(path, DISKINFO_ISO_PATH197))
        packed = "DISKINFOEXE";
    else if (app_equal70(path, CHKDSK_ISO_PATH197))
        packed = "CHKDSK  EXE";
    else if (app_equal70(path, PRINT_ISO_PATH207)) packed = "PRINT   EXE";
    else if (app_equal70(path, SPOOL_ISO_PATH207)) packed = "SPOOLSV EXE";
    else if (app_equal70(path,AUDIO_ISO_PATH189))
        packed="AUDIOTSTEXE";
#ifdef REDE_USB_BOOT69
    int dbase_gui = 0;
#endif
    for (unsigned i = 0; i < sizeof graph_apps160 / sizeof graph_apps160[0]; i++)
        if (app_equal70(path, graph_apps160[i].path))
        {
            packed = graph_apps160[i].internal;
#ifdef REDE_USB_BOOT69
            dbase_gui = path[0] == 'D';
#endif
            break;
        }
    if (!packed)
    {
        for (unsigned i = 0; i < 12; i++)
            if (!path[i] || path[i] != prefix[i])
                return 0;
        packed = path + (tui ? 24 : 12);
        /* Do not allow direct DBASE access to any internal network image. */
        for (unsigned i = 0; i < sizeof net_apps232 / sizeof net_apps232[0]; i++)
            for (unsigned e = 0; e < 3; e++)
                if (app_equal70(packed, net_apps232[i].packed[e]))
                    return 0;
        if (app_equal70(packed, "FORMAT  EXE") || app_equal70(packed,"K32GUI  DLL") || fileImage261(packed, 0))
            return 0;
        for (unsigned i = 0; i < sizeof graph_apps160 / sizeof graph_apps160[0]; i++)
            if (app_equal70(packed, graph_apps160[i].internal))
                return 0;
    }
    for (unsigned i = 0; i < sizeof net_images70 / sizeof net_images70[0]; i++)
        if (app_equal70(packed, net_images70[i].packed))
        {
            int ok = s->service.cd && iso_image_progress357(s->service.cd,path,b,out,n,
                s->env->mouse_yield357);
#ifdef REDE_USB_BOOT69
            if (!ok && usb_media)
            {
                ul32 generation = 0;
                fat32 *f = usb_media_lookup69(usb_media, 'E', 0, &generation);
                if (f && generation == boot_generation69)
                    ok = ul_fat_image(f,
                                      (app_equal70(path,GUI_KERNEL_PATH386) || text267 || textnc296 || tui || dbase_gui ||
                                       network_image232(path) || fileImage261(path, 1) || app_equal70(packed,"AUDIOTSTEXE"))
                                          ? packed
                                          : path + 12,
                                      b, out, n);
            }
#endif
#if defined(BUNDLE) && !defined(REDE_ISO_ONLY55)
            /* Keep the same per-image SHA-256 checks as on optical media. */
            if (!ok && s->recovery235)
            {
                char recovery[24] = "DBASE      /";
                if (text267 || tui)
                    for (unsigned j = 0; j < 12; j++) recovery[12+j] = packed[j];
                ok = ul_shell_image54((void *)BUNDLE, text267 || tui ? recovery : path, b, out, n);
            }
#endif
            if (!ok)
                return 0;
            ul8 hash[32];
            sha256_sum75(*out, *n, hash);
            unsigned diff = 0;
            for (unsigned j = 0; j < 32; j++)
                diff |= hash[j] ^ net_images70[i].hash[j];
            if (*n != net_images70[i].size || diff)
            {
                b->release(b->ctx, *out);
                *out = 0;
                *n = 0;
                return 0;
            }
            return 1;
        }
    return 0;
}
/* The PE import name stays KERNEL32.DLL in both environments. */
static inline int gui_image386(void *ctx,const char *path,const ul_backend *b,ul8 **out,ul32 *n)
{
    if(app_equal70(path,DBASE_KERNEL_PATH386))
        path=GUI_KERNEL_PATH386;
    return app_image70(ctx,path,b,out,n);
}
/* One cooperative foreground command per console and a system-wide FTP service. */
static int app_error70(rede_app70 *r, const char *msg)
{
    r->status = APP70_FAILED;
    r->length = 0;
    while (*msg && r->length < sizeof r->output)
        r->output[r->length++] = (ul8)*msg++;
    return 0;
}
static void app_release117(shell_state54 *s, app_slot117 *slot)
{
    if (!slot->loader)
        return;
    if (slot == &s->ftp117)
        ul_ftp_disk_drop370(&s->service, &s->shared.platform);
    ul_process *p = ul_process_find(&s->processes, slot->pid);
    if (p)
    {
        ul32 pid = p->pid;
        if (s->service.format_space197 == p->space)
        {
            s->service.format_space197 = 0;
            if (s->service.format_owner141 == p->space)
            {
                s->service.format_pending = 0;
                s->service.format_owner141 = 0;
            }
        }
#ifdef REDE_RDP278
        for(unsigned k=0;k<16;k++)if(slot==&s->remote[k].app && s->remote[k].socket && s->service.net_call70){
            rede_net70 q={.version=REDE_NET70_ABI,.op=N70_TCP_CLOSE,.handle=s->remote[k].socket};
            (void)s->service.net_call70(&q);
        }
#endif
        ul_net_release117(&s->service, p->space);
        if(s->service.pcm_call187) {
            rede_pcm187 audio={0}; audio.version=PCM187_ABI; audio.op=PCM189_CLOSE; audio.queued=p->space;
            (void)s->service.pcm_call187(&audio,0);
        }
        if (p->state != UL_EXITED)
            ul_process_exit(&s->processes, pid, 0);
        (void)ul_loader_destroy50(slot->loader);
        (void)ul_process_reap(&s->processes, pid);
    }
    if (slot == &s->ftp117)
    {
        s->service.ftp_active117 = 0;
        s->service.ftp_space117 = 0;
    }
    else if (slot->pid && s->service.foreground141)
        s->service.foreground141--;
    if (slot->slice) release(s->env, slot->slice);
    release(s->env, slot->loader);
    zero(slot, sizeof *slot);
}
static int app_run117(shell_state54 *s, app_slot117 *slot, rede_app70 *r)
{
    ul32 result;
    ul_process *p = ul_process_find(&s->processes, slot->pid);
    if (!p)
    {
        app_release117(s, slot);
        return app_error70(r, "No network program active.\n");
    }
    /* Request is at the bottom of the mapped 64 KiB user stack. */
    ul32 va = UL_STACK_TOP - UL_STACK_SIZE;
    r->status = APP70_RUNNING;
    r->length = 0;
    r->prompt[0] = 0;
    int resume=slot->slice && slot->slice->resume;
    if (resume && r->op!=APP70_STEP)
    {
        if (r->op==APP70_STOP) slot->stop_pending=1;
        if (slot->background) r->status=APP70_BACKGROUND;
        zero(r->input,sizeof r->input);
        return 0;
    }
    int sliced=s==amiga_state174 && (r->op==APP70_STEP ||
        (r->op==APP70_START && (slot==&s->ftp117 || slot==&s->app70)));
    if (sliced && !slot->slice)
    {
        slot->slice=allocate(s->env,sizeof *slot->slice);
        if (slot->slice) zero(slot->slice,sizeof *slot->slice);
    }
    if ((sliced && !slot->slice) ||
        (!resume && !ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 1)))
        goto failed;
    int returned=sliced ? ul_call_slice_amiga(&slot->invoke,p->pid,p->entry,va,slot->slice,&result) :
                         ul_call_entry50(&slot->invoke,p->pid,p->entry,&va,1,0,&result);
    if (!returned || result) goto failed;
    if (sliced && slot->slice->resume)
    {
        if (slot->background) r->status=APP70_BACKGROUND;
        zero(r->input,sizeof r->input);
        return 0;
    }
    if (!ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 0) ||
        r->length > sizeof r->output || r->status < APP70_RUNNING || r->status > APP70_BACKGROUND ||
        (r->status == APP70_BACKGROUND && slot != &s->ftp117))
        goto failed;
    /* Never return password input to the shell or retain it on the stack. */
    zero(r->input, sizeof r->input);
    ul8 wiped[sizeof(rede_app70)] = {0};
    (void)ul_copy46(&s->shared.platform, p->space, va, wiped, sizeof wiped, 1);
    if (r->status == APP70_BACKGROUND)
    {
        slot->background = 1;
        slot->owner141 = 0;
    }
    if (r->status == APP70_DONE || r->status == APP70_FAILED || r->op == APP70_STOP)
    {
        if (r->status != APP70_FAILED)
            r->status = APP70_DONE;
        app_release117(s, slot);
    }
    else if (slot->stop_pending)
    {
        slot->stop_pending=0;
        r->op=APP70_STOP;
        return app_run117(s,slot,r);
    }
    return 0;
failed:
    app_release117(s, slot);
    return app_error70(r, "Network program stopped after execution error.\n");
}
static void app_cleanup70(shell_state54 *s)
{
    /* Normal shutdown first gives the FTP process a chance to remove partial
  * temporary uploads and close all listeners. A fault still releases TCP. */
    app_slot117 *slots[2] = {&s->app70, &s->ftp117};
    for (unsigned i = 0; i < 2; i++)
    {
        app_slot117 *t = slots[i];
        if (t->pid)
        {
            rede_app70 r = {0};
            r.version = REDE_APP70_ABI;
            r.op = APP70_STOP;
            (void)app_run117(s, t, &r);
        }
        app_release117(s, t);
    }
}
static void app_stop_slot141(shell_state54 *s, app_slot117 *t)
{
    if (t->pid)
    {
        rede_app70 r = {0};
        r.version = REDE_APP70_ABI;
        r.op = APP70_STOP;
        (void)app_run117(s, t, &r);
    }
    if (!t->stop_pending) app_release117(s, t);
}
static app_slot117 *app_owner_slot141(shell_state54 *s, ul32 space)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (s->gui[i].id && s->gui[i].kind == GUI_CONSOLE && s->gui[i].space141 == space)
            return &s->gui[i].command141;
    return space == s->service.shell_space70 ? &s->app70 : 0;
}
static int app_start_slot160(shell_state54 *s, app_slot117 *slot, const char *name, ul32 caller,
                             unsigned environment)
{
    char path[36] = "DBASE      /";
    int graphical = environment == NET_WIN232;
    const struct net_desc232 *tool = network_app232(name, 1);
    if (environment > NET_AMIGA232 || (!tool && environment == NET_AMIGA232))
        return 0;
    const char *netpath = tool ? 0
#ifdef REDE_RDP278
                          : graphical && app_equal70(name,"RDPSRV  EXE") ? "WIN32      /APPS       /RDPSRV  EXE"
#endif
                          : graphical && app_equal70(name, "FORMAT  EXE") ? FORMAT_ISO_PATH197
                          : graphical && app_equal70(name, "DISKINFOEXE") ? DISKINFO_ISO_PATH197
                          : graphical && app_equal70(name, "CHKDSK  EXE") ? CHKDSK_ISO_PATH197
                          : graphical && app_equal70(name, "PRINT   EXE") ? PRINT_ISO_PATH207
                          : graphical && app_equal70(name, "SPOOLSV EXE") ? SPOOL_ISO_PATH207
                          : app_equal70(name,"AUDIOTSTEXE") && graphical ? AUDIO_ISO_PATH189
                          : graphical ? fileImage261(name, 0) : 0;
    if (tool)
    {
        for (unsigned i = 0; i < 24; i++)
            path[i] = net_prefix232[environment][i];
        for (unsigned i = 0; i < 12; i++)
            path[24+i] = name[i];
    }
    else if (netpath)
    {
        unsigned i = 0;
        do
        {
            path[i] = netpath[i];
        } while (netpath[i++]);
    }
    else if (!graphical)
    {
        for (unsigned i = 12; i < 24; i++)
            path[i] = DBASE_TUI350[i];
        for (unsigned i = 0; i < 12; i++)
            path[24 + i] = name[i];
    }
    else
        for (unsigned i = 0; i < 12; i++)
            path[12 + i] = name[i];
    if (s->service.format_pending || (graphical && app_equal70(name, "FORMAT  EXE") &&
        (s->service.foreground141 || s->service.format_space197)))
        return 0;
    slot->loader = allocate(s->env, sizeof(*slot->loader));
    if (!slot->loader)
        return 0;
    zero(slot->loader, sizeof(*slot->loader));
    slot->invoke = s->invoke;
    slot->invoke.service.loader = slot->loader;
    slot->invoke.service.extension = ul_shell_service54;
    slot->invoke.service.extension_ctx = &s->service;
    ul_process *p = ul_spawn_source50(slot->loader, &s->processes, &s->shared.platform, &s->shared,
                                      &s->service.fs, path, 0, "DBASE      ", ul_dll_invoke50,
                                      &slot->invoke, graphical ? gui_image386 : app_image70, s);
    if (!p)
    {
        app_release117(s, slot);
        return 0;
    }
    slot->pid = p->pid;
    slot->owner141 = caller;
    if (graphical && app_equal70(name, "FORMAT  EXE"))
        s->service.format_space197 = p->space;
    if (slot != &s->ftp117)
        s->service.foreground141++;
    else
    {
        s->service.ftp_active117 = 1;
        s->service.ftp_space117 = p->space;
    }
    if (tool)
    {
        message(environment == NET_DBASE232 ? "NET232 /DBASE/NET/" :
                environment == NET_WIN232 ? "NET232 /WIN32/NET/" : "NET232 /AMIGA/NET/");
        message(tool->name);
        message("\n");
    }
    message("NET70 RING3 APP LOADED\n");
    return 1;
}
static int console_call232(shell_state54 *s, app_slot117 *own, ul32 caller,
                           unsigned environment, rede_app70 *r)
{
    app_slot117 *slot;
    if (r->op == APP70_START)
    {
        int ftp = app_equal70(r->program, "FTPSRV.EXE");
        if (ftp && (net_eq92(r->input, "STATUS") || net_eq92(r->input, "STOP")))
        {
            if (!s->ftp117.pid)
                return app_error70(r, "FTP server not running.\n");
            r->op = net_eq92(r->input, "STOP") ? APP70_STOP : APP70_STATUS;
            return app_run117(s, &s->ftp117, r);
        }
        if ((!own && !ftp) || (own && own->pid) ||
            (s->ftp117.pid && (ftp || (!s->ftp117.background && s->ftp117.owner141 == caller))))
            return app_error70(r, "A program is already active in this console or FTP is busy.\n");
        if ((s->ftp117.pid || s->service.foreground141) &&
            (net_eq92(r->program, "modload") || net_eq92(r->program, "modunload") ||
             net_eq92(r->program, "modstart") || net_eq92(r->program, "modstop")))
            return app_error70(r, "Stop FTP before changing kernel modules.\n");
        if (environment == NET_DBASE232 && kmod_app91(r))
            return 0;
        const struct net_desc232 *tool = network_app232(r->program, 0);
        const char *name = tool ? tool->packed[0] : 0;
        for (unsigned i = 0; !name && environment == NET_DBASE232 &&
             i < sizeof net_images70 / sizeof net_images70[0]; i++)
            if (net_images70[i].executable && app_equal70(r->program, net_images70[i].name))
            {
                name = net_images70[i].packed;
                break;
            }
        if (!name)
            return app_error70(r, "Program is not in the trusted network application set.\n");
        slot = ftp ? &s->ftp117 : own;
        if (!app_start_slot160(s, slot, name, caller, environment))
            return app_error70(
                r, "Network PE missing, changed, or could not be loaded. Rebuild ISO.\n");
    }
    else
    {
        slot = s->ftp117.pid && !s->ftp117.background && s->ftp117.owner141 == caller ? &s->ftp117
                                                                                      : own;
        if (!slot || !slot->pid)
            return app_error70(r, "No program active in this console.\n");
    }
    return app_run117(s, slot, r);
}

static int app_call70(void *ctx, rede_app70 *r)
{
    shell_state54 *s = ctx;
    ul32 caller = s->service.app_caller141;
    return console_call232(s, app_owner_slot141(s, caller), caller, NET_DBASE232, r);
}
static void ftp_tick232(shell_state54 *s)
{
    if (s->ftp117.pid && s->ftp117.background)
    {
        rede_app70 q = {.version = REDE_APP70_ABI, .op = APP70_STEP};
        ata_set_cursor_yield(s->env->mouse_yield357);
        app_run117(s, &s->ftp117, &q);
        ata_set_cursor_yield(0);
    }
}
static int ftp_owner232(shell_state54 *s, ul32 caller)
{
    return s->ftp117.pid && !s->ftp117.background && s->ftp117.owner141 == caller;
}
