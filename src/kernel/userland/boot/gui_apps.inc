/* Only trusted, hash-bound PE images, no arbitrary executable loading. */
static const char *gui_program(ul32 kind)
{
    switch (kind)
    {
    case GUI_DNS:
        return "DNSSET  EXE";
    case GUI_NIC_A:
    case GUI_NIC_B:
        return "NICSET  EXE";
    case GUI_FTP:
        return "FTPSET  EXE";
    case GUI_DESIGN:
        return "TBLDSG  EXE";
    case GUI_TABLE:
        return "TBLEDIT EXE";
    case GUI_CONSOLE:
        return "CONSOLE EXE";
    case GUI_EDIT:
        return "EDIT    EXE";
    case GUI_DBASEC:
        return "DBASEC  EXE";
    case GUI_PRINTSET209:
        return "PRINTSETEXE";
    default:
        return 0;
    }
}
static void gui_release(shell_state54 *s, gui_slot *g)
{
    if(g->runner267){
        gui_release(s,g->runner267);
        release(s->env,g->runner267);
        g->runner267=0;
    }
    app_slot117 *t = &g->app;
    if (g->id && (g->kind == GUI_TABLE || g->kind == GUI_DESIGN || g->kind == GUI_EDIT) &&
        s->service.gui_documents)
        s->service.gui_documents--;
    if (g->kind == GUI_FTP)
        s->service.gui_ftp_space = 0;
    if (g->kind == GUI_CONSOLE)
    {
        if (s->service.gui_console_space == g->space141)
            s->service.gui_console_space = 0;
        if (g->space141 && s->service.format_owner141 == g->space141)
        {
            s->service.format_pending = 0;
            s->service.format_owner141 = 0;
        }
        app_stop_slot141(s, &g->command141);
        if (g->space141 && s->ftp117.pid && !s->ftp117.background &&
            s->ftp117.owner141 == g->space141)
            app_stop_slot141(s, &s->ftp117);
    }
    if (t->loader)
    {
        ul_process *p = ul_process_find(&s->processes, t->pid);
        if (p)
        {
            ul32 pid = p->pid;
            ul_net_release117(&s->service, p->space);
            if(s->service.pcm_call187) {
                rede_pcm187 audio={0}; audio.version=PCM187_ABI; audio.op=PCM189_CLOSE; audio.queued=p->space;
                (void)s->service.pcm_call187(&audio,0);
            }
            if (p->state != UL_EXITED)
                ul_process_exit(&s->processes, pid, 0);
            (void)ul_loader_destroy50(t->loader);
            (void)ul_process_reap(&s->processes, pid);
        }
        release(s->env, t->loader);
    }
    zero(g, sizeof *g);
}
static ul_process *text_runner267(shell_state54 *s,gui_slot *g)
{
    gui_slot *child=allocate(s->env,sizeof *child);
    if(!child)return 0;
    zero(child,sizeof *child);
    g->runner267=child;
    child->kind=GUI_DBASEC;
    app_slot117 *a=&child->app;
    a->loader=allocate(s->env,sizeof *a->loader);
    if(!a->loader)return 0;
    zero(a->loader,sizeof *a->loader);
    a->invoke=s->invoke;
    a->invoke.service.loader=a->loader;
    ul_process *p=ul_spawn_source50(a->loader,&s->processes,&s->shared.platform,&s->shared,
        &s->service.fs,DBASE_TUI350 "DBRUN   EXE",0,"DBASE      ",
        ul_dll_invoke50,&a->invoke,s==desktop153?gui_image386:app_image70,s);
    if(!p)return 0;
    a->pid=p->pid;
    ul_backend *b=&s->processes.ops;
    if(!b->map(b->ctx,p->space,UL_DBASE_STACK_BASE201,0,UL_DBASE_STACK_SIZE201,0xc0000000u))return 0;
    p->stack=UL_DBASE_STACK_TOP201;
    return p;
}
/* Load the DOS32 NC executable as a nested console process. Its screen
 * replies use the same validated wire/window ID as the suspended parent. */
static ul_process *text_nc296(shell_state54 *s,gui_slot *g)
{
    gui_slot *child=allocate(s->env,sizeof *child);
    if(!child)return 0;
    zero(child,sizeof *child);g->runner267=child;child->kind=GUI_CONSOLE;
    app_slot117 *a=&child->app;
    a->loader=allocate(s->env,sizeof *a->loader);
    if(!a->loader)return 0;
    zero(a->loader,sizeof *a->loader);a->invoke=s->invoke;a->invoke.service.loader=a->loader;
    ul_process *p=ul_spawn_source50(a->loader,&s->processes,&s->shared.platform,&s->shared,
        &s->service.fs,DBASE_TUI350 "NC32    EXE",0,"DBASE      ",ul_dll_invoke50,&a->invoke,s==desktop153?gui_image386:app_image70,s);
    if(p){a->pid=p->pid;child->space141=p->space;}
    return p;
}
static void text_nc_drop296(shell_state54 *s,gui_slot *g)
{
    if(g->runner267){gui_release(s,g->runner267);release(s->env,g->runner267);g->runner267=0;}
}
static int text_nc_view296(shell_state54 *s,app_slot117 *a,ul_process *p,rede_gui *r,unsigned op,unsigned id,unsigned rows,unsigned cols)
{
    if(!p)return 0;
    ul32 va=UL_STACK_TOP-UL_STACK_SIZE,result=0;
    r->id=id;r->kind=GUI_CONSOLE;r->version=GUI_ABI;r->op=op;r->cols=cols;r->rows=rows;
    r->console_edit=0;r->status=GUI_FAILED;r->caret=-1;r->capture=r->help=0;
    s->service.gui_console_space=p->space;
    int ok=ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,1)&&
        ul_call_entry50(&a->invoke,p->pid,p->entry,&va,1,0,&result)&&!result&&
        ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,0);
    s->service.gui_console_space=0;
    r->cwd_c[GUI_PATH-1]=r->cwd_d[GUI_PATH-1]=r->cwd_e[GUI_PATH-1]=r->path[GUI_PATH-1]=0;
    return ok&&r->version==GUI_ABI&&r->id==id&&r->kind==GUI_CONSOLE&&r->op==op&&
        r->cols==cols&&r->rows==rows&&r->status==GUI_LIVE&&r->caret>=-1&&r->caret<(int)(cols*rows)&&
        r->console_busy<=1&&r->capture>=0&&r->capture<=1&&!r->console_edit&&r->help>=0&&r->help<=7&&
        r->field_count>=0&&r->field_count<=128&&r->cliplen<=GUI_CLIP_CAP&&
        r->search_result>=-1&&r->search_result<=2&&
        !(r->editor_flags & ~(GUI_EDIT_SELECTED | GUI_EDIT_MODAL | GUI_EDIT_UNDO | GUI_EDIT_REDO | GUI_EDIT_DIRTY220));
}
static void gui_cleanup(shell_state54 *s)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        gui_release(s, &s->gui[i]);
}
static int gui_failure(rede_gui *r)
{
    r->status = GUI_FAILED;
    r->caret = -1;
    r->capture = r->help = 0;
    return 0;
}
static int gui_failure229(rede_gui *r,int why)
{
    r->field=why;
    return gui_failure(r);
}
static int gui_call(void *ctx, rede_gui *r)
{
    shell_state54 *s = ctx;
    gui_slot *g = 0;
    ul_process *p;
    ul32 result=0, va = UL_STACK_TOP - UL_STACK_SIZE;
    _Static_assert(sizeof(rede_gui) <= GUI_STACK_REQUEST, "GUI wire fits reserved stack area");
    if (r->op == GUI_OPEN)
    {
        const char *name = gui_program(r->kind);
        if (!name || !s->gui_next ||
            ((r->kind == GUI_TABLE || r->kind == GUI_DESIGN || r->kind == GUI_EDIT) &&
             s->service.format_pending))
            return gui_failure(r);
        if ((r->kind == GUI_TABLE || (r->kind == GUI_EDIT && r->path[0])) &&
            r->drive != 'C' && r->drive != 'D' && r->drive != 'E')
            return gui_failure(r);
        for (unsigned i = 0; i < GUI_LIMIT; i++)
        {
            gui_slot *t = &s->gui[i];
            if (t->id && t->kind == r->kind && r->kind != GUI_CONSOLE && r->kind != GUI_EDIT &&
                r->kind != GUI_DBASEC &&
                (r->kind != GUI_TABLE ||
                 (t->drive == r->drive && t->media == r->media && app_equal70(t->path, r->path))))
            {
                r->id = t->id;
                r->op = GUI_REFRESH;
                g = t;
                break;
            }
        }
        if (!g)
        {
            for (unsigned i = 0; i < GUI_LIMIT; i++)
                if (!s->gui[i].id)
                {
                    g = &s->gui[i];
                    break;
                }
            if (!g)
                return gui_failure229(r,GUI_ERR_SLOTS229);
#if defined(BUNDLE) && !defined(REDE_ISO_ONLY55)
            if (s->recovery235 && !s->service.cd && mount_atapi235(s))
                message("SH235 ISO9660 REMOUNT OK\n");
#endif
            char path[36] = DBASE_TUI350;
            for (unsigned i = 0; i < 12; i++)
                path[24 + i] = name[i];
            g->kind = r->kind;
            g->drive = r->drive;
            g->media = r->media;
            for (unsigned i = 0; i < GUI_PATH; i++)
                g->path[i] = r->path[i];
            g->app.loader = allocate(s->env, sizeof(*g->app.loader));
            if (!g->app.loader)
            {
                gui_release(s, g);
                return gui_failure229(r,GUI_ERR_MEMORY229);
            }
            zero(g->app.loader, sizeof(*g->app.loader));
            g->app.invoke = s->invoke;
            g->app.invoke.service.loader = g->app.loader;
            const char *exe = path;
            if (r->kind == GUI_DBASEC)
                exe = r->path[0] ? DBASE_TUI350 "DBRUN   EXE" : path;
            p = ul_spawn_source50(g->app.loader, &s->processes, &s->shared.platform, &s->shared,
                                  &s->service.fs, exe, 0, "DBASE      ", ul_dll_invoke50,
                                  &g->app.invoke, s==desktop153?gui_image386:app_image70, s);
            if (!p)
            {
                ul32 why=g->app.loader->spawn_error229;
                gui_release(s,g);
                return gui_failure229(r,why>=UL_SPAWN_SLOTS229 && why<=UL_SPAWN_MAPPING229
                    ? GUI_ERR_SLOTS229+(int)why-UL_SPAWN_SLOTS229 : GUI_ERR_PE229);
            }
            g->app.pid = p->pid;
            g->space141 = p->space;
            if (r->kind == GUI_DBASEC)
            {
                ul_backend *b = &s->processes.ops;
                if (!b->map(b->ctx, p->space, UL_DBASE_STACK_BASE201, 0,
                            UL_DBASE_STACK_SIZE201, 0xc0000000u))
                {
                    gui_release(s, g);
                    return gui_failure229(r,GUI_ERR_STACK229);
                }
                p->stack = UL_DBASE_STACK_TOP201;
            }
            g->id = s->gui_next++;
            r->id = g->id;
            if (g->kind == GUI_FTP)
                s->service.gui_ftp_space = p->space;
            if (g->kind == GUI_TABLE || g->kind == GUI_DESIGN || g->kind == GUI_EDIT)
                s->service.gui_documents++;
            message("GUI133 RING3 APP LOADED\n");
        }
    }
    else
        for (unsigned i = 0; i < GUI_LIMIT; i++)
            if (s->gui[i].id && s->gui[i].id == r->id)
            {
                g = &s->gui[i];
                break;
            }
    if (!g || !(p = ul_process_find(&s->processes, g->app.pid)))
        return gui_failure(r);
    r->kind = g->kind;
    if (r->op != GUI_SAVE_AS)
    {
        r->drive = g->drive;
        r->media = g->media;
    }
    if ((r->op == GUI_SAVE || r->op == GUI_SAVE_AS) && g->kind != GUI_EDIT)
        return gui_failure(r);
    if (r->op == GUI_SAVE_AS && (r->drive != 'C' && r->drive != 'E'))
        return gui_failure(r);
    r->tick = s->env->ticks ? *s->env->ticks : 0;
    r->console_edit = 0;
    if ((r->op == GUI_FIELDS || r->op == GUI_FIND_MORE || r->op == GUI_FIND_CANCEL) &&
        g->kind != GUI_TABLE)
        return gui_failure(r);
    if (r->op == GUI_FIND && g->kind != GUI_TABLE && g->kind != GUI_EDIT)
        return gui_failure(r);
    if (r->op == GUI_EDIT_ACTION &&
        (g->kind != GUI_EDIT || r->field < GUI_ED_CLOSE || r->field > GUI_ED_REDO))
        return gui_failure(r);
    if ((r->op == GUI_SOURCE || r->op == GUI_PRINT207) && g->kind != GUI_EDIT)
        return gui_failure(r);
    if ((r->op == GUI_SOURCE_APPEND || r->op == GUI_RUN || r->op == GUI_TASK_SWITCH) &&
        g->kind != GUI_DBASEC)
        return gui_failure(r);
    if (r->op == GUI_TASK_SWITCH &&
        ((r->field != 1 && r->field != -1) || (r->pressed != 0 && r->pressed != 1)))
        return gui_failure(r);
    if (g->kind != GUI_EDIT && r->op != GUI_SOURCE_APPEND)
        r->cliplen = 0;
    if (r->op == GUI_TICK && g->kind != GUI_CONSOLE)
        return gui_failure(r);
    r->cwd_c[GUI_PATH - 1] = r->cwd_d[GUI_PATH - 1] = r->cwd_e[GUI_PATH - 1] = 0;
    r->status = GUI_FAILED;
    r->help = r->capture = 0;
    r->caret = -1;
    r->editor_flags = 0;
    if (r->op != GUI_OPEN && r->op != GUI_FIND && r->op != GUI_SAVE_AS)
        zero(r->path, sizeof r->path);
    zero(r->cells, sizeof r->cells);
    ul32 id = g->id, op = r->op, rows = r->rows, cols=r->cols;
    if(g->runner267 && op==GUI_SOURCE_APPEND && r->pressed){
        gui_release(s,g->runner267);
        release(s->env,g->runner267);
        g->runner267=0;
    }
    app_slot117 *active267=g->runner267?&g->runner267->app:&g->app;
    if(g->runner267 && !(p=ul_process_find(&s->processes,active267->pid))){
        gui_release(s,g);
        return gui_failure(r);
    }
    int called = 0;
    if (ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 1))
    {
        if (g->kind == GUI_CONSOLE)
            s->service.gui_console_space = p->space;
        called = ul_call_entry50(&active267->invoke, p->pid, p->entry, &va, 1, 0, &result);
        if(called && result && g->kind==GUI_DBASEC && !g->path[0] && !g->runner267 &&
           (op==GUI_RUN || op==GUI_KEY || op==GUI_MOUSE)){
            ul_process *child=text_runner267(s,g);
            if(!child || !db_transfer267(s,p,result,&g->runner267->app,child) ||
               !ul_copy46(&s->shared.platform,child->space,va,r,sizeof *r,1)){
                gui_release(s,g);
                return gui_failure229(r,GUI_ERR_CALL229);
            }
            p=child;
            message("DBRUN267 TEXT RING3 LOADED\n");
            called=ul_call_entry50(&g->runner267->app.invoke,p->pid,p->entry,&va,1,0,&result);
        }
        s->service.gui_console_space = 0;
    }
    if (!called || result || !ul_copy46(&s->shared.platform, p->space, va, r, sizeof *r, 0) ||
        r->version != GUI_ABI || r->op != op || r->id != id || r->kind != g->kind ||
        r->rows != rows || r->cols!=cols || r->status > GUI_CLOSED || r->caret < -1 || r->caret >= (int)(cols*rows) || r->search_result < -1 ||
        r->search_result > (op == GUI_SAVE ? 3 : 2) || r->console_busy > 1 || r->field_count < 0 ||
        r->field_count > 128 || r->help < 0 || r->help > 7 || r->capture < 0 || r->capture > 1 ||
        r->cliplen > GUI_CLIP_CAP ||
        (r->editor_flags & ~(GUI_EDIT_SELECTED | GUI_EDIT_MODAL | GUI_EDIT_UNDO | GUI_EDIT_REDO | GUI_EDIT_DIRTY220)))
    {
        gui_release(s, g);
        r->id = id;
        return gui_failure229(r,(!called || result)?GUI_ERR_CALL229:GUI_ERR_REPLY229);
    }
    if (r->op == GUI_FIND || r->op == GUI_FIND_MORE || r->op == GUI_FIND_CANCEL)
        g->search_pending = r->search_result == 2;
    if (op == GUI_SAVE || op == GUI_SAVE_AS)
        g->save_pending = r->search_result == 3;
    r->cwd_c[GUI_PATH - 1] = r->cwd_d[GUI_PATH - 1] = r->cwd_e[GUI_PATH - 1] = 0;
    r->path[GUI_PATH - 1] = 0;
    if(g->kind==GUI_CONSOLE&&g->runner267&&r->status==GUI_CLOSED&&op!=GUI_CLOSE){
        text_nc_drop296(s,g);
        if(!text_nc_view296(s,&g->app,ul_process_find(&s->processes,g->app.pid),r,GUI_REFRESH,id,rows,cols))
            return gui_failure(r);
        r->op=op;
    }
    if(g->kind==GUI_CONSOLE&&!g->runner267&&r->console_edit==GUI_NC296&&op==GUI_KEY&&r->status==GUI_LIVE){
        ul_process *child=text_nc296(s,g);
        r->path[0]=0;r->field=GUI_NC_OPEN296;
        if(child&&text_nc_view296(s,&g->runner267->app,child,r,GUI_OPEN,id,rows,cols)){
            message("NC296 DOS32 NESTED PE LOADED\n");r->op=op;
        }else{
            text_nc_drop296(s,g);
            if(!text_nc_view296(s,&g->app,ul_process_find(&s->processes,g->app.pid),r,GUI_REFRESH,id,rows,cols))
                return gui_failure(r);
            r->op=op;
        }
    }
    if (r->console_edit && (g->kind != GUI_CONSOLE ||
                            (r->console_edit != GUI_CONSOLE_EDIT && r->console_edit != GUI_CONSOLE_DBRUN &&
                             r->console_edit != GUI_CONSOLE_TBLEDIT) ||
                            (r->drive != 'C' && r->drive != 'D' && r->drive != 'E')))
        return gui_failure(r);
    int table_opened = g->kind == GUI_TABLE && !g->path[0] && r->path[0] &&
                       (op == GUI_KEY || op == GUI_MOUSE);
    if (table_opened && r->drive != 'C' && r->drive != 'D' && r->drive != 'E')
        return gui_failure(r);
    if (table_opened || ((op == GUI_SAVE || op == GUI_SAVE_AS) && r->search_result == 1))
    {
        g->drive = r->drive;
        g->media = r->media;
        for (unsigned i = 0; i < GUI_PATH; i++)
            g->path[i] = r->path[i];
    }
    if (r->status != GUI_LIVE)
        gui_release(s, g);
    return 0;
}
