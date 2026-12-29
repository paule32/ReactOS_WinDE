/* Each live form/program gets its own interpreter address space. The supervisor
 * chooses the executable, carries only values, and never executes source. */
static void mdi_run240(shell_state54 *s, graph_slot159 *host)
{
    run240 *r = &host->mdi.run;
    if (r->file > 1 || !r->action || (r->action > RUN_STOP && r->action != RUN_ABORT263 && r->action != RUN_LOG285 && r->action != RUN_PAGE293))
        return;
    graph_slot159 **ref = &host->runtime[r->file];
    if (*ref && (r->action == RUN_OPEN || r->action == RUN_STOP))
    {
        graph_release159(s, *ref);
        release(s->env, *ref);
        *ref = 0;
    }
    if (r->action == RUN_STOP)
        return;
    if (!*ref && r->action == RUN_OPEN)
    {
        *ref = allocate(s->env, sizeof **ref);
        if (!*ref)
            goto fail;
        zero(*ref, sizeof **ref);
        if (!graph_start159(s, *ref, r->target==DIRECT267 ? DBRUN267 : RUN240))
            goto fail;
        message(r->target==DIRECT267 ? "DBRUN267 GUI DIRECT\n" : "DBASEW RING3 LOADED\n");
    }
#ifdef REDE_RDP278
    if (*ref && host->remote) {
        (*ref)->app.invoke.service.extension=remote_call278;
        (*ref)->app.invoke.service.extension_ctx=host->remote;
    }
#endif
    if (!*ref)
        goto fail;
    graph_slot159 *g = *ref;
    ul_process *p = ul_process_find(&s->processes, g->app.pid);
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
dispatch267:
    g->panel.version = PANEL159_ABI;
    g->panel.op = MDI_SERVICE;
    g->panel.kind = RUN240;
    g->mdi.run = *r;
    if (r->action == RUN_OPEN && r->target!=DIRECT267) g->mdi.run.target = clock_read152();
    if(r->action!=RUN_LOG285 && r->action!=RUN_PAGE293) g->mdi.run.path[sizeof g->mdi.run.path - 1] = 0;
    if (!p || !ul_copy46(&s->shared.platform, p->space, va, &g->mdi, offsetof(mdi240, count), 1) ||
        !ul_call_entry50(&g->app.invoke, p->pid, p->entry, &va, 1, 0, &result))
        goto fail;
    if(result && r->action==RUN_OPEN && g->kind==RUN240){
        graph_slot159 *child=allocate(s->env,sizeof *child);
        if(!child)goto fail;
        zero(child,sizeof *child);
        if(!graph_start159(s,child,DBRUN267)){
            release(s->env,child);
            goto fail;
        }
#ifdef REDE_RDP278
        if(host->remote){
            child->app.invoke.service.extension=remote_call278;
            child->app.invoke.service.extension_ctx=host->remote;
        }
#endif
        ul_process *runtime=ul_process_find(&s->processes,child->app.pid);
        if(!db_transfer267(s,p,result,&child->app,runtime)){
            graph_release159(s,child);
            release(s->env,child);
            goto fail;
        }
        graph_release159(s,g);
        release(s->env,g);
        g=*ref=child;
        p=runtime;
        message("DBRUN267 GUI RING3 LOADED\n");
        goto dispatch267;
    }
    unsigned log_request285=r->action==RUN_LOG285, page_request293=r->action==RUN_PAGE293;
    if(result || !ul_copy46(&s->shared.platform, p->space, va + offsetof(mdi240, run), &g->mdi.run,
                   sizeof *r, 0) ||
        g->mdi.run.file != r->file || (unsigned)g->mdi.run.lines > 12 ||
        (unsigned)g->mdi.run.count > 16)
        goto fail;
    if(g->mdi.run.position.log_total>COMMAND_MAX285 ||
       (log_request285 && (g->mdi.run.action!=RUN_LOG285 ||
         g->mdi.run.target!=r->target || (unsigned)g->mdi.run.lines>COMMAND_PAGE285))) goto fail;
    if(g->mdi.run.position.control_total293>DB_FORM_COMPONENTS293 ||
       g->mdi.run.position.control_next293>DB_GUI_OBJECTS293 ||
       g->mdi.run.position.delta294>1 ||
       g->mdi.run.position.changes294>g->mdi.run.position.control_total293 ||
       (g->mdi.run.position.delta294 && !g->mdi.run.failed &&
        (!g->mdi.run.position.revision294 || !g->mdi.run.position.base294 ||
         g->mdi.run.position.revision294==g->mdi.run.position.base294 ||
         g->mdi.run.position.control_next293>g->mdi.run.position.changes294)) ||
       (page_request293 && (g->mdi.run.action!=RUN_PAGE293 || g->mdi.run.target!=r->target ||
        g->mdi.run.form!=r->form || g->mdi.run.position.generation!=r->position.generation ||
        g->mdi.run.position.revision294!=r->position.revision294 ||
        g->mdi.run.position.base294!=r->position.base294 || g->mdi.run.position.delta294!=r->position.delta294)))goto fail;
    *r = g->mdi.run;
    r->title[63] = 0;
    for (int i = 0; i < r->lines; i++)
        if(log_request285) ((char *)r->output)[(i+1)*COMMAND_LINE285-1]=0;
        else r->output[i][79] = 0;
    for (int i = 0; i < r->count; i++)
        r->buttons[i].text[47] = 0;
    return;
fail:
    if (*ref)
    {
        graph_release159(s, *ref);
        release(s->env, *ref);
        *ref = 0;
    }
    r->failed = 1;
    r->lines = r->count = 0;
    r->position.log_total=0;
    r->position.control_total293=r->position.control_next293=0;
    r->position.revision294=r->position.base294=r->position.delta294=r->position.changes294=0;
    r->title[0] = 0;
    message("DBASEW LOAD OR CALL FAILED\n");
}

#ifdef REDE_RDP278
/* The desktop yields before entering DBASEW. Its two private runtime slots
 * follow the same compiler/bytecode lifecycle as a local Project Manager. */
static int remote_run278(shell_state54 *s,remote_slot278 *w,ul32 va)
{
    if(!w->project){
        w->project=allocate(s->env,sizeof *w->project);
        if(!w->project)return 0;
        zero(w->project,sizeof *w->project);
        w->project->remote=w;
    }
    run240 *r=&w->project->mdi.run;
    if(!ul_user_range(&s->shared.platform,w->space,va,sizeof *r,1)||
       !ul_copy46(&s->shared.platform,w->space,va,r,sizeof *r,0)||
       r->file>1||!r->action||(r->action>RUN_STOP&&r->action!=RUN_ABORT263&&r->action!=RUN_LOG285&&r->action!=RUN_PAGE293))return 0;
    mdi_run240(s,w->project);
    return ul_copy46(&s->shared.platform,w->space,va,r,sizeof *r,1);
}
static void remote_free278(shell_state54 *s,remote_slot278 *w)
{
    if(w->project){
        graph_release159(s,w->project);
        release(s->env,w->project);
        w->project=0;
    }
}
#endif

/* The launch slot carries values only. A Paint save can notify the
   originating live project, never a reused window handle. */
static struct
{
    unsigned slot, pid, fresh;
    char path[96], catalog[96];
} pendingPaint247;
static void path247(char *dst, const char *src)
{
    unsigned i = 0;
    for (; i < 95 && src[i]; i++)
        dst[i] = src[i];
    dst[i] = 0;
}
static panel159_wire *mdi_panel240(shell_state54 *s, graph_slot159 *g, ul_process *p, ul32 va)
{
    mdi240 *m = &g->mdi;
    unsigned op = m->panel.op, qkey242 = m->panel.a;
    /* Insert aliases must go through the same shared clipboard transfer
       as Ctrl+C/V. The scan code and modifier bits remain in panel.b. */
    if (g->kind == IDE240 && op == MDI_KEY && (m->panel.b & 255) == 0x52 &&
        (m->panel.b & 0x2800))
        qkey242 = m->panel.a = (m->panel.b & 0x2000) ? 3 : 22;
    const int hosted=g->kind==HOSTWIN357 || g->kind==DISPLAY359 || g->kind==SAVE362_KIND;
    const unsigned default_w=g->kind==DISPLAY359?DISPLAY359_WIDTH:g->kind==SAVE362_KIND?
        (save362.config.app.buttons ? (save362.config.app.input?APP379_INPUT_WIDTH:APP379_QUESTION_WIDTH) :
         SAVE362_WIDTH):748u;
    const unsigned default_h=g->kind==DISPLAY359?DISPLAY359_HEIGHT:g->kind==SAVE362_KIND?
        (save362.config.app.checks.count ? APP380_OPTIONS_HEIGHT : save362.config.app.buttons ?
         (save362.config.app.input?APP379_INPUT_HEIGHT:APP379_QUESTION_HEIGHT) : SAVE362_HEIGHT):522u;
    const int paint=g->kind==PAINT247;
    const int raster=hosted || paint || g->kind==HELP254;
    unsigned oldCount242 = m->count, oldUsed242 = m->used;
    if (op == 1 && ((!m->panel.a && !m->panel.b) ||
                    (g->view_w168 == m->panel.a && g->view_h168 == m->panel.b)))
        return &m->panel;
    if (op == 1)
    {
        g->view_w168 = m->panel.a;
        g->view_h168 = m->panel.b;
    }
    /* COMP_CLIPBOARD, shared with the graphical console. The caller sees
     * only bounded text and during paste and text menu activation. */
    volatile ul32 *clip242 = (volatile ul32 *)(uintptr_t)0x54612000u;
    volatile char *clipText242 = (volatile char *)(clip242 + 1);
    unsigned popupInput243 =
        (m->panel.help & 4) && (op == MDI_DOWN || (op == MDI_KEY && qkey242 == 13));
    if ((op == MDI_KEY && m->panel.a == 22) || popupInput243)
    {
        unsigned n = *clip242;
        if (n >= sizeof m->panel.lines)
            n = sizeof m->panel.lines - 1;
        char *to = (char *)m->panel.lines;
        for (unsigned i = 0; i < n; i++)
            to[i] = clipText242[i];
        to[n] = 0;
    }
    if (raster)
    {
        if (!op)
        {
            g->pixels247 = allocate(s->env, 800 * 600 * 2);
            if (!g->pixels247)
                goto bad;
            if (g->kind == PAINT247)
            {
                g->origin247 = pendingPaint247.slot;
                g->pid247 = pendingPaint247.pid;
                path247(g->catalog247, pendingPaint247.catalog);
                m->run.file = pendingPaint247.fresh;
                path247(m->run.path, pendingPaint247.path);
                zero(&pendingPaint247, sizeof pendingPaint247);
            }
        }
        m->panel.adapter = 0;
    }
    if (g->kind==DISPLAY359) {
        ul32 address=va+offsetof(display359_packet,input);
        ul32 ticks=s->env->ticks?*s->env->ticks:0;
        if (!p) goto bad;
        if (!op) {
            display359_input input;
            input.ticks=ticks;
            pci_snapshot359(&input.pci);
            if (!ul_copy46(&s->shared.platform,p->space,address,&input,sizeof input,1)) goto bad;
        } else if (!ul_copy46(&s->shared.platform,p->space,address,&ticks,sizeof ticks,1)) goto bad;
    }
    for (unsigned pass = 0; pass < 2 + COMMAND_MAX285 / COMMAND_PAGE285 + 2 + DB_FORM_COMPONENTS293 / RUN_PAGE_SIZE293; pass++)
    {
        ul32 result;
        if (!p || !ul_copy46(&s->shared.platform, p->space, va, m, offsetof(mdi240, count), 1) ||
            !ul_call_entry50(&g->app.invoke, p->pid, p->entry, &va, 1, 0, &result) || result ||
            !ul_copy46(&s->shared.platform, p->space, va, m, offsetof(mdi240, items), 0) ||
            m->panel.version != PANEL159_ABI || m->panel.kind != g->kind || m->panel.op != op ||
            m->count > MDI_COMMANDS || m->used > MDI_TEXT)
            goto bad;
        if (hosted && ((m->panel.mode>1 &&
            !(g->kind==DISPLAY359 && op>1 && m->panel.mode==4)) || m->panel.focus>1 ||
            (m->count!=(m->panel.mode==1?0u:1u)) || m->used ||
            (m->panel.help&~((g->kind==DISPLAY359 || g->kind==SAVE362_KIND)?2u:0u))))
            goto bad;
        if (paint && (m->count!=1 || m->used || m->panel.focus>1 || m->panel.help>2 ||
                      (m->panel.mode!=0 && m->panel.mode!=1 && m->panel.mode!=4))) goto bad;
        if (g->kind == IDE240 && !pass && m->panel.mode == 2 && !m->panel.selected &&
            (m->panel.help == 2 || op == MDI_MOVE) && oldCount242 == m->count &&
            oldUsed242 == m->used && !m->run.action)
            return &m->panel;
        if (!pass && ((op == MDI_KEY && (qkey242 == 3 || qkey242 == 24)) || popupInput243) &&
            m->panel.automatic && m->panel.automatic < sizeof m->panel.lines)
        {
            unsigned n = m->panel.automatic;
            for (unsigned i = 0; i < n; i++)
                clipText242[i] = ((char *)m->panel.lines)[i];
            clipText242[n] = 0;
            *clip242 = n;
        }
        if (raster)
        {
            unsigned w = g->view_w168, h = g->view_h168;
            if (!w || !h)
            {
                w = default_w;
                h = default_h;
            }
            if (w > 800 || h > 600 || !g->pixels247)
                goto bad;
            if (hosted || paint) {
                unsigned l=m->panel.available&65535u,t=m->panel.available>>16;
                unsigned r=m->panel.selected&65535u,b=m->panel.selected>>16;
                if (r || b) {
                    if (l<4 || t<24 || l>=r || t>=b || r>w-4 || b>h-4 ||
                        m->panel.adapter>UINT32_MAX-w*h*2 ||
                        (op<=1 && (l!=4 || t!=24 || r!=w-4 || b!=h-4)))
                        goto bad;
                    uint16_t *pixels=(uint16_t *)g->pixels247;
                    for (unsigned row=t;row<b;++row) {
                        unsigned offset=row*w+l;
                        if (!ul_copy46(&s->shared.platform,p->space,m->panel.adapter+offset*2,
                                       pixels+offset,(r-l)*2,0)) goto bad;
                    }
                } else if (l || t || op<=1) goto bad;
            } else if ((op<=1 || !m->panel.fields[0][0]) &&
                       !ul_copy46(&s->shared.platform,p->space,m->panel.adapter,g->pixels247,w*h*2,0))
                goto bad;
            m->panel.adapter = (ul32)(uintptr_t)g->pixels247;
            m->panel.automatic = w;
            m->panel.status[64] = 0;
            if (g->kind == PAINT247 && m->run.action == RUN_HELP254)
                m->panel.mode = 5;
            if (g->kind == PAINT247 && m->run.action == RUN_LINK247 && g->origin247 >= 4 &&
                g->origin247 <= WDM155_MAX_WINDOWS)
            {
                graph_slot159 *host = graph159[g->origin247 - 4];
                if (host && host->kind == IDE240 && host->app.loader &&
                    host->app.pid == g->pid247 && !(host->panel.help & 2))
                {
                    path247(host->mdi.run.path, m->run.path);
                    path247((char *)host->mdi.run.output, g->catalog247);
                    host->panel.op = MDI_LINK247;
                    host->panel.a = host->panel.b = 0;
                    mdi_panel240(s, host, ul_process_find(&s->processes, host->app.pid), va);
                    if (m->panel.mode != 1)
                        m->panel.mode = 4;
                }
            }
        }
        if (!pass && g->kind == IDE240 && m->run.action == RUN_PAINT247 && op != MDI_LINK247)
        {
            pendingPaint247.slot = m->panel.slot;
            pendingPaint247.pid = g->app.pid;
            pendingPaint247.fresh = m->run.file;
            path247(pendingPaint247.path, m->run.path);
            path247(pendingPaint247.catalog, (char *)m->run.output);
            m->panel.mode = 3;
            m->run.action = 0;
        }
        if ((!pass || m->run.action==RUN_LOG285 || m->run.action==RUN_PAGE293) && (g->kind == IDE240 || g->kind == RUN240) && m->run.action && op != MDI_LINK247)
        {
            mdi_run240(s, g);
            if (m->run.action != RUN_STOP)
            {
                m->panel.op = op = MDI_REPLY;
                continue;
            }
        }
        m->run.action = 0;
        if ((m->count && !ul_copy46(&s->shared.platform, p->space, va + offsetof(mdi240, items),
                                    m->items, m->count * sizeof(draw240), 0)) ||
            (m->used && !ul_copy46(&s->shared.platform, p->space, va + offsetof(mdi240, text),
                                   m->text, m->used, 0)))
            goto bad;
        m->text[MDI_TEXT - 1] = 0;
        if (m->used)
            m->text[m->used - 1] = 0;
        for (unsigned i = 0; i < m->count; i++)
        {
            draw240 *d = m->items + i;
            if (d->style == 3 &&
                (!raster || d->x + d->w > (g->view_w168 ? g->view_w168 : default_w) ||
                 d->y + d->h > (g->view_h168 ? g->view_h168 : default_h)))
                goto bad;
            if (d->x < 4 || d->y < 23 || d->x + d->w > 800 || d->y + d->h > 600 ||
                (d->style & 0x3fff) > m->used + 3 ||
                (d->style >= 4 && ((d->h != 16 && d->h != MDI_MENU_LINE361) ||
                                  (d->style & 0x3fff) < 4)))
                goto bad;
        }
        if ((hosted || paint) && !op) {
            /* The initial reply already contains a complete client raster
             * at the default size. A first paint at that size uses it. */
            g->view_w168 = default_w;
            g->view_h168 = default_h;
        }
        return &m->panel;
    }
bad:
    m->count = 0;
    message("MDI240 INVALID PANEL\n");
    graph_release159(s, g);
    return 0;
}
