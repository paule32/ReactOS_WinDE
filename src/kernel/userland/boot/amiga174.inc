/* Amiga boot has a separate process set and a strictly scoped ISO namespace. */
#include "../../../userland/amiga/amiga174.h"
static app_slot117 format_slot179;
static unsigned format_steps179,transfer_slot298;
static app_slot117 amiga_transfer300;
static unsigned amiga_changed300;
static char amiga_notice300[80];
static app_slot117 *utility_slots181[A174_WINDOWS];
#define AMIGA_DIR174 "AMIGA      /APPS       "
static int amiga_image174(void *ctx, const char *path, const ul_backend *b, ul8 **out, ul32 *n)
{
    shell_state54 *s = ctx;
    const char *prefix = AMIGA_DIR174 "/";
    const char *packed = 0;
    *out = 0;
    *n = 0;
    for (unsigned i = 0; i < 24; i++)
        if (path[i] != prefix[i])
            return 0;
    const char *name = path + 24;
    const char *actual = path;
    if (app_equal70(name, "AMISHELLEXE"))
        packed = "AMISHELLEXE";
    else if (app_equal70(name, "WDM     DLL"))
        packed = "AWDM    DLL";
    else if (app_equal70(name, "ADF     DLL"))
        packed = name;
    else if (app_equal70(name, "FORMAT  EXE"))
        packed = "AFORMAT EXE";
    else if (app_equal70(name, "MKDIR   EXE"))
        packed = "AMKDIR  EXE";
    else if (app_equal70(name, "FILEOP  EXE"))
        packed = "AFILEOP EXE";
    else if (app_equal70(name, "MOUNT   EXE"))
        packed = "AMOUNT  EXE";
    else if (app_equal70(name, "DIR     EXE"))
        packed = "ADIR    EXE";
    else if (app_equal70(name, "CLOCK   EXE"))
        packed = "ACLOCK  EXE";
    else if (app_equal70(name, "CALC    EXE"))
        packed = "ACALC   EXE";
    else if (app_equal70(name, "KERNEL32DLL"))
    {
        packed = name;
        actual = "DBASE      /KERNEL32DLL";
    }
    else if (app_equal70(name, "CABINET DLL"))
    {
        packed = name;
        actual = "DBASE      /CABINET DLL";
    }
    if (!packed)
        return 0;
    for (unsigned i = 0; i < sizeof net_images70 / sizeof net_images70[0]; i++)
    {
        if (!app_equal70(packed, net_images70[i].packed))
        {
            continue;
        }
        if (!iso_image55(&s->iso, actual, b, out, n))
        {
            return 0;
        }
        ul8 hash[32];
        sha256_sum75(*out, *n, hash);
        unsigned diff = 0;
        for (unsigned j = 0; j < 32; j++)
        {
            diff |= hash[j] ^ net_images70[i].hash[j];
        }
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
static int boot_amiga174(boot_env50 *e)
{
    if (amiga_state174)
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
    const volatile ul32 *native=(const volatile ul32 *)NATIVE_LOAD_BASE;
    if(native[0]==0x344e4452u&&native[1]==1&&native[0xe4/4]>=NATIVE_LOAD_BASE&&native[0xe4/4]<NATIVE_CODE_END) {
        void *(*exchange)(unsigned)=(void *(*)(unsigned))(uintptr_t)native[0xe4/4];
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
    s->invoke.service.extension = ul_shell_service54;
    s->invoke.service.extension_ctx = &s->service;
    s->invoke.enter = ul_cpu_enter46;
    s->invoke.esp0 = e->esp0;
    s->service.disk = &s->disk;
    s->service.read = ata_pio_read;
    s->service.write = ata_pio_write;
    s->service.probe = probe;
    s->service.registry_live336=(u8 *)(uintptr_t)0x30000u;
    s->service.registry_next336=e->registry_next336;
    s->service.date = date;
    s->service.time296 = fat_time296;
    s->service.beep = beep;
    s->cd = (atapi55){0x170, 0x376, 0, 0, 0};
    int iso =
        atapi_probe55(&s->cd) && iso_mount_capacity55(&s->iso, &s->cd, atapi_read55, s->cd.blocks);
    if(iso)s->iso.read_batch295=atapi_read295;
    if (!iso && ahci_boot56(e, &s->sata))
        iso = iso_mount_capacity55(&s->iso, &s->sata, ahci_read56, s->sata.blocks);
    if (!iso)
        goto fail;
    network_bindings231(s);
    kmods_iso91(e, &s->iso);
    s->service.net_tracking117 = 1;
    if (ul_network_restore231(&s->service))
        message("NET232 AMIGA REGISTRY RESTORED\n");
    s->service.cd = &s->iso;
    ul_process *p = ul_spawn_source50(&s->loader, &s->processes, &s->shared.platform, &s->shared,
                                      &s->service.fs, AMIGA_DIR174 "/AMISHELLEXE", 0, AMIGA_DIR174,
                                      ul_dll_invoke50, &s->invoke, amiga_image174, s);
    if (!p)
        goto fail;
    s->pid = p->pid;
    s->service.shell_space70 = p->space;
    amiga_state174 = s;
    message("AMIGA174 RING3 SHELL /AMIGA/APPS/AMISHELL.EXE READY\n");
    return 1;
fail:
    desktop_stop153(s);
    message("AMIGA174 PE HOST UNAVAILABLE\n");
    return 0;
}
static int amiga_exchange174(shell_state54 *s, amiga174 *r)
{
    ul_process *p = ul_process_find(&s->processes, s->pid);
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
    return p && ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 1) &&
           ul_call_entry50(&s->invoke, p->pid, p->entry, &va, 1, 0, &result) && !result &&
           ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 0) && r->count >= 0 &&
           r->count <= A174_ROWS && r->len >= 0 && r->len <= A174_INPUT && r->caret >= 0 &&
           r->caret <= r->len;
}
static int amiga_output174(shell_state54 *s, amiga174 *r, rede_app70 *q)
{
    unsigned n = q->length < sizeof r->output - 1 ? q->length : sizeof r->output - 1;
    for (unsigned i = 0; i < n; i++)
        r->output[i] = (char)q->output[i];
    r->output[n] = 0;
    r->success = q->status == APP70_RUNNING ? 2u : q->status == APP70_DONE ? 1u : 0u;
    r->op = A174_RESULT;
    return amiga_exchange174(s, r);
}
/* Foreground network and background FTP run in their own address spaces.
 * The idle loop dispatches each runnable process for a bounded IRQ0 slice. */
static int amiga_network232(shell_state54 *s, amiga174 *r, unsigned op)
{
    rede_app70 q = {.version = REDE_APP70_ABI, .op = op};
    if (op == APP70_START)
        for (unsigned i = 0; i < sizeof q.program; i++)
            q.program[i] = r->program[i];
    if (op == APP70_START || op == APP70_INPUT)
    {
        for (unsigned i = 0; i < sizeof q.input; i++)
            q.input[i] = r->argument[i];
        zero(r->argument, sizeof r->argument);
    }
    unsigned previous = r->net_status232;
    r->program[0] = 0;
    console_call232(s, &s->app70, s->service.shell_space70, NET_AMIGA232, &q);
    zero(q.input, sizeof q.input);
    r->net_background232 = s->ftp117.pid && s->ftp117.background;
    r->net_status232 = q.status <= APP70_SECRET ? q.status : 0;
    if (op == APP70_STEP && !q.length && previous == r->net_status232)
        return 1;
    for (unsigned i = 0; i < sizeof r->net_prompt232; i++)
        r->net_prompt232[i] = q.prompt[i];
    r->net_prompt232[31] = 0;
    r->net_result232 = 1;
    return amiga_output174(s, r, &q);
}
/* The scheduler owns this trusted FILEOP process, not a drawer/window. */
static int amiga_worker300(void *ctx,unsigned op,const char *arg,rede_transfer300 *w){
    shell_state54 *s=ctx;app_slot117 *slot=&amiga_transfer300;
    rede_app70 q={.version=REDE_APP70_ABI,.op=op==1?APP70_START:op==3?APP70_STOP:APP70_STEP};
    if(op==4){app_release117(s,slot);s->service.transfer_amiga_space300=0;return -1;}
    if(op==1){
        if(slot->loader)return -1;
        slot->loader=allocate(s->env,sizeof *slot->loader);if(!slot->loader)return -1;
        zero(slot->loader,sizeof *slot->loader);slot->invoke=s->invoke;slot->invoke.service.loader=slot->loader;
        ul_process *proc=ul_spawn_source50(slot->loader,&s->processes,&s->shared.platform,&s->shared,&s->service.fs,
            AMIGA_DIR174 "/FILEOP  EXE",0,AMIGA_DIR174,ul_dll_invoke50,&slot->invoke,amiga_image174,s);
        if(!proc){app_release117(s,slot);return -1;}
        slot->pid=proc->pid;s->service.foreground141++;s->service.transfer_amiga_space300=proc->space;
        for(unsigned i=0;i<sizeof q.input-1&&arg[i];i++)q.input[i]=arg[i];
    }
    if(!slot->pid)return -1;
    (void)app_run117(s,slot,&q);
    if(q.prompt[0]=='T'&&q.prompt[1]=='3'&&q.prompt[2]=='0'&&q.prompt[3]=='0'){
        w->bytes_lo=ul_get32((const ul8 *)q.prompt+4);w->file_offset=w->bytes_lo;
        w->file_size=ul_get32((const ul8 *)q.prompt+8);w->files=ul_get32((const ul8 *)q.prompt+12);
        w->dirs=ul_get32((const ul8 *)q.prompt+16);w->rate=ul_get32((const ul8 *)q.prompt+20);
    }
    if(q.status==APP70_RUNNING&&op!=3)return 0;
    s->service.transfer_amiga_space300=0;
    unsigned n=q.length<sizeof amiga_notice300-1?q.length:sizeof amiga_notice300-1;
    for(unsigned i=0;i<n;i++)amiga_notice300[i]=(char)q.output[i];
    amiga_notice300[n]=0;amiga_changed300=1;
    static const char cancel_message[] = "Transfer cancelled\n";
    int cancelled=op==3&&q.status==APP70_FAILED&&q.length==sizeof cancel_message-1;
    for(unsigned i=0;cancelled&&i<sizeof cancel_message-1;i++)if(q.output[i]!=cancel_message[i])cancelled=0;
    return q.status==APP70_DONE||cancelled?1:-1;
}
static int amiga_command174(shell_state54 *s, amiga174 *r)
{
    if (network_app232(r->program, 0))
        return amiga_network232(s, r, APP70_START);
    if (app_equal70(r->program, "NETINPUT") || app_equal70(r->program, "NETSTOP"))
        return amiga_network232(s, r, app_equal70(r->program, "NETINPUT") ? APP70_INPUT : APP70_STOP);
    const char *name = app_equal70(r->program, "FORMAT.EXE")   ? "FORMAT  EXE"
                       : app_equal70(r->program, "MKDIR.EXE")  ? "MKDIR   EXE"
                       : app_equal70(r->program, "DIR.EXE")    ? "DIR     EXE"
                       : app_equal70(r->program, "MOUNT.EXE")  ? "MOUNT   EXE"
                       : app_equal70(r->program, "FILEOP.EXE") ? "FILEOP  EXE"
                                                               : 0;
    rede_app70 q = {0};
    q.version = REDE_APP70_ABI;
    q.op = APP70_START;
    for (unsigned i = 0; i < sizeof q.program; i++)
        q.program[i] = r->program[i];
    for (unsigned i = 0; i < sizeof q.input; i++)
        q.input[i] = r->argument[i];
    q.program[sizeof q.program - 1] = 0;
    q.input[sizeof q.input - 1] = 0;
    app_slot117 local = {0};
    unsigned j=0;while(q.input[j]&&q.input[j]!='|')j++;
    int transfer=app_equal70(r->program,"FILEOP.EXE")&&q.input[j]=='|'&&(q.input[j+1]=='C'||q.input[j+1]=='M');
    if(transfer){
        s->service.transfer_ctx300=s;s->service.transfer_amiga300=amiga_worker300;
        unsigned id=ul_transfer_amiga_enqueue300(&s->service,&s->shared.platform,q.input);
        if(!id)app_error70(&q,"Transfer queue rejected (full or unavailable).\n");
        else {const char *msg="Transfer queued. TRANSFERS shows jobs.\n";q.status=APP70_DONE;q.length=0;while(*msg)q.output[q.length++]=(ul8)*msg++;}
        return amiga_output174(s,r,&q);
    }
    if((app_equal70(r->program,"FORMAT.EXE")&&ul_transfer_busy300(&s->service))||
       (ul_transfer_amiga_active300(&s->service)&&(app_equal70(r->program,"MKDIR.EXE")||app_equal70(r->program,"FILEOP.EXE")))){
        app_error70(&q,"Image busy: wait for transfer or cancel it.\n");return amiga_output174(s,r,&q);
    }
    app_slot117 *slot = app_equal70(r->program, "FORMAT.EXE") ? &format_slot179 : &local;
    if(slot==&format_slot179)transfer_slot298=0;
    slot->loader = allocate(s->env, sizeof(*slot->loader));
    int ok = 1;
    if (name && slot->loader)
    {
        char path[36] = AMIGA_DIR174 "/";
        for (unsigned i = 0; i < 12; i++)
            path[24 + i] = name[i];
        zero(slot->loader, sizeof(*slot->loader));
        slot->invoke = s->invoke;
        slot->invoke.service.loader = slot->loader;
        ul_process *p = ul_spawn_source50(slot->loader, &s->processes, &s->shared.platform,
                                          &s->shared, &s->service.fs, path, 0, AMIGA_DIR174,
                                          ul_dll_invoke50, &slot->invoke, amiga_image174, s);
        if (p)
        {
            slot->pid = p->pid;
            s->service.foreground141++;
            if (slot == &format_slot179)
            {
                format_steps179 = 0;
                (void)app_run117(s, slot, &q);
                int result = amiga_output174(s, r, &q);
                if (!result)
                    app_release117(s, slot);
                return result;
            }
            for (unsigned step = 0; step < 1760; step++)
            {
                (void)app_run117(s, slot, &q);
                if (q.status != APP70_RUNNING)
                    break;
                if (!amiga_output174(s, r, &q))
                {
                    ok = 0;
                    break;
                }
                q.op = APP70_STEP;
            }
            if (q.status == APP70_RUNNING)
                app_error70(&q, "Amiga application step limit.\n");
        }
        else
            app_error70(&q, "Amiga application unavailable.\n");
        app_release117(s, slot);
    }
    else
    {
        if (slot->loader)
            release(s->env, slot->loader);
        zero(slot, sizeof *slot);
        app_error70(&q, "Amiga application unavailable.\n");
    }
    return ok && amiga_output174(s, r, &q);
}

/* Each open utility owns its PE instance, address space and wire state. */
static int utility_valid181(amiga_util181 *u)
{
    u->display[23] = 0;
    return u->hx >= -100 && u->hx <= 100 && u->hy >= -100 && u->hy <= 100 && u->mx >= -100 &&
           u->mx <= 100 && u->my >= -100 && u->my <= 100 && u->sx >= -100 && u->sx <= 100 &&
           u->sy >= -100 && u->sy <= 100 && (u->valid == 0 || u->valid == 1) &&
           (u->pm == 0 || u->pm == 1);
}
static void utility_call181(shell_state54 *s, amiga174 *r, int n, int key, unsigned rtc_value)
{
    int kind = r->wm.win[n].kind;
    unsigned index = kind == A181_CLOCK ? 0 : 1;
    app_slot117 *slot = utility_slots181[n];
    amiga_util181 *u = &r->utilities[n];
    if (!slot)
    {
        slot = allocate(s->env, sizeof *slot);
        if (!slot) goto fail;
        zero(slot, sizeof *slot);
        utility_slots181[n] = slot;
    }
    if (!slot->pid)
    {
        slot->loader = allocate(s->env, sizeof(*slot->loader));
        if (!slot->loader)
            goto fail;
        zero(slot->loader, sizeof(*slot->loader));
        slot->invoke = s->invoke;
        slot->invoke.service.loader = slot->loader;
        const char *path = index ? AMIGA_DIR174 "/CALC    EXE" : AMIGA_DIR174 "/CLOCK   EXE";
        ul_process *p = ul_spawn_source50(slot->loader, &s->processes, &s->shared.platform,
                                          &s->shared, &s->service.fs, path, 0, AMIGA_DIR174,
                                          ul_dll_invoke50, &slot->invoke, amiga_image174, s);
        if (!p)
            goto fail;
        slot->pid = p->pid;
        s->service.foreground141++;
    }
    u->key = key;
    u->rtc = rtc_value;
    ul_process *p = ul_process_find(&s->processes, slot->pid);
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
    if (!p || !ul_copy46(&s->shared.platform, p->space, va, u, sizeof *u, 1) ||
        !ul_call_entry50(&slot->invoke, p->pid, p->entry, &va, 1, 0, &result) || result ||
        !ul_copy46(&s->shared.platform, p->space, va, u, sizeof *u, 0) || !utility_valid181(u))
        goto fail;
    return;
fail:
    if (slot)
    {
        app_release117(s, slot);
        release(s->env, slot);
        utility_slots181[n] = 0;
    }
    zero(u, sizeof *u);
    u->rtc = rtc_value;
    const char *msg = "Unavailable";
    for (unsigned i = 0; msg[i]; i++)
        u->display[i] = msg[i];
}
static void utility_update181(shell_state54 *s, amiga174 *r, int tick)
{
    int changed = 0, last = -1;
    unsigned rtc_value = 0;
    if (tick || (r->utility_slot >= 0 && r->wm.win[r->utility_slot].kind == A181_CLOCK))
        rtc_value = clock_read152();
    for (int i = 0; i < A174_WINDOWS; i++)
    {
        amiga_window174 *v = &r->wm.win[i];
        if (!v->open || !amiga_util_kind181(v->kind))
        {
            if (utility_slots181[i])
            {
                app_release117(s, utility_slots181[i]);
                release(s->env, utility_slots181[i]);
                utility_slots181[i] = 0;
            }
            continue;
        }
        if (i == r->utility_slot ||
            (tick && v->kind == A181_CLOCK && rtc_value && r->utilities[i].rtc != rtc_value))
        {
            utility_call181(s, r, i, v->kind == A181_CLOCK ? -1 : r->utility_key, rtc_value);
            changed++;
            last = i;
        }
    }
    r->utility_slot = -1;
    if (changed)
    {
        if (r->wm.dirty == 0 && changed == 1)
        {
            r->wm.dirty = 2;
            r->wm.dirty_slot = last;
        }
        else
            r->wm.dirty = 1;
    }
}
static int amiga_snapshot174(amiga174 *r)
{
    if (r->ftp_open233 > 1 || r->ftp_action233 > A233_FTP_CONTEXT || r->ftp_slot233 < -1 ||
        r->ftp_slot233 >= A174_WINDOWS || r->cursor_edges > 10 || r->environment_target > 3 ||
        (r->environment_target && r->wm.front >= 0)) return 0;
    if (r->shell_anchor < 0 || r->shell_anchor > r->len) r->shell_anchor = r->caret;
    for (unsigned i = 0; i < 12; i++) r->ftp_lines233[i][47] = 0;
    r->ftp_status233[79] = 0;
    amiga_wm174 *m = &r->wm;
    unsigned seen = 0;
    if (m->front < -1 || m->front >= A174_WINDOWS || m->shell_slot < -1 ||
        m->shell_slot >= A174_WINDOWS || m->selected_window < -1 ||
        m->selected_window >= A174_WINDOWS || m->selection < -1 ||
        m->selection >= A177_ENTRY_ID + A177_ENTRIES || m->menu < -1 || m->menu > 2 ||
        m->hover < -1 || m->hover > 2 || m->drag < -4 || m->drag >= A174_WINDOWS ||
        m->screen_top < 36 || m->screen_top > 541 || m->mx < 36 || m->mx >= 764 ||
        m->my < m->screen_top || m->my >= 564 || m->dirty < 0 || m->dirty > A174_DIRTY_FOLDER_EDIT ||
        m->dirty_slot < -1 || m->dirty_slot >= A174_WINDOWS ||
        ((m->dirty == 2 || m->dirty == A182_DIRTY_CONTENT || m->dirty == A183_DIRTY_ICON) &&
         m->dirty_slot < 0))
        return 0;
    if (r->edit_menu_open > 1 || r->edit_menu_enabled > 7 || r->edit_command > 3 ||
        r->edit_menu_hover < -1 || r->edit_menu_hover > 2 ||
        ((r->edit_menu_open || m->dirty == A174_DIRTY_EDIT_MENU) &&
         (r->edit_menu_x < 36 || r->edit_menu_x > 764 - A174_EDIT_MENU_W ||
          r->edit_menu_y < 36 || r->edit_menu_y >= 564)))
        return 0;
    for (int i = 0; i < A174_WINDOWS; i++)
    {
        int j = m->order[i];
        if (j < 0 || j >= A174_WINDOWS || (seen & (1u << j)))
            return 0;
        seen |= 1u << j;
        amiga_window174 *v = &m->win[i];
        if (v->open != 0 && v->open != 1)
            return 0;
        if (v->open && (v->kind < 0 || v->kind > A233_FTP_WINDOW || v->x < -800 || v->x > 800 ||
                        v->y < -600 || v->y > 600 || v->w < 150 || v->w > 800 || v->h < 90 ||
                        v->h > 600 || v->sx < 0 || v->sx > 10000 || v->sy < 0 || v->sy > 20000 ||
                        v->selected < -1 || v->selected >= A177_ENTRY_ID + A177_ENTRIES))
            return 0;
    }
    if (m->dirty == A183_DIRTY_ICON)
    {
        if (!m->win[m->dirty_slot].open || r->icon_tracks > 3)
            return 0;
        for (int i = 0; i < 2; i++)
        {
            amiga_rect183 *a = &r->icon_damage[i];
            if (a->l < 36 || a->r > 764 || a->l > a->r || a->t < m->screen_top + 23 || a->b > 564 ||
                a->t > a->b)
                return 0;
        }
    }
    if (m->front >= 0 && !m->win[m->front].open)
        return 0;
    if (m->shell_slot >= 0 && (!m->win[m->shell_slot].open || m->win[m->shell_slot].kind != 15))
        return 0;
    for (int d = 0; d < A177_DRIVES; d++)
        r->mounts[d][12] = 0;
    for (int i = 0; i < A174_WINDOWS; i++)
    {
        amiga_drawer177 *d = &r->drawers[i];
        if (d->count < 0 || d->count > A177_ENTRIES || d->drive < 0 || d->drive >= A177_DRIVES ||
            d->total_blocks > 65536u || d->free_blocks > d->total_blocks)
            return 0;
        d->path[127] = 0;
        for (int j = 0; j < d->count; j++)
        {
            d->item[j].name[30] = 0;
            if (d->item[j].dir > 1 || d->item[j].x < 0 || d->item[j].x > 10000 ||
                d->item[j].y < 0 || d->item[j].y > 10000)
                return 0;
        }
    }
    if (r->ftp_slot233 >= 0 &&
        (!m->win[r->ftp_slot233].open || m->win[r->ftp_slot233].kind != A233_FTP_WINDOW ||
         m->win[r->ftp_slot233].w < A233_FTP_WIDTH || m->win[r->ftp_slot233].h < A233_FTP_HEIGHT))
        return 0;
    if (r->gui_slot < -1 || r->gui_slot >= A174_WINDOWS || r->context_slot < -1 ||
        r->context_slot >= A174_WINDOWS || r->dialog < 0 || r->dialog > A174_ENV_DIALOG || r->dialog_len < 0 ||
        r->dialog_len > 30 || r->dialog_caret < 0 || r->dialog_caret > r->dialog_len)
        return 0;
    if (r->dialog_anchor < 0 || r->dialog_anchor > r->dialog_len) r->dialog_anchor = r->dialog_caret;
    if (r->transfer_drive < 0 || r->transfer_drive >= A177_DRIVES || r->transfer_dest_drive < 0 ||
        r->transfer_dest_drive >= A177_DRIVES || r->transfer_mode < 0 || r->transfer_mode > 2 ||
        r->transfer_count < 0 || r->transfer_count > A177_ENTRIES || r->transfer_index < 0 ||
        r->transfer_index > r->transfer_count || r->gui_action < 0 || r->gui_action > 3)
        return 0;
    r->transfer_parent[127] = 0;
    r->transfer_dest[127] = 0;
    for (int i = 0; i < A177_ENTRIES; i++)
        r->transfer_names[i][30] = 0;
    if (r->active_drive < -1 || r->active_drive >= A177_DRIVES || r->format_progress < 0 ||
        r->format_progress > 101)
        return 0;
    if (r->utility_slot < -1 || r->utility_slot >= A174_WINDOWS ||
        (r->utility_slot >= 0 && (!r->wm.win[r->utility_slot].open ||
                                  !amiga_util_kind181(r->wm.win[r->utility_slot].kind))) ||
        r->utility_key < -1 || r->utility_key > 259)
        return 0;
    for (int i = 0; i < 2; i++)
    {
        amiga_starter181 *t = &r->starters[i];
        if (t->parent < -1 || t->parent > 13 || t->x < 0 || t->x > 9000 || t->y < 0 ||
            t->y > 9000 || (t->visible != 0 && t->visible != 1))
            return 0;
    }
    for (int i = 0; i < A174_WINDOWS; i++)
        if (!utility_valid181(&r->utilities[i]))
            return 0;
    r->folder[30] = 0;
    r->notice[79] = 0;
    r->input[r->len] = 0;
    r->program[15] = 0;
    r->argument[255] = 0;
    for (int i = 0; i < r->count; i++)
        r->lines[i][A174_COLS] = 0;
    return 1;
}
static int boot_amiga_event174(amiga174 *r)
{
    shell_state54 *s = amiga_state174;
    if (!s || !r)
        return 0;
    unsigned op = r->op;
    if (op == A232_NET_STEP)
    {
        r->wm.dirty = 0;
        r->wm.dirty_slot = -1;
        ftp_tick232(s);
        if(!format_slot179.pid)ul_transfer_tick300(&s->service,&s->shared.platform);
        if(amiga_changed300&&!format_slot179.pid){
            amiga_changed300=0;r->op=A300_TRANSFER_REFRESH;
            for(unsigned i=0;i<sizeof amiga_notice300;i++)r->notice[i]=amiga_notice300[i];
            if(!amiga_exchange174(s,r)||!amiga_snapshot174(r))return 0;
            for(unsigned i=0;r->program[0]&&i<64;i++)if(!amiga_command174(s,r)||!amiga_snapshot174(r))return 0;
            if(r->program[0])return 0;
            r->op=A300_TRANSFER_REFRESH;return 1;
        }
        r->net_background232 = s->ftp117.pid && s->ftp117.background;
        if ((s->app70.pid || ftp_owner232(s, s->service.shell_space70)) &&
            !amiga_network232(s, r, APP70_STEP))
            return 0;
        return amiga_snapshot174(r);
    }
    if (op == A181_TICK)
    {
        if (format_slot179.pid || !amiga_snapshot174(r))
            return 0;
        r->utility_slot = -1;
        r->wm.dirty = 0;
        r->wm.dirty_slot = -1;
        utility_update181(s, r, 1);
        return amiga_snapshot174(r);
    }
    if (op == A179_FORMAT_STEP || op == A298_TRANSFER_CANCEL)
    {
        if (!format_slot179.pid)
            return 0;
        ftp_tick232(s);
        rede_app70 q = {0};
        q.version = REDE_APP70_ABI;
        q.op = op==A298_TRANSFER_CANCEL&&transfer_slot298?APP70_STOP:APP70_STEP;
        if (++format_steps179 > (transfer_slot298?2097152u:260u))
        {
            app_release117(s, &format_slot179);
            app_error70(&q, "ADF format step limit.\n");
        }
        else
            (void)app_run117(s, &format_slot179, &q);
        if (!amiga_output174(s, r, &q) || !amiga_snapshot174(r))
        {
            app_release117(s, &format_slot179);
            return 0;
        }
    }
    else
    {
        if (op != A174_KEY && op != A174_WM_INIT && op != A174_MOUSE)
            return 0;
        if (format_slot179.pid || !amiga_exchange174(s, r) || r->op != op || !amiga_snapshot174(r))
            return 0;
    }
    if (r->wm.shell_slot < 0 && (s->app70.pid || ftp_owner232(s, s->service.shell_space70)))
    {
        app_stop_slot141(s, &s->app70);
        if (ftp_owner232(s, s->service.shell_space70))
            app_stop_slot141(s, &s->ftp117);
        r->net_status232 = 0;
    }
    for (unsigned i = 0; r->program[0] && i < 64; i++)
    {
        if (!amiga_command174(s, r) || r->op != A174_RESULT || !amiga_snapshot174(r))
        {
            app_release117(s, &format_slot179);
            return 0;
        }
    }
    if (r->program[0])
        return 0;
    if (format_slot179.pid && !r->format_progress)
    {
        app_release117(s, &format_slot179);
        return 0;
    }
    utility_update181(s, r, 0);
    unsigned free = *s->env->free_pages, total = s->env->total_pages ? *s->env->total_pages : 0;
    if (r->free_pages != free || r->total_pages != total)
        r->wm.dirty = 1;
    r->free_pages = free;
    r->total_pages = total;
    return 1;
}
