/* No moving reallocations. Parser backpatches and active DO callers can
   retain instruction pointers while new blocks are appended. */
static int room_instruction262(db_program *p)
{
    if (p->code_count / 4096 < p->blocks262) return 1;
    if (p->blocks262 >= DB_CODE_LIMIT / 4096) return 0;
    db_instruction *b = allocate262(4096 * sizeof *b);
    if (!b) return 0;
    p->instructions262[p->blocks262++] = b;
    return 1;
}
static int room_string262(db_program *p, unsigned n)
{
    unsigned at = p->pool_used;
    /* Never split a NUL-terminated literal across banks. */
    if ((at & 65535u) + n > 65536u) at = (at + 65535u) & ~65535u;
    if (n > DB_POOL_CAP - at) return 0;
    if (at > p->pool_used)
        for (unsigned i=p->pool_used;i<at;i++) *DB_STR262(p,i)=0;
    if (at / 65536 >= p->banks262)
    {
        char *b = allocate262(65536);
        if (!b) return 0;
        p->strings262[p->banks262++] = b;
    }
    p->pool_used = at;
    return 1;
}
static int room_scope262(db_program *p)
{
    if (p->lex_count / 8192 < p->scopes262) return 1;
    if (p->scopes262 >= DB_SCOPE_LIMIT / 8192) return 0;
    int *b = allocate262(8192 * sizeof *b);
    if (!b) return 0;
    p->parents262[p->scopes262++] = b;
    return 1;
}
void db_dispose262(db_program *p)
{
    db_cancel(p);
    while (p->blocks262) release262(p->instructions262[--p->blocks262]);
    while (p->banks262) release262(p->strings262[--p->banks262]);
    while (p->scopes262) release262(p->parents262[--p->scopes262]);
    p->code_count = p->pool_used = p->lex_count = p->last_local262 = 0;
    p->object_count = p->module_count = p->output_count = 0;
    p->stream262 = 0;
}
