/* Compile a PRG on its first executed DO. Ranges, names, references and
   exception types are VM-owned. No pointer into a file buffer is retained. */
unsigned db_module_at248(const db_program *p, unsigned pc)
{
    for (unsigned k = 1; k < p->module_count; k++)
        if (pc >= p->modules[k].start && pc < p->modules[k].end)
            return k;
    return 0;
}
int db_find_do248(const db_program *p, const char *path)
{
    for (unsigned k = 1; k < p->module_count; k++)
        if (equal(p->modules[k].path, path))
            return (int)k;
    return 0;
}
void db_do_error248(db_exception *e, const char *path, unsigned line, const char *detail)
{
    char *t = e->message;
    unsigned n = 0;
    while (*path && n < 100)
        t[n++] = *path++;
    if (line)
    {
        t[n++] = ':';
        unsigned a = n;
        do
        {
            t[n++] = (char)('0' + line % 10);
            line /= 10;
        } while (line);
        for (unsigned b = n - 1; a < b; a++, b--)
        {
            char c = t[a];
            t[a] = t[b];
            t[b] = c;
        }
    }
    t[n++] = ':';
    t[n++] = ' ';
    while (*detail && n + 1 < DB_TEXT_CAP)
        t[n++] = *detail++;
    t[n] = 0;
}
int db_compile_do248(db_program *p, const char *path, const unsigned char *src, unsigned n,
                     db_exception *e)
{
    int cached = db_find_do248(p, path);
    if (cached)
        return cached;
    if (p->module_count >= DB_MODULE_LIMIT || length(path) >= DB_TEXT_CAP)
        return raise_at(e, 1, "DO program or path limit reached");
    unsigned locals = p->last_local262;
    unsigned classes = p->count, methods = p->method_count, pool = p->pool_used, lex = p->lex_count;
    parser q = {0};
    q.p = p;
    q.scope = -1;
    q.first = p->code_count;
    q.l = (lexer){.p=src, .n=n, .line=1};
#ifdef REDE_DBASEW262
    q.l.stream = p->stream262;
#endif
    if (n >= 3 && src[0] == 0xef && src[1] == 0xbb && src[2] == 0xbf)
        q.l.i = 3;
    if (!lex_enter(&q, -1))
        goto fail;
    q.root = q.lex;
    step(&q);
    if (!block(&q, 0) || !resolve(&q))
        goto fail;

    db_module248 *m = &p->modules[p->module_count];
    copy(m->path, path);
    m->start = q.first;
    m->end = p->code_count;
    m->lex = q.root;
    m->argc = 0;
    /* Only the opening LOCAL list at program scope is a parameter list.
       Declarations do not run, even if they precede the LOCAL list. */
    for (unsigned at = m->start; at < m->end;)
    {
        db_instruction *j = &DB_INS262(p, at++);
        if (j->op == OP_PROC || j->op == OP_CLASS)
        {
            at = j->a;
            continue;
        }
        if (j->op != OP_LOCAL || j->lex != m->lex || m->argc == DB_PARAM_LIMIT)
            break;
        m->params[m->argc++] = j->a;
        j->b = 1;
    }
    return (int)p->module_count++;
fail:
    raise_at(e, p->error_line, p->error ? p->error : "Cannot compile PRG");
    p->error = 0;
    p->error_line = 0;
    p->count = classes;
    p->method_count = methods;
    p->pool_used = pool;
    p->lex_count = lex;
    p->last_local262 = locals;
    p->code_count = q.first;
    return 0;
}

static void bind_value248(db_variable *v, const db_value *arg)
{
    v->kind = arg->kind;
    if (arg->kind == VAL_OBJECT)
    {
        v->object = arg->number;
        v->kind = VAL_NONE;
    }
#ifdef REDE_GMP285
    else if(big_kind285(arg->kind))v->big=arg->big;
#endif
    else if (arg->kind == VAL_INT)
        v->number = arg->number;
    else if (arg->kind == VAL_STRING)
        copy(v->text, arg->text);
}
static int enter_do248(db_program *p, unsigned at, const db_value *args, db_exception *e)
{
    db_runtime *r = &p->exec;
    db_instruction *i = &DB_INS262(p, at);
    if (p->do_depth == DB_DO_LIMIT || r->call_depth >= DB_CALL_LIMIT)
        return raise_at(e, i->line, "DO recursion limit reached");
    const char *name = DB_STR262(p, i->a);
    if (!p->do_loader)
        return raise_at(e, i->line, "DO file service unavailable");
    int id = p->do_loader(p, db_module_at248(p, at), name, i->line, e);
    if (id <= 0 || (unsigned)id >= p->module_count)
        return 0;
    db_module248 *m = p->modules + id;
    if (i->d > m->argc)
        return raise_at(e, i->line, "More DO arguments than leading LOCAL names");
    if (m->argc > DB_LOCAL_LIMIT - r->local_count)
        return raise_at(e, i->line, "Local variable limit reached");
    p->do_frames[p->do_depth++] =
        (db_do_frame248){r->pc,   r->stop,      r->base_depth, r->lex,   r->param, ++r->call_depth,
                         i->line, (unsigned)id, r->self,       r->scope, r->sender};
    r->pc = m->start;
    r->stop = m->end;
    r->lex = m->lex;
    r->base_depth = r->depth;
    r->self = r->scope = r->sender = -1;
    r->param = 0;
    for (unsigned k = 0; k < m->argc; k++)
    {
        db_variable *v = declare_local(p, m->params[k]);
        if (k < i->d)
            bind_value248(v, args + k);
    }
    return 1;
}
/* Method invocations may nest inside a suspended DO. Only unwind a DO
   when it owns the current execution range. */
static int leave_do248(db_program *p, db_exception *error)
{
    db_runtime *r = &p->exec;
    if (!p->do_depth || p->do_frames[p->do_depth - 1].depth != r->call_depth)
        return 0;
    db_do_frame248 *f = p->do_frames + --p->do_depth;
    if (error)
    {
        char text[DB_TEXT_CAP];
        copy(text, error->message);
        db_do_error248(error, p->modules[f->module].path, error->line, text);
        error->line = f->line;
    }
    prune_locals(p, DB_SCOPE_LIMIT);
    --r->call_depth;
    r->pc = f->pc;
    r->stop = f->stop;
    r->lex = f->lex;
    r->base_depth = f->base;
    r->param = f->param;
    r->self = f->self;
    r->scope = f->scope;
    r->sender = f->sender;
    return 1;
}
