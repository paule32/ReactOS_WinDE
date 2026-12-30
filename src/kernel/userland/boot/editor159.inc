/* One PE process per graphical editor. The only kernel-owned app data is a
 * fixed-size presentation snapshot and a process/loader reference. */
#include "../../../userland/win32/editor159.h"
#include "../../../userland/win32/panel159.h"
#include "../../../userland/win32/registry160.h"
#include "../../../userland/win32/apps160.h"
#include "../../../userland/win32/display359_wire.h"
#include "../../../userland/win32/gfxmon296.h"
_Static_assert(sizeof(editor158) == 4644, "legacy view offsets");
_Static_assert(offsetof(editor159_wire,styles215)-offsetof(editor159_wire,view)==7236,"rich wire raster offset");
_Static_assert(offsetof(editor159_wire,wordpad_cell)-offsetof(editor159_wire,view)==15432,
               "WordPad grid raster offset");
#include "../../../userland/win32/mdi240.h"
static void pci_snapshot359(dev295_snapshot *);
typedef struct graph_slot159
{
    struct graph_slot159 *runtime[2];
#ifdef REDE_RDP278
    remote_slot278 *remote;
#endif
    void *pixels247;
    unsigned pixel_capacity392;
    u8 *wordpad_atlas;
    unsigned wordpad_atlas_capacity;
    u8 *wordpad_draw;
    unsigned wordpad_draw_capacity;
    unsigned origin247,pid247;
    char catalog247[96];
    app_slot117 app, network160;
    unsigned devmgr295, gfxmon296, display350;
    unsigned kind, view_w168, view_h168, net_status169;
    union
    {
        editor159_wire wire;
        panel159_wire panel;
        font160_wire font;
        dos164_wire dos;
        explorer168_wire explorer;
        mdi240 mdi;
    };
} graph_slot159;
#define GRAPH_LIMIT238 (WDM155_MAX_WINDOWS-3u)
static graph_slot159 *graph159[GRAPH_LIMIT238];
_Static_assert(offsetof(editor159_wire,wordpad_mask_va)-offsetof(editor159_wire,view)==15440,
               "WordPad TTF atlas offset");
_Static_assert(offsetof(editor159_wire,wordpad_rows)-offsetof(editor159_wire,view)==15456 &&
               sizeof(wordpad_draw)==8 && sizeof(wordpad_draw_row)==12,
               "WordPad proportional presentation wire");
_Static_assert(sizeof(editor159_wire)<UL_STACK_SIZE/2,"Editor wire leaves room for the PE stack");
_Static_assert(sizeof(registry160_wire)<UL_STACK_SIZE/2,"Registry wire leaves room for the PE stack");
_Static_assert(offsetof(mdi240,count)==804+2244 && offsetof(mdi240,items)==804+2244+8,
               "MDI assembler raster offsets");
#include "savefile362.inc"
static const struct graph_desc160 *pending160;
#include "launch160.h"
static unsigned boot_fat_subsystem160(shell_state54 *s, const char *name)
{
    char path[256];
    if (!launch_fat_path160(name, path) || s->service.format_pending)
        return 0;
    fat32 local, *fs = &s->service.fs;
    if (!s->service.mounted)
    {
        ul32 capacity = 0;
        if (!s->service.read || !s->service.probe || s->service.probe(s->service.disk, &capacity) ||
            fat_mount(&local, s->service.disk, s->service.read, 0, capacity))
            return 0;
        fs = &local;
    }
    fatfile f;
    ul8 dos[64], pe[94];
    ul32 got;
    if (fat_open(fs, path, &f) || f.size < 64 || fat_read(&f, dos, sizeof dos, &got) ||
        got != sizeof dos)
        return 0;
    ul32 offset = launch_u32_160(dos + 60);
    if (offset > f.size || f.size - offset < sizeof pe || fat_seek(&f, offset) ||
        fat_read(&f, pe, sizeof pe, &got) || got != sizeof pe)
        return 0;
    return launch_pe160(dos, pe);
}
#define LAUNCH_TEXT160 ((const struct graph_desc160*)(uintptr_t)0xfffffffeu)
static unsigned boot_iso_probe287(shell_state54 *s,const char *path)
{
    iso_node55 f;
    ul8 dos[64], pe[94];
    if (!iso_lookup55(&s->iso, path, &f) || (f.flags & 2) || f.size < 64 ||
        !iso_read55(&s->iso, &f, 0, dos, sizeof dos))
        return 0;
    unsigned offset = launch_u32_160(dos + 60);
    if (offset > f.size || f.size - offset < sizeof pe ||
        !iso_read55(&s->iso, &f, offset, pe, sizeof pe))
        return 0;
    return launch_pe160(dos, pe);
}
static unsigned boot_subsystem160(shell_state54 *s, const char *dir, const char *file)
{
    char path[64];unsigned n=0;
    while(*dir && n<sizeof path-1)path[n++]=*dir++;
    while(*file && n<sizeof path-1)path[n++]=*file++;
    if(*dir||*file)return 0;
    path[n]=0;return boot_iso_probe287(s,path);
}
static unsigned graph_subsystem350(shell_state54 *s, const struct graph_desc160 *d)
{
    return boot_subsystem160(s,d->path[0]=='D'?"/DBASE/GUI/":"/WIN32/APPS/",d->name);
}
/* Additional explicit ISO paths are diagnostic only. Convert the existing
 * strict FAT 8.3 path syntax back to a normal absolute ISO name. */
static unsigned boot_iso_explicit287(shell_state54 *s,const char *name)
{
    if((name[0]=='D'||name[0]=='d')&&name[1]==':')name+=2;
    if(*name!='/'&&*name!='\\')return 0;
    char path[256]="C:",packed[256];unsigned n=2;
    while(*name&&n<sizeof path-1)path[n++]=*name++;
    if(*name)return 0;
    path[n]=0;
    if(!launch_fat_path160(path,packed))return 0;
    n=0;
    for(const char *p=packed;*p;p+=12){
        path[n++]='/';
        for(unsigned j=0;j<8&&p[j]!=' ';j++)path[n++]=p[j];
        if(p[8]!=' '){path[n++]='.';for(unsigned j=8;j<11&&p[j]!=' ';j++)path[n++]=p[j];}
        if(!p[11])break;
    }
    path[n]=0;return boot_iso_probe287(s,path);
}
/* Shared DOS21 classification. Explicit paths never fall back to another
 * subsystem. Unqualified GUI names prefer WIN32; text names prefer DBASE. */
static unsigned boot_probe287(shell_state54 *s,const char *name,int gui)
{
    if((name[0]=='C'||name[0]=='c')&&name[1]==':')
        return boot_fat_subsystem160(s,name);
    char upper[16];unsigned area;
    if(!launch_name160(name,upper,&area))return boot_iso_explicit287(s,name);
    if(area==LAUNCH_WIN32)return boot_subsystem160(s,"/WIN32/APPS/",upper);
    if(area==LAUNCH_DBASE_GUI)return boot_subsystem160(s,"/DBASE/GUI/",upper);
    if(area==LAUNCH_DBASE_TUI)return boot_subsystem160(s,"/DBASE/TUI/",upper);
    if(area==LAUNCH_DBASE){unsigned sub=boot_subsystem160(s,"/DBASE/",upper);return sub?sub:boot_subsystem160(s,"/DBASE/APPS/",upper);}
    unsigned sub=boot_subsystem160(s,gui?"/WIN32/APPS/":"/DBASE/",upper);
    if(!sub&&!gui)sub=boot_subsystem160(s,"/DBASE/TUI/",upper);
    if(!sub&&!gui)sub=boot_subsystem160(s,"/DBASE/APPS/",upper);
    if(!sub)sub=boot_subsystem160(s,gui?"/DBASE/":"/WIN32/APPS/",upper);
    return sub?sub:(gui?boot_subsystem160(s,"/DBASE/APPS/",upper):0);
}
/* DBRUN is a separate trusted catalog image. Its standalone view uses
   the same WDM window class and wire layout as the interpreter. */
static struct graph_desc160 standalone268;
static char argument268[sizeof(((run240 *)0)->path)];
static const struct graph_desc160 *boot_launch160(const char *name)
{
    pending160 = 0;
    argument268[0] = 0;
    if (!desktop153 || !name)
        return 0;
    char upper[16];
    unsigned area;
    static const char runPrefix[] = "DBRUN ";
    unsigned prefix = 0;
    while (runPrefix[prefix] && name[prefix] == runPrefix[prefix])
        prefix++;
    if (prefix == sizeof runPrefix - 1)
    {
        const char *path = name + prefix;
        if ((path[0] != 'C' && path[0] != 'D') || path[1] != ':' || path[2] != '/')
            return 0;
        unsigned n = 0;
        while (n < sizeof argument268 - 1 && path[n])
            n++;
        if (n <= 3 || path[n])
            return 0;
        for (unsigned i = 0; i < sizeof graph_apps160 / sizeof graph_apps160[0]; i++)
            if (graph_apps160[i].kind == DBRUN267 &&
                graph_subsystem350(desktop153, &graph_apps160[i]) == 2)
            {
                standalone268 = graph_apps160[i];
                standalone268.kind = RUN240;
                for (unsigned j = 0; j <= n; j++)
                    argument268[j] = path[j];
                pending160 = &standalone268;
                return pending160;
            }
        return 0;
    }
    if ((name[0] == 'C' || name[0] == 'c') && name[1] == ':')
        return boot_fat_subsystem160(desktop153, name) == 3 ? LAUNCH_TEXT160 : 0;
    if (!launch_name160(name, upper, &area))
        return boot_probe287(desktop153,name,1)==3?LAUNCH_TEXT160:0;
    if (area != LAUNCH_DBASE && area != LAUNCH_DBASE_TUI)
    {
        for (unsigned i = 0; i < sizeof graph_apps160 / sizeof graph_apps160[0]; i++)
            if (graph_apps160[i].kind!=DBRUN267 && graph_apps160[i].kind!=SAVE362_KIND &&
                (area!=LAUNCH_DBASE_GUI || graph_apps160[i].path[0]=='D') &&
                app_equal70(upper, graph_apps160[i].name))
            {
                unsigned subsystem = area==LAUNCH_WIN32
                    ? boot_subsystem160(desktop153,"/WIN32/APPS/",upper)
                    : graph_subsystem350(desktop153,&graph_apps160[i]);
                if (subsystem == 3)
                    return LAUNCH_TEXT160;
                if (subsystem != 2)
                    return 0;
                pending160 = &graph_apps160[i];
                return pending160;
            }
    }
    if (boot_probe287(desktop153,name,1)==3)
        return LAUNCH_TEXT160;
    return 0;
}

static void graph_release159(shell_state54 *s, graph_slot159 *g)
{
    if (!g)
        return;
    if(g->pixels247){release(s->env,g->pixels247);g->pixels247=0;}
    g->pixel_capacity392=0;
    if (g->wordpad_atlas)
    {
        release(s->env,g->wordpad_atlas);
        g->wordpad_atlas=0;
        g->wordpad_atlas_capacity=0;
    }
    if (g->wordpad_draw)
    {
        release(s->env,g->wordpad_draw);
        g->wordpad_draw=0;
        g->wordpad_draw_capacity=0;
    }
    for(unsigned i=0;i<2;i++)if(g->runtime[i]){
        graph_release159(s,g->runtime[i]);
        release(s->env,g->runtime[i]);
        g->runtime[i]=0;
    }
    if (g->app.loader && ftp_owner232(s, g->app.loader->space))
        app_stop_slot141(s, &s->ftp117);
    app_stop_slot141(s, &g->network160);
    if (!g->app.loader)
        return;
    if(g->display350)v351_drop(&s->service.video351,g->app.loader->space);
    ul_process *p = ul_process_find(&s->processes, g->app.pid);
    if (p)
    {
        ul32 pid = p->pid;
        if (p->state != UL_EXITED)
            ul_process_exit(&s->processes, pid, 0);
        (void)ul_loader_destroy50(g->app.loader);
        (void)ul_process_reap(&s->processes, pid);
    }
    release(s->env, g->app.loader);
    zero(&g->app, sizeof g->app);
    if ((g->kind == 1 || g->kind == IDE240 || g->kind == PAINT247) && s->service.gui_documents)
        s->service.gui_documents--;
}
/* Only the interpreter receives the input polling service. Other graphics
   processes continue to use the ordinary shell service unchanged. */
static ul32 interpreter_call263(void *ctx, ul_platform43 *p, ul32 space, ul32 fn, ul32 a, ul32 b)
{
    shell_state54 *s = ctx;
    if (fn == REDE_BREAK263)
    {
        if (a || b || !s->env->poll_break263) return REDE54_ERR;
        if (s->service.read_break263)
        {
            s->service.read_break263 = 0;
            return 1;
        }
        return s->env->poll_break263();
    }
    if (fn == REDE54_FS) s->service.poll_read263 = s->env->poll_break263;
    ul32 result = ul_shell_service54(&s->service, p, space, fn, a, b);
    s->service.poll_read263 = 0;
    return result;
}
/* Hosted clients use the file dialog broker. Video and wallpaper changes
 * still require the hash-bound DISPLAY.EXE address space. */
static ul32 hosted_call362(void *ctx,ul_platform43 *p,ul32 space,ul32 fn,ul32 a,ul32 b){
    shell_state54 *s=ctx;
    int display=0;
    for (unsigned i=0;i<GRAPH_LIMIT238;++i) {
        graph_slot159 *g=graph159[i];
        if (g && g->display350 && g->app.loader && g->app.loader->space==space) { display=1; break; }
    }
    if (fn==REDE54_FS && !b) {
        rede_request54 r;
        if (ul_user_range(p,space,a,sizeof r,0) && ul_copy46(p,space,a,&r,sizeof r,0)) {
            if (r.op==R54_SAVE_DIALOG362) return save_service362(s,p,space,a,&r);
            if (r.op==R54_WALLPAPER361)
                return display && r.version==REDE54_ABI &&
                       r.length==sizeof(wallpaper361_request) ? wallpaper_set361(s,p,space,r.buffer) : REDE54_ERR;
        }
    }
    s->service.video_ui_space351=display?space:0;
    ul32 rc=ul_shell_service54(&s->service,p,space,fn,a,b);
    s->service.video_ui_space351=0;return rc;
}
static int graph_start159(shell_state54 *s, graph_slot159 *g, unsigned kind)
{
    /* Default editor path: WIN32      /APPS       /EDIT    EXE. The catalog
  * is generated from build metadata rather than a command-name switch. */
    const struct graph_desc160 *d = pending160;
    pending160 = 0;
    if (!d || d->kind != kind)
    {
        d = 0;
        for (unsigned i = 0; i < sizeof graph_apps160 / sizeof graph_apps160[0]; i++)
            if (graph_apps160[i].kind == kind)
            {
                d = &graph_apps160[i];
                break;
            }
    }
    if (!d || graph_subsystem350(s, d) != 2)
        return 0;
    if (d == &standalone268)
    {
        for (unsigned i = 0; i < sizeof g->mdi.run.path; i++)
            if (!(g->mdi.run.path[i] = argument268[i]))
                break;
        argument268[0] = 0;
        message("DBRUN268 GUI COMMAND\n");
    }
    const char *path = d->path;
    g->kind = kind;
    g->devmgr295 = app_equal70(d->name,"DEVMGR.EXE");
    g->gfxmon296 = app_equal70(d->name,"GFXMON.EXE");
    g->display350 = app_equal70(d->name,"DISPLAY.EXE");
    g->view_w168 = g->view_h168 = g->net_status169 = 0;
    g->app.loader = allocate(s->env, sizeof(*g->app.loader));
    if (!g->app.loader)
        return 0;
    zero(g->app.loader, sizeof(*g->app.loader));
    g->app.invoke = s->invoke;
    g->app.invoke.service.loader = g->app.loader;
    g->app.invoke.service.extension = ul_shell_service54;
    g->app.invoke.service.extension_ctx = &s->service;
    if(file_dialog_owner364(kind) || kind==SAVE362_KIND){g->app.invoke.service.extension=hosted_call362;g->app.invoke.service.extension_ctx=s;}
    if (kind == RUN240 || kind == DBRUN267)
    {
        g->app.invoke.service.extension = interpreter_call263;
        g->app.invoke.service.extension_ctx = s;
    }
    ul_process *p = ul_spawn_source50(g->app.loader, &s->processes, &s->shared.platform, &s->shared,
                                      &s->service.fs, path, 0, "DBASE      ", ul_dll_invoke50,
                                      &g->app.invoke, gui_image386, s);
    if (!p)
    {
        release(s->env, g->app.loader);
        g->app.loader = 0;
        return 0;
    }
    g->app.pid = p->pid;
    if(kind==RUN240 || kind==DBRUN267 || kind==PAINT247 || kind==HELP254 || kind==HOSTWIN357 || kind==DISPLAY359 || kind==SAVE362_KIND){
        ul_backend *b=&s->processes.ops;
        if(!b->map(b->ctx,p->space,UL_DBASE_STACK_BASE201,0,UL_DBASE_STACK_SIZE201,0xc0000000u)){
            graph_release159(s,g);
            return 0;
        }
        p->stack=UL_DBASE_STACK_TOP201;
    }
    if (kind == 1 || kind == IDE240 || kind == PAINT247)
        s->service.gui_documents++;
    if(kind==HELP254)message("HELP254 RING3 LOADED\n");
    if(kind==PAINT247)message("PAINT247 RING3 LOADED\n");
    message(kind == 1 ? "EDIT159 RING3 APP LOADED\n" : "PANEL159 RING3 APP LOADED\n");
    return 1;
}
/* Start/step SPOOLSV only after the Ring-3 editor has published a complete
 * RPT file. No untrusted path is accepted from the editor. */
static void graph_print215(shell_state54 *s,graph_slot159 *g,ul32 caller,unsigned id)
{
    rede_app70 r={0};r.version=REDE_APP70_ABI;
    if(id){
        if(g->network160.pid){const char *m="Print queued locally; another job is sending";zero(g->wire.view.status,64);for(unsigned i=0;m[i];i++)g->wire.view.status[i]=m[i];return;}
        if(id>2048||!app_start_slot160(s,&g->network160,"SPOOLSV EXE",caller,1)){
            const char *m="Print retained locally; cannot start SPOOLSV";zero(g->wire.view.status,64);for(unsigned i=0;m[i];i++)g->wire.view.status[i]=m[i];return;}
        r.op=APP70_START;const char *name="SPOOLSV.EXE",*arg="AUTO C:\\SPOOL\\P0000000.RPT";
        for(unsigned i=0;name[i];i++)r.program[i]=name[i];
        for(unsigned i=0;arg[i];i++)r.input[i]=arg[i];
        for(int i=21;i>=15;i--){r.input[i]=(char)('0'+id%10);id/=10;}
    }else r.op=APP70_STEP;
    app_run117(s,&g->network160,&r);
    if(r.status==APP70_DONE||r.status==APP70_FAILED){
        const char *m=r.status==APP70_DONE?"Host accepted print job; local copy retained":"Print failed/unknown; local copy retained";
        zero(g->wire.view.status,64);for(unsigned i=0;m[i];i++)g->wire.view.status[i]=m[i];
    }
}
static ul32 wordpad_copy372(shell_state54 *s,ul32 space,ul32 va,unsigned bytes,
                              u8 **buffer,unsigned *allocated)
{
    if (!va || !bytes || !ul_user_range(&s->shared.platform,space,va,bytes,0))
        return 0;
    if (bytes>*allocated)
    {
        unsigned capacity=*allocated ? *allocated*2 : 8192;
        if (capacity<bytes) capacity=bytes;
        u8 *fresh=allocate(s->env,capacity);
        if (!fresh) return 0;
        if (*buffer) release(s->env,*buffer);
        *buffer=fresh;
        *allocated=capacity;
    }
    return ul_copy46(&s->shared.platform,space,va,*buffer,bytes,0) ?
           (ul32)(uintptr_t)*buffer : 0;
}
static void wordpad_snapshot372(shell_state54 *s, graph_slot159 *g, ul32 space)
{
    editor159_wire *w=&g->wire;
    if (!w->wordpad_cell) return;
    unsigned stride=w->wordpad_cell*w->wordpad_line;
    if (w->wordpad_masks && w->wordpad_masks<=WP_TTF_MASK_LIMIT/stride)
        w->wordpad_mask_va=wordpad_copy372(s,space,w->wordpad_mask_va,w->wordpad_masks*stride,
                                            &g->wordpad_atlas,&g->wordpad_atlas_capacity);
    else w->wordpad_mask_va=0;
    if (!w->wordpad_mask_va) w->wordpad_masks=0;

    unsigned limit=(w->cols+2*WP_MASK_WIDTH+4)*w->rows;
    if (w->wordpad_draw_count<=limit)
        w->wordpad_draw_va=wordpad_copy372(s,space,w->wordpad_draw_va,
                            w->wordpad_draw_count*sizeof(wordpad_draw),
                            &g->wordpad_draw,&g->wordpad_draw_capacity);
    else w->wordpad_draw_va=0;
    if (!w->wordpad_draw_va) w->wordpad_draw_count=0;
    for (unsigned r=0;r<w->rows;r++)
    {
        wordpad_draw_row *row=&w->wordpad_rows[r];
        if (row->start>w->wordpad_draw_count || row->count>w->wordpad_draw_count-row->start)
            row->start=row->count=0;
        if (row->select_lo>row->select_hi || row->select_hi>w->cols)
            row->select_lo=row->select_hi=0;
    }
}
static editor158 *boot_editor159(const ul32 *q)
{
    shell_state54 *s = desktop153;
    if (!s || !q || q[0] > ED_FILE_EVENT364 || q[1] < 4 || q[1] > WDM155_MAX_WINDOWS)
        return 0;
    ul32 op = q[0], slot = q[1], a = q[2], b = q[3];
    graph_slot159 *g = graph159[slot - 4];
    if (op==ED_FILE_EVENT364 && !a && save362.owner==slot &&
        save362.opening && !save362.helper) save_complete362(s,REDE_SAVE_FAILED);
    if (op == 7)
    {
        save_window_closed362(s,slot);
        if (g)
        {
            if (g->kind==HOSTWIN357 && g->app.loader) {
                ul_process *p=ul_process_find(&s->processes,g->app.pid);
                ul32 va=UL_STACK_TOP-UL_STACK_SIZE, result;
                panel159_wire closing={.version=PANEL159_ABI,.op=7,.kind=HOSTWIN357,.slot=slot};
                if (p && ul_copy46(&s->shared.platform,p->space,va,&closing,sizeof closing,1))
                    (void)ul_call_entry50(&g->app.invoke,p->pid,p->entry,&va,1,0,&result);
            }
            graph_release159(s, g);
            release(s->env, g);
            graph159[slot - 4] = 0;
        }
        return 0;
    }
    if (op == 0)
    {
        if (!g)
        {
            g = allocate(s->env, sizeof *g);
            if (!g)
                return 0;
            zero(g, sizeof *g);
            graph159[slot - 4] = g;
        }
        else
            graph_release159(s, g);
        if (!graph_start159(s, g, 1))
            return 0;
    }
    if (!g || !g->app.loader || g->kind != 1)
        return 0;
    ul_process *p = ul_process_find(&s->processes, g->app.pid);
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
    g->wire.version = ED159_ABI;
    g->wire.op = op;
    g->wire.slot = slot;
    g->wire.a = a;
    g->wire.b = b;
    g->wire.wordpad_mask_va = g->wire.wordpad_masks = 0;
    g->wire.wordpad_draw_va = g->wire.wordpad_draw_count = 0;
    if (!p || !ul_copy46(&s->shared.platform, p->space, va, &g->wire, sizeof g->wire, 1) ||
        !ul_call_entry50(&g->app.invoke, p->pid, p->entry, &va, 1, 0, &result) || result ||
        !ul_copy46(&s->shared.platform, p->space, va, &g->wire, sizeof g->wire, 0) ||
        g->wire.version != ED159_ABI || g->wire.op != op || g->wire.slot != slot ||
        g->wire.a != a || g->wire.b != b || g->wire.view.mode > 4 || g->wire.view.nd > 5 ||
        g->wire.view.nf > 5 || g->wire.view.closed > 1 || g->wire.view.view != 0 ||
        g->wire.view.col > (g->wire.wordpad_cell ? WP_VIEW_WIDTH : 100u) ||
        (g->wire.view.row > 34 && g->wire.view.row != 0xffffffffu) ||
        g->wire.cols > (g->wire.wordpad_cell ? WP_VIEW_WIDTH : 100u) || g->wire.rows > 34 || g->wire.flags > 63 || !g->wire.dialog_rows ||
        g->wire.dialog_rows > ED166_LIST_ROWS || g->wire.drive < 'C' || g->wire.drive > 'Z' ||
        (g->wire.wordpad_cell ? (g->wire.wordpad_cell<6 || g->wire.wordpad_cell>WP_MASK_WIDTH ||
            g->wire.wordpad_line<16 || g->wire.wordpad_line>52) : g->wire.wordpad_line!=0))
    {
        graph_release159(s, g);
        zero(&g->wire, sizeof g->wire);
        g->wire.view.closed = 1;
        return &g->wire.view;
    }
    wordpad_snapshot372(s,g,p->space);
    editor158 *v = &g->wire.view;
    if (v->dp > g->wire.dir_total)
        v->dp = g->wire.dir_total;
    if (v->fp > g->wire.file_total)
        v->fp = g->wire.file_total;
    if (g->wire.dir_total <= g->wire.dialog_rows)
        v->dp = 0;
    else if (v->dp > g->wire.dir_total - g->wire.dialog_rows)
        v->dp = g->wire.dir_total - g->wire.dialog_rows;
    if (g->wire.file_total <= g->wire.dialog_rows)
        v->fp = 0;
    else if (v->fp > g->wire.file_total - g->wire.dialog_rows)
        v->fp = g->wire.file_total - g->wire.dialog_rows;
    if (!g->wire.rows || !g->wire.cols)
    {
        g->wire.flags &= 15;
        v->row = 0xffffffffu;
    }
    if (g->wire.total_rows <= g->wire.rows)
    {
        g->wire.flags &= ~16u;
        g->wire.first = 0;
    }
    else if (g->wire.first > g->wire.total_rows - g->wire.rows)
        g->wire.first = g->wire.total_rows - g->wire.rows;
    if (g->wire.total_cols <= g->wire.cols)
    {
        g->wire.flags &= ~32u;
        g->wire.left = 0;
    }
    else if (g->wire.left > g->wire.total_cols - g->wire.cols)
        g->wire.left = g->wire.total_cols - g->wire.cols;
    if (v->row >= g->wire.rows || v->col >= g->wire.cols)
        v->row = 0xffffffffu;
    v->data[ED158_CAP - 1] = 0;
    v->status[63] = 0;
    v->dir[127] = 0;
    v->name[15] = 0;
    v->path[127] = 0;
    g->wire.position[31] = 0;
    for (unsigned i = 0; i < 5; i++)
    {
        v->dirs[i][15] = 0;
        v->files[i][15] = 0;
    }
    g->wire.dialog_name[127] = 0;
    if (g->wire.name_cursor193 > 127) g->wire.name_cursor193 = 127;
    g->wire.name_focus193 = !!g->wire.name_focus193;
    g->wire.dir_selected193 &= 0xffffffu;
    for (unsigned i = 0; i < ED166_LIST_ROWS; i++)
    {
        g->wire.dialog_dirs[i][ED166_LABEL - 1] = 0;
        g->wire.dialog_files[i][ED166_LABEL - 1] = 0;
    }
    for (unsigned i = 0; i < 34; i++)
    {
        if (g->wire.sel_lo[i] > g->wire.cols || g->wire.sel_hi[i] > g->wire.cols ||
            g->wire.sel_lo[i] > g->wire.sel_hi[i])
            g->wire.sel_lo[i] = g->wire.sel_hi[i] = 0;
    }
    if (v->closed)
        graph_release159(s, g);
    else if(g->wire.job215 && ((op==3&&a==28)||(op==2&&a==16)))
        graph_print215(s,g,p->space,g->wire.job215);
    g->wire.job215=0;
    if (!v->closed)
        g->wire.flags|=(unsigned)file_dialog_mode364(slot)<<ED_FILE_SHIFT364;
    return v;
}

/* Shared staging surface for trusted-size PE32 output. A resize is followed
 * by a complete client raster, so old strides must not be copied. */
static int graph_pixels392(shell_state54 *s,graph_slot159 *g,unsigned width,unsigned height)
{
    if (!width || width>REDE_DESKTOP_WIDTH || !height || height>REDE_DESKTOP_HEIGHT)
        return 0;
    unsigned bytes=width*height*2u;
    if (bytes>g->pixel_capacity392) {
        void *pixels=allocate(s->env,bytes);
        if (!pixels) return 0;
        if (g->pixels247) release(s->env,g->pixels247);
        g->pixels247=pixels;
        g->pixel_capacity392=bytes;
    }
    return 1;
}

#include "mdi240.inc"
/* A nested NC32 owns a distinct PE process, but shares its parent DOS
 * window. The supervisor temporarily routes the same slot to that child.
 * No foreign pointers or IPC addresses are accepted from the application. */
static void pci_snapshot359(dev295_snapshot *snap)
{
    zero(snap,sizeof *snap);
    unsigned flags,old;
    __asm__ volatile("pushfl; popl %0; cli":"=r"(flags)::"memory");
    old=pci_in32(0xcf8);
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++) {
        unsigned bdf=(d<<11)|(f<<8), addr=0x80000000u|bdf, ids=pci_read56(addr,0);
        if((ids&65535u)==65535u || !(ids&65535u))continue;
        if(snap->count==64){snap->truncated=1;continue;}
        snap->rows[snap->count++]=(dev295_record){bdf,ids,pci_read56(addr,8),pci_read56(addr,0x3c)&255u};
    }
    pci_out32(0xcf8,old);
    __asm__ volatile("pushl %0; popfl"::"r"(flags):"memory","cc");
}
static const char *nc_paths296;
#include "popup383.inc"
static int reg_frame382(shell_state54 *s,graph_slot159 *g,ul32 space,ul32 va,
                       unsigned width,unsigned height,unsigned full)
{
    reg382_frame f;
    if (!ul_copy46(&s->shared.platform,space,va+offsetof(registry160_wire,frame),&f,sizeof f,0) ||
        f.close>1 || !f.pixels || f.pixels>UINT32_MAX-width*height*2u || (g->panel.focus>1))
        return 0;
    unsigned left=f.dirty_from&65535u, top=f.dirty_from>>16;
    unsigned right=f.dirty_to&65535u, bottom=f.dirty_to>>16;
    if (full && (left!=4 || top!=24 || right!=width-4 || bottom!=height-4))
        return 0;
    if (f.dirty_from || f.dirty_to) {
        if (left<4 || top<24 || left>=right || top>=bottom || right>width-4 || bottom>height-4)
            return 0;
        if (!graph_pixels392(s,g,width,height)) return 0;
        unsigned line_bytes=2u*(right-left);
        for (unsigned y=top;y<bottom;++y) {
            unsigned off=2u*(y*width+left);
            if (!ul_copy46(&s->shared.platform,space,f.pixels+off,
                           (u8 *)g->pixels247+off,line_bytes,0)) return 0;
        }
    }
    if (!g->pixels247) return 0;
    g->view_w168=width; g->view_h168=height;
    g->mdi.count=1;
    g->mdi.items[0]=(draw240){4,24,(uint16_t)(width-8),(uint16_t)(height-28),0,3};
    g->panel.adapter=(ul32)(uintptr_t)g->pixels247;
    g->panel.automatic=width;
    g->panel.help<<=4;  /* Horizontal resize uses the shared MDI cursor flags. */
    g->panel.available=f.dirty_from;
    g->panel.selected=f.dirty_to;
    return f.close?2:1;
}

static unsigned reg_bound382(unsigned a,unsigned b,int upper)
{
    return upper?(a>b?a:b):(a<b?a:b);
}

static panel159_wire *reg_union382(panel159_wire *w,unsigned a,unsigned b)
{
    if (!w || !b) return w;
    if (!w->selected) { w->available=a; w->selected=b; }
    else {
        unsigned left=reg_bound382(a&65535u,w->available&65535u,0);
        unsigned top=reg_bound382(a>>16,w->available>>16,0);
        unsigned right=reg_bound382(b&65535u,w->selected&65535u,1);
        unsigned bottom=reg_bound382(b>>16,w->selected>>16,1);
        w->available=left|(top<<16);
        w->selected=right|(bottom<<16);
    }
    return w;
}

static panel159_wire *boot_panel159(const ul32 *q)
{
    shell_state54 *s = desktop153;
    if (!s || !q || q[0] > 7 || q[1] < 4 || q[1] > WDM155_MAX_WINDOWS || !panel159_valid_kind(q[4]))
        return 0;
    ul32 op = q[0], slot = q[1], kind = q[4];
    unsigned prepare_before=save362.prepare;
    graph_slot159 *g = graph159[slot - 4];
    if (kind==SAVE362_KIND && op==0 && (!save362.opening || q[2]!=save362.owner || save362.helper))
        return 0;
    if (op==7) save_window_closed362(s,slot);
    if (op==6 && q[3]==REDE_FILE_DIALOG_EVENT && save362.owner==slot &&
        save362.opening && !save362.helper) save_complete362(s,REDE_SAVE_FAILED);

    if(g&&kind==APP160_DOS&&op!=0&&op!=7&&g->runtime[0]){
        graph_slot159 *child=g->runtime[0];
        graph159[slot-4]=child;
        panel159_wire *reply=boot_panel159(q);
        graph159[slot-4]=g;
        if(reply&&reply->mode!=1)return reply;
        graph_release159(s,child);release(s->env,child);g->runtime[0]=0;
        g->panel.mode=0;
        return &g->panel;
    }
    if (op == 7)
    {
        if (kind==REG160_KIND) popup_drop383(s,slot);
        if (g)
        {
            if ((g->kind==HOSTWIN357 || g->kind==DISPLAY359 || g->kind==SAVE362_KIND) && g->app.loader) {
                ul_process *owner=ul_process_find(&s->processes,g->app.pid);
                ul32 stack=UL_STACK_TOP-UL_STACK_SIZE, result;
                panel159_wire closing={.version=PANEL159_ABI,.op=7,.kind=g->kind,.slot=slot};
                if (owner && ul_copy46(&s->shared.platform,owner->space,stack,&closing,sizeof closing,1))
                    (void)ul_call_entry50(&g->app.invoke,owner->pid,owner->entry,&stack,1,0,&result);
            }
            graph_release159(s, g);
            release(s->env, g);
            graph159[slot - 4] = 0;
        }
        return 0;
    }
    if (op == 0)
    {
        if (kind==REG160_KIND) popup_drop383(s,slot);
        if (!g)
        {
            g = allocate(s->env, sizeof *g);
            if (!g)
                return 0;
            zero(g, sizeof *g);
            graph159[slot - 4] = g;
        }
        else
            graph_release159(s, g);
        zero(&g->panel, sizeof g->panel);
        if (!graph_start159(s, g, kind))
            return 0;
    }
    int registry_file=kind==REG160_KIND && op==MDI_WHEEL && q[3]==REDE_FILE_DIALOG_EVENT;
    if (!g || !g->app.loader || g->kind != kind ||
        (!registry_file && op > (kind >= IDE240 || kind==REG160_KIND ? 6u :
            (kind == APP160_DOS || kind == APP160_EXPLORER) ? 5u : 3u)))
        return 0;
    if (registry_file && save362.owner==slot && save362.opening && !save362.helper)
        save_complete362(s,REDE_SAVE_FAILED);
    if (op==1 && kind==REG160_KIND &&
        (q[2]<64 || q[3]<48 ||
         (g->view_w168==(q[2]>REDE_DESKTOP_WIDTH?REDE_DESKTOP_WIDTH:q[2]) && g->view_h168==(q[3]>REDE_DESKTOP_HEIGHT?REDE_DESKTOP_HEIGHT:q[3])))) {
        popup_present383 output={0};
        if (popup_owner383==slot && popup_scene383.count)
            output.scene=(uint32_t)(uintptr_t)&popup_scene383;
        popup_reply383(&g->panel,&output);
        return &g->panel;
    }
    if (op == 1 && (kind == 3 || kind == APP160_CALC))
        return &g->panel;
    if (op == 1 && kind == APP160_FONT)
    {
        if ((!q[2] && !q[3]) || g->panel.mode == 1 ||
            g->font.rows == font_rows_for_height237(q[3]))
            return &g->panel;
        g->view_w168=q[2]; g->view_h168=q[3];
    }
    if (op == 1 && kind == APP160_EXPLORER)
    {
        if ((!q[2] && !q[3]) || (q[2] == g->view_w168 && q[3] == g->view_h168))
            return &g->panel;
        g->view_w168 = q[2];
        g->view_h168 = q[3];
    }
    if (op == 1 && kind == APP160_DOS && q[2] == g->dos.cols && q[3] == g->dos.rows)
        return &g->panel;
    ul_process *p = ul_process_find(&s->processes, g->app.pid);
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
    panel159_wire *w = &g->panel;
    w->version = PANEL159_ABI;
    w->op = op;
    w->kind = kind;
    w->slot = slot;
    w->a = q[2];
    w->b = q[3];
    if(kind==APP160_DOS&&op==0&&q[2]==NC296_NESTED&&nc_paths296){
        for(unsigned i=0;i<512;i++)((char *)w->lines)[i]=nc_paths296[i];
    }
    if (kind==SAVE362_KIND && op==0 && p) {
        save362.helper=slot; save362.helper_space=p->space; save362.opening=0;
    }
    if (kind>=IDE240) {
        panel159_wire *reply=mdi_panel240(s,g,p,va);
        if (!reply && kind==SAVE362_KIND && !op) save_complete362(s,REDE_SAVE_FAILED);
        if (reply && kind==SAVE362_KIND && slot==save362.helper && save362.prepare==1) {
            int delegated=(save362.config.flags&REDE_FILE_OWNER_WRITES365)!=0;
            if (delegated && prepare_before && (op!=MDI_WHEEL || q[3]!=REDE_FILE_IDLE365))
                return reply;
            unsigned owner=save362.owner;
            graph_slot159 *document=graph159[owner-4];
            int answered=0;
            if (document && document->kind==1) {
                ul32 request[]={ED_FILE_EVENT364,owner,1,0};
                answered=boot_editor159(request)!=0;
            } else if (document) {
                ul32 request[8]={MDI_WHEEL,owner,0,REDE_FILE_PREPARE364,document->kind};
                answered=boot_panel159(request)!=0;
            }
            if (save362.prepare==1 && delegated && answered)
                return reply; /* The helper's next idle event advances the transaction. */
            if (save362.prepare==1) {
                static const char error[]="Application could not prepare the document.";
                for (unsigned i=0;i<sizeof error;++i) save362.payload.error[i]=error[i];
                save362.prepare=2;
            }
            ul32 resume[]={MDI_WHEEL,slot,0,REDE_FILE_PREPARE364,kind};
            return boot_panel159(resume);
        }
        int file_mode=file_dialog_mode364(slot);
        if (reply && (op>1 || (op==0 && kind==IDE240)) && file_mode &&
            (reply->mode==0 || reply->mode==4 || (kind==IDE240 && reply->mode==2)))
            reply->mode=(unsigned)file_mode;
        return reply;
    }
    /* REGEDIT receives a read-only snapshot of the live kernel CM records.
  * The process never gets a kernel pointer or the ability to write them. */
    if (p && kind == REG160_KIND &&
        !ul_copy46(&s->shared.platform, p->space, va + sizeof *w, (void *)0x30000u, REG160_BYTES,
                   1))
    {
        graph_release159(s, g);
        return 0;
    }
    if (kind==REG160_KIND) {
        const popup_present383 empty={0};
        popup_reply383(w,&empty);
    }
    if (p && kind==REG160_KIND &&
        !ul_copy46(&s->shared.platform,p->space,va+offsetof(registry160_wire,client_origin),
                   (void *)(q+6),2*sizeof *q,1)) {
        graph_release159(s,g);
        return 0;
    }
    if(p && g->gfxmon296) {
        video292_sample snap; zero(&snap,sizeof snap);
        if(s->env->video_stats296)s->env->video_stats296(&snap);
        if(!ul_copy46(&s->shared.platform,p->space,va+sizeof *w,&snap,sizeof snap,1)){graph_release159(s,g);return 0;}
    }
    if (p && g->devmgr295) {
        dev295_snapshot snap;
        pci_snapshot359(&snap);
        if (!ul_copy46(&s->shared.platform,p->space,va+sizeof *w,&snap,sizeof snap,1)) {
            graph_release159(s,g);
            return 0;
        }
    }
    if (!p || !ul_copy46(&s->shared.platform, p->space, va, w, sizeof *w, 1) ||
        !ul_call_entry50(&g->app.invoke, p->pid, p->entry, &va, 1, 0, &result) || result ||
        !ul_copy46(&s->shared.platform, p->space, va, w, sizeof *w, 0) ||
        w->version != PANEL159_ABI || w->op != op || w->kind != kind || w->slot != slot ||
        w->a != q[2] || w->b != q[3] ||
        (!(kind == 3 && (w->mode == 3 || w->mode == 4)) &&
         w->mode > (kind == APP160_DOS ? NC296_MODE : kind == APP160_EXPLORER ? 2u : 1u)) ||
        (kind==APP160_DOS&&w->mode==NC296_MODE&&op!=3) ||
        w->adapter > 1 || w->automatic > 1 || w->focus > 4 || w->help > 1 ||
        w->selected > (kind == 15 ? 10u : (kind == REG160_KIND || kind == APP160_EXPLORER || kind == APP160_FONT || kind == 16) ? 11u
                       : kind == APP160_DOS ? LAST_FILE261
                                            : 1u) ||
        w->available > 3)
    {
        graph_release159(s, g);
        return 0;
    }
    for (unsigned i = 0; i < 5; i++)
    {
        w->fields[i][15] = 0;
    }
    if (kind == 3 && w->mode != 3) {
        unsigned n = 0;
        while (n < 15 && w->fields[w->focus][n]) n++;
        if ((unsigned char)w->lines[0][0] > n) w->lines[0][0] = (char)n;
        w->lines[0][1] &= 31;
    }
    for (unsigned i = 0; i < 12; i++)
    {
        /* In a file launch these are two bounded paths, not display rows. */
        if (!(kind == APP160_DOS && ((w->mode == 3 && w->selected >= FIRST_FILE261)||w->mode==NC296_MODE)))
            w->lines[i][47] = 0;
        if(kind==15) {w->lines[i][43]=0;if((unsigned char)w->lines[i][44]>100)w->lines[i][44]=100;if((unsigned char)w->lines[i][45]>100)w->lines[i][45]=100;w->lines[i][46]=!!w->lines[i][46];}
    }
    if (kind == APP160_DOS)
    {
        dos164_wire *d = &g->dos;
        if (!ul_copy46(&s->shared.platform, p->space, va + sizeof *w, &d->cols,
                       sizeof *d - sizeof *w, 0) ||
            !d->cols || d->cols >= DOS164_COLS || !d->rows || d->rows > DOS164_ROWS ||
            d->caret_col >= d->cols || (d->caret_row != 0xffffffffu && d->caret_row >= d->rows))
        {
            graph_release159(s, g);
            return 0;
        }
        if (d->max_scroll > 65535)
            d->max_scroll = 65535;
        if (d->scroll > d->max_scroll)
            d->scroll = d->max_scroll;
        for (unsigned i = 0; i < d->rows; i++)
            d->cells[i][d->cols] = 0;
    }
    if (kind == APP160_FONT)
    {
        if (!ul_copy46(&s->shared.platform, p->space, va + sizeof *w, g->font.mask,
                       sizeof g->font - sizeof *w, 0) ||
            g->font.ready > 1 || !g->font.rows || g->font.rows > 12 ||
            g->font.total > FONT237_LIMIT || g->font.top > g->font.total ||
            g->font.visible > g->font.rows || g->font.visible > g->font.total-g->font.top ||
            g->font.top > (g->font.total>g->font.rows ? g->font.total-g->font.rows : 0) ||
            (g->font.visible && w->selected >= g->font.visible))
        {
            graph_release159(s, g);
            return 0;
        }
    }
    if (kind == REG160_KIND)
    {
        unsigned width=op==1?(q[2]>REDE_DESKTOP_WIDTH?REDE_DESKTOP_WIDTH:q[2]):op?g->view_w168:REG374_DEFAULT_W;
        unsigned height=op==1?(q[3]>REDE_DESKTOP_HEIGHT?REDE_DESKTOP_HEIGHT:q[3]):op?g->view_h168:REG374_DEFAULT_H;
        reg375_dialog local_dialog;
        reg375_dialog *dialog=&local_dialog;
        if (!ul_copy46(&s->shared.platform,p->space,va+offsetof(registry160_wire,dialog),
                       dialog,sizeof *dialog,0) ||
            w->mode != (dialog->type!=0) ||
            dialog->action>REG379_FIND ||
            (dialog->type && dialog->type!=REG375_SZ && dialog->type!=REG375_BINARY &&
             dialog->type!=REG375_DWORD))
        {
            graph_release159(s,g);
            return 0;
        }
        int frame=reg_frame382(s,g,p->space,va,width,height,op<=1);
        if (!frame || !popup_update383(s,w,p->space,va+offsetof(registry160_wire,popups),q[7])) {
            popup_drop383(s,slot);
            graph_release159(s,g);
            return 0;
        }
        unsigned from=w->available,to=w->selected;
        if (frame==2) {
            w->mode=REG382_CLOSE_MODE;
            return w;
        }
        if (w->mode && !(op==2 && reg_is_reply382(q[2])))
        {
            if (dialog->action==REG378_CONFIRM_IMPORT)
            {
                u32 packet[2], status=REG378_SYNTAX;
                if (!ul_copy46(&s->shared.platform,p->space,
                               va+offsetof(registry160_wire,import_address),packet,sizeof packet,0))
                    return 0;
                if (packet[1] && packet[1]<=REG378_LIMIT)
                {
                    u8 *data=allocate(s->env,packet[1]);
                    status=REG378_IO;
                    if (data)
                    {
                        if (ul_copy46(&s->shared.platform,p->space,packet[0],data,packet[1],0))
                            status=ul_registry_import378(&s->service,(u8 *)(uintptr_t)0x30000,
                                                        (u32 *)(uintptr_t)q[5],data,packet[1]);
                        release(s->env,data);
                    }
                }
                if (packet[1]) {
                    ul32 answer[]={2,slot,REG382_REPLY|REG378_RESULT,status,REG160_KIND,q[5],q[6],q[7]};
                    return reg_union382(boot_panel159(answer),from,to);
                }
            }
            reg375_edit edit;
            if (!ul_copy46(&s->shared.platform,p->space,va+offsetof(registry160_wire,edit),
                           &edit,sizeof edit,0))
                return 0;
            if (edit.key)
            {
                unsigned status=REG375_INVALID;
                u8 *live=(u8 *)(uintptr_t)0x30000;
                if (edit.action && edit.action==dialog->action)
                    status=ul_registry_manage377(&s->service,live,(u32 *)(uintptr_t)q[5],&edit);
                else if (!edit.action && !dialog->action && edit.type==dialog->type)
                    status=ul_registry_edit375(&s->service,live,&edit);
                ul32 answer[]={2,slot,REG382_REPLY|REG375_RESULT,status,REG160_KIND,q[5],q[6],q[7]};
                return reg_union382(boot_panel159(answer),from,to);
            }
        }
    }
    if (kind == APP160_EXPLORER)
    {
        explorer168_wire *e = &g->explorer;
        unsigned pane_mask238 = 3;
        if (op == 2 && q[2] >= 301 && q[2] <= 306)
            pane_mask238 = w->available ? 1u << ((q[2] - 301u) & 1u) : 0;
        else if (op == 2 && q[2] >= 200 && q[2] < 200 + EXP168_ROWS && w->available != 2)
            pane_mask238 = w->available ? 1u : 0;
        if (!ul_copy46(&s->shared.platform, p->space, va + sizeof *w, &e->split,
                       offsetof(explorer168_wire,pane) - sizeof *w, 0) ||
            e->split < 80 || e->split > 800 || !e->rows || e->rows > EXP168_ROWS)
        {
            graph_release159(s, g);
            return 0;
        }
        for (unsigned j = 0; j < 2; j++)
        {
            if ((pane_mask238 & (1u << j)) &&
                !ul_copy46(&s->shared.platform, p->space,
                           va + offsetof(explorer168_wire,pane) + j * sizeof e->pane[j],
                           e->pane[j], sizeof e->pane[j], 0))
            {
                graph_release159(s, g);
                return 0;
            }
            if (e->top[j] > e->total[j] || e->total[j] > 0x100000u || e->left[j] > e->max_left[j] ||
                e->max_left[j] > 512)
            {
                graph_release159(s, g);
                return 0;
            }
            if (!(pane_mask238 & (1u << j))) continue;
            for (unsigned i = 0; i < EXP168_ROWS; i++)
            {
                e->pane[j][i].label[EXP168_LABEL - 1] = 0;
                if (e->pane[j][i].depth > 128)
                    e->pane[j][i].depth = 128;
            }
        }
    }
    w->status[95] = 0;
    if(kind==APP160_DOS&&w->mode==NC296_MODE){
        const struct graph_desc160 *nc=0;
        for(unsigned i=0;i<sizeof graph_apps160/sizeof graph_apps160[0];i++)
            if(graph_apps160[i].kind==APP160_DOS&&app_equal70(graph_apps160[i].name,"NC32.EXE")){nc=&graph_apps160[i];break;}
        w->mode=0;((char *)w->lines)[255]=((char *)w->lines)[511]=0;
        if(nc&&!g->runtime[0]){
            unsigned next[5]={0,slot,NC296_NESTED,w->adapter,kind};
            pending160=nc;nc_paths296=(const char *)w->lines;graph159[slot-4]=0;
            panel159_wire *reply=boot_panel159(next);
            graph_slot159 *child=graph159[slot-4];graph159[slot-4]=g;nc_paths296=0;pending160=0;
            zero(w->lines,sizeof w->lines);w->adapter=0;
            if(reply&&child){g->runtime[0]=child;message("NC296 WIN32 NESTED PE LOADED\n");return reply;}
            if(child){graph_release159(s,child);release(s->env,child);}
        }
        unsigned failed[5]={2,slot,98,0,kind};return boot_panel159(failed);
    }
    if (kind == APP160_DOS && op != 4 &&
        (w->mode == 3 || w->mode == 4 || w->mode == 5 || (op == 5 && (g->network160.pid || ftp_owner232(s, p->space)))))
    {
        static const char *const names[] = {"PING.EXE", "IPCONFIG.EXE", "FTP.EXE", "AUDIOTST.EXE", "MODPLAY.EXE", "SIDPLAY.EXE", "FORMAT.EXE", "DISKINFO.EXE", "CHKDSK.EXE", "PRINT.EXE", "SPOOLSV.EXE", "PRINTMGR.EXE", "ROUTE.EXE", "ARP.EXE", "TRACERT.EXE", "NSLOOKUP.EXE", "NETSTAT.EXE", "TELNET.EXE", "FTPSRV.EXE", "NETDUMP.EXE", COMMANDS261(LONG261)};
        static const char *const packed[] = {"PING    EXE", "IPCONFIGEXE", "FTP     EXE", "AUDIOTSTEXE", "MODPLAY EXE", "SIDPLAY EXE", "FORMAT  EXE", "DISKINFOEXE", "CHKDSK  EXE", "PRINT   EXE", "SPOOLSV EXE", "PRINTMGREXE", "ROUTE   EXE", "ARP     EXE", "TRACERT EXE", "NSLOOKUPEXE", "NETSTAT EXE", "TELNET  EXE", "FTPSRV  EXE", "NETDUMP EXE", COMMANDS261(PACKED261)};
        rede_app70 r = {0};
        r.version = REDE_APP70_ABI;
        if (w->mode == 3)
        {
            r.op = APP70_START;
            const char *name = names[w->selected];
            for (unsigned i = 0; name[i]; i++)
                r.program[i] = name[i];
            if (w->selected >= FIRST_FILE261)
            {
                for (unsigned i = 0; i < sizeof r.input - 1; i++)
                    r.input[i] = ((char *)w->lines)[i];
            }
            else
                for (unsigned i = 0; i < sizeof w->status && w->status[i]; i++)
                    r.input[i] = w->status[i];
            if (network_app232(name, 0))
                console_call232(s, &g->network160, p->space, NET_WIN232, &r);
            else if (g->network160.pid || ftp_owner232(s, p->space))
                app_error70(&r, "Network program already running.\n");
            else if (!app_start_slot160(s, &g->network160, packed[w->selected], p->space, 1))
                app_error70(&r, "Command unavailable: missing/invalid PE or another operation active.\n");
            else
                app_run117(s, &g->network160, &r);
        }
        else if (g->network160.pid || ftp_owner232(s, p->space))
        {
            r.op = w->mode == 4 ? APP70_STOP : w->mode == 5 ? APP70_INPUT : APP70_STEP;
            if (r.op == APP70_INPUT)
                for (unsigned i = 0; i < sizeof w->status && w->status[i]; i++)
                    r.input[i] = w->status[i];
            console_call232(s, &g->network160, p->space, NET_WIN232, &r);
        }
        else
            app_error70(&r, "No network program running.\n");
        /* Do not retain input, including a password, in the supervisor snapshot. */
        zero(r.input, sizeof r.input);
        unsigned previous = g->net_status169;
        g->net_status169 = r.status;
        if (r.length || r.status != previous || w->mode >= 3)
        {
            zero(w->lines, sizeof w->lines);
            for (unsigned i = 0; i < r.length; i++)
                ((ul8 *)w->lines)[i] = r.output[i];
            zero(w->status, sizeof w->status);
            for (unsigned i = 0; i < sizeof r.prompt && r.prompt[i] && i + 1 < sizeof w->status;
                 i++)
                w->status[i] = r.prompt[i];
            ul32 next[5] = {4, slot, r.length, r.status, kind};
            return boot_panel159(next);
        }
    }

    if (kind==REG160_KIND)
    {
        int file_mode=file_dialog_mode364(slot);
        if (file_mode && op>1) w->mode=(unsigned)file_mode;
    }
    return w;
}

/* Cooperative idle round-robin: one bounded, trusted entry per tick slice.
 * No preemption or execution on an interrupt stack. */
static unsigned graph_next160, graph_due160, graph_panel_due164[GRAPH_LIMIT238];
static unsigned graph_hash160(const void *data, unsigned n)
{
    const ul8 *p = data;
    unsigned h = 2166136261u;
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
/* Desktop FTP steps are independent of window drag/resize. The worker is
 * entered from kernel idle after input and paint, outside every PE call. */
static int boot_ftp_idle370(void)
{
    static unsigned next_ftp;
    static int native_fence;
    shell_state54 *s = desktop153;
    if (s && s->ftp117.pid && s->ftp117.background && s->env->ticks)
    {
        unsigned now = *s->env->ticks;
        if ((int)(now - next_ftp) >= 0)
        {
            next_ftp = now + 1;
            ftp_tick232(s);
        }
    }

    if (!native_fence)
    {
        const volatile ul32 *n = (const volatile ul32 *)NATIVE_LOAD_BASE;
        if (n[0] == 0x344e4452u && n[1] == 1 &&
            n[0xe4/4] >= NATIVE_LOAD_BASE && n[0xe4/4] < NATIVE_CODE_END)
        {
            void *(*exchange)(unsigned) = (void *(*)(unsigned))(uintptr_t)n[0xe4/4];
            uintptr_t bind = (uintptr_t)exchange(15);
            if (bind >= NATIVE_LOAD_BASE && bind < NATIVE_CODE_END)
            {
                ((void (*)(void (*)(void)))bind)(ul_ftp_disk_sync370);
                native_fence = 1;
            }
        }
        if (!native_fence)
            native_fence = -1; /* A legacy image cannot share a suspended command. */
    }
    return ul_ftp_disk_tick370(native_fence > 0);
}
static int boot_graph_tick160(const ul32 *unused)
{
    if ((uintptr_t)unused == 370)
        return boot_ftp_idle370();
    if ((uintptr_t)unused == 371)
    {
        ul_ftp_disk_sync370();
        return 0;
    }
    (void)unused;
    shell_state54 *s = desktop153;
    if (!s || !s->env->ticks)
        return 0;
    unsigned now = *s->env->ticks;
    if((uintptr_t)unused==351){(void)v351_poll(&s->service.video351,now);return 0;}
    if ((uintptr_t)unused==394) {
        ul_video_restore394(&s->service);
        return 0;
    }
    (void)v351_poll(&s->service.video351,now);
#ifdef REDE_RDP278
    unsigned command=(uintptr_t)unused;
    if(command>=278 && command<=284)
        return (int)(uintptr_t)remote_control279(s,now,command);
#endif
    if ((int)(now - graph_due160) < 0)
        return 0;
    graph_due160 = now + 1;
    ul_transfer_tick300(&s->service,&s->shared.platform);
    if (s->env->mouse_yield357) s->env->mouse_yield357();
    for (unsigned i = 0; i < GRAPH_LIMIT238; i++)
    {
        unsigned slot = graph_next160;
        graph_next160 = (graph_next160 + 1) % GRAPH_LIMIT238;
        graph_slot159 *g = graph159[slot];
        if (!g || !g->app.loader)
            continue;
        ul32 q[5] = {(g->kind == APP160_DOS || g->kind == APP160_EXPLORER) ? 5u : 1u, slot + 4, 0, 0, g->kind};
        unsigned before, after;
        if(g->kind==1&&g->network160.pid){graph_print215(s,g,0,0);return g->network160.pid?0:(int)(slot+4);}
        if (g->kind == 1 || g->kind == 3 || g->kind == REG160_KIND || g->kind == APP160_FONT ||
            g->kind == APP160_CALC || g->kind >= IDE240)
            continue; /* editor has no autonomous work; input drives its snapshots */
        graph_slot159 *view = g->kind==APP160_DOS&&g->runtime[0]?g->runtime[0]:g;
        if (g->kind == APP160_DOS || g->kind == APP160_EXPLORER)
        {
            if (!view->panel.available)
                continue;
        }
        else if ((int)(now - graph_panel_due164[slot]) < 0)
            continue;
        graph_panel_due164[slot] = now + 10;
        {
            unsigned bytes = (g->kind == APP160_DOS        ? sizeof g->dos
                              : g->kind == APP160_FONT     ? sizeof g->font
                              : g->kind == APP160_EXPLORER ? sizeof g->explorer
                                                           : sizeof g->panel) -
                             24;
            before = graph_hash160((ul8 *)&view->panel + 24, bytes);
            panel159_wire *reply=boot_panel159(q);
            if (!reply)
                return (int)(0x100u + slot + 4);
            after = graph_hash160((ul8 *)reply + 24, bytes);
        }
        return before != after ? (int)(slot + 4) : 0;
    }
    return 0;
}
