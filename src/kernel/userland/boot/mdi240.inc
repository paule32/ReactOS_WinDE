/* Each live form/program gets its own interpreter address space. The supervisor
 * chooses the executable, carries only values, and never executes source. */
static void mdi_run240(shell_state54 *s, graph_slot159 *host)
{
    run240 *r = &host->mdi.run;
    if (r->file > 1 || !r->action || r->action > RUN_STOP)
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
        if (!graph_start159(s, *ref, RUN240))
            goto fail;
        message("DBASEW RING3 LOADED\n");
    }
    if (!*ref)
        goto fail;
    graph_slot159 *g = *ref;
    ul_process *p = ul_process_find(&s->processes, g->app.pid);
    ul32 result, va = UL_STACK_TOP - UL_STACK_SIZE;
    g->panel.version = PANEL159_ABI;
    g->panel.op = MDI_SERVICE;
    g->panel.kind = RUN240;
    g->mdi.run = *r;
    g->mdi.run.path[sizeof g->mdi.run.path - 1] = 0;
    if (!p || !ul_copy46(&s->shared.platform, p->space, va, &g->mdi, offsetof(mdi240, count), 1) ||
        !ul_call_entry50(&g->app.invoke, p->pid, p->entry, &va, 1, 0, &result) || result ||
        !ul_copy46(&s->shared.platform, p->space, va + offsetof(mdi240, run), &g->mdi.run,
                   sizeof *r, 0) ||
        g->mdi.run.file != r->file || (unsigned)g->mdi.run.lines > 12 ||
        (unsigned)g->mdi.run.count > 16)
        goto fail;
    *r = g->mdi.run;
    r->title[63] = 0;
    for (int i = 0; i < r->lines; i++)
        r->output[i][79] = 0;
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
    r->title[0] = 0;
    message("DBASEW LOAD OR CALL FAILED\n");
}

static panel159_wire *mdi_panel240(shell_state54 *s, graph_slot159 *g, ul_process *p, ul32 va)
{
    mdi240 *m = &g->mdi;
    unsigned op = m->panel.op, qkey242 = m->panel.a;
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
    for (unsigned pass = 0; pass < 2; pass++)
    {
        ul32 result;
        if (!p || !ul_copy46(&s->shared.platform, p->space, va, m, offsetof(mdi240, count), 1) ||
            !ul_call_entry50(&g->app.invoke, p->pid, p->entry, &va, 1, 0, &result) || result ||
            !ul_copy46(&s->shared.platform, p->space, va, m, offsetof(mdi240, items), 0) ||
            m->panel.version != PANEL159_ABI || m->panel.kind != g->kind || m->panel.op != op ||
            m->count > MDI_COMMANDS || m->used > MDI_TEXT)
            goto bad;
        if (!pass && m->panel.mode == 2 && !m->panel.selected &&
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
        if (!pass && g->kind == IDE240 && m->run.action)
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
            if (d->x < 4 || d->y < 23 || d->x + d->w > 800 || d->y + d->h > 600 ||
                (d->style & 0x3fff) > m->used + 3 ||
                (d->style >= 4 && (d->h != 16 || (d->style & 0x3fff) < 4)))
                goto bad;
        }
        return &m->panel;
    }
bad:
    m->count = 0;
    message("MDI240 INVALID PANEL\n");
    graph_release159(s, g);
    return 0;
}
