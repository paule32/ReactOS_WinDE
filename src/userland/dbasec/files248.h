/* Shared by the F2 and Project Manager interpreters. Resolve files
   relative to the calling program using the existing #include rules. */
#include "source266.h"
static void pp_release218(void *ctx, unsigned char *p)
{
    (void)ctx;
    do_free248(p);
}
static int pp_read218(void *ctx, const char *parent, const char *name, char resolved[256],
                      unsigned char **data, unsigned *bytes)
{
    (void)ctx;
    return pp_resolve218(parent, name, resolved) &&
           pp_read_path266(pp_drive218, pp_media218, resolved, PP218_CAP, data, bytes);
}
static int do_failure248(db_exception *e, unsigned line, const char *path, unsigned row,
                         const char *error)
{
    e->type = DB_BASE_EXCEPTION;
    e->line = line;
    db_do_error248(e,path,row,error);
    return 0;
}
static int load_do248(db_program *p, unsigned caller, const char *name, unsigned line,
                      db_exception *e)
{
    pp218 *root = p->do_context;
    const char *from =
        caller ? p->modules[caller].path : root->names[pp218_location(root, line).file];
    char path[256];
    if (!pp_resolve218(from, name, path))
        return do_failure248(e, line, name, 0, "Invalid DO path");
    int id = db_find_do248(p, path);
    if (id)
        return id;
    unsigned char *src = 0;
    unsigned n = 0;
    if (!pp_read218(0, from, name, path, &src, &n))
        return do_failure248(e, line, path, 0, "Cannot read DO program");
    pp218 *pp = do_alloc248(sizeof *pp);
    if (!pp)
    {
        pp_release218(0, src);
        return do_failure248(e, line, path, 0, "No memory for DO");
    }
    pp->read = pp_read218;
    pp->release = pp_release218;
    for (unsigned k = 0; k < 16; k++)
    {
        pp->date[k] = root->date[k];
        pp->time[k] = root->time[k];
    }
    int state = pp218_run(pp, path, src, n, 0);
    if (state != PP218_OK)
    {
        do_failure248(e, line, pp->names[pp->where.file], pp->where.line,
                      state == PP218_PAUSED ? "#break requires an interactive F2 session"
                                            : pp->error);
    }
    else
    {
        db_exception problem;
#ifdef REDE_DBASEW262
        p->stream262 = pp;
#endif
        id = db_compile_do248(p, path, (const unsigned char *)pp->out, pp->used, &problem);
#ifdef REDE_DBASEW262
        p->stream262 = 0;
#endif
        if (!id)
        {
            pp218_pos at = pp218_location(pp, problem.line);
            do_failure248(e, line, pp->names[at.file], at.line, problem.message);
        }
        else
        {
            db_module248 *m = &p->modules[id];
            for (unsigned k = m->start; k < m->end; k++)
                DB_INS262(p, k).line = pp218_location(pp, DB_INS262(p, k).line).line;
        }
    }
#ifdef REDE_DBASEW262
    pp_dispose262(pp);
#else
    pp218_abort(pp);
#endif
    do_free248(pp);
    pp_release218(0, src);
    return id;
}
static void connect_do248(db_program *p, pp218 *root)
{
    p->do_context = root;
    p->do_loader = load_do248;
}
#ifdef REDE_BC267
#include "cache267.h"
#endif
