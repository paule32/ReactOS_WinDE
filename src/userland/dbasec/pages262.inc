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
/* Grow only as required; callers retain numeric object IDs, not pointers. */
static int room_objects293(db_program *p, unsigned need)
{
    if (need <= p->object_capacity293) return 1;
    if (need > DB_OBJECT_LIMIT) return 0;
    unsigned cap = p->object_capacity293 ? p->object_capacity293 * 2 : 64;
    if (cap < need) cap = need;
    if (cap > DB_OBJECT_LIMIT) cap = DB_OBJECT_LIMIT;
    db_object *a = allocate262(cap * sizeof *a);
    if (!a) return 0;
    for (unsigned i=0;i<p->object_count;i++) a[i]=p->objects[i];
    release262(p->objects); p->objects=a; p->object_capacity293=cap;
    return 1;
}
static int room_members293(db_program *p)
{
    if (p->member_count < p->member_capacity293) return 1;
    if (p->member_count >= DB_MEMBER_LIMIT) return 0;
    unsigned cap = p->member_capacity293 ? p->member_capacity293 * 2 : 192;
    if (cap > DB_MEMBER_LIMIT) cap = DB_MEMBER_LIMIT;
    db_member *a = allocate262(cap * sizeof *a);
    if (!a) return 0;
    for (unsigned i=0;i<p->member_count;i++) a[i]=p->members[i];
    release262(p->members); p->members=a; p->member_capacity293=cap;
    return 1;
}
/* Methods must never move: an active DO can compile another module. */
static int room_method293(db_program *p)
{
    if(p->method_count>=DB_METHOD_LIMIT)return 0;
    if(p->method_count/128 < p->method_banks293)return 1;
    db_method *a=allocate262(128*sizeof *a);
    if(!a)return 0;
    p->methods293[p->method_banks293++]=a;
    return 1;
}
void db_dispose262(db_program *p)
{
    db_cancel(p);
    while (p->blocks262) release262(p->instructions262[--p->blocks262]);
    while (p->banks262) release262(p->strings262[--p->banks262]);
    while (p->scopes262) release262(p->parents262[--p->scopes262]);
    p->code_count = p->pool_used = p->lex_count = p->last_local262 = 0;
    while(p->method_banks293)release262(p->methods293[--p->method_banks293]);
    p->method_count=0;
    release262(p->objects); p->objects=0; p->object_capacity293=0;
    release262(p->members); p->members=0; p->member_capacity293=0;
    p->object_count = p->member_count = p->module_count = p->output_count = 0;
    p->stream262 = 0;
}
