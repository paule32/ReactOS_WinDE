/* Shared disk codec for the two compiler/runner pairs. The fixed auxiliary
   records below contain only 32-bit words and bytes. Never serialize a VM. */
#include "bytecode267.h"
#ifdef _WIN32
#include "../shell32/heap.h"
#define bc_alloc267(n) HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (n))
#define bc_free267(p) HeapFree(GetProcessHeap(), 0, (p))
#else
#include <stdlib.h>
#define bc_alloc267(n) calloc(1, (n))
#define bc_free267(p) free(p)
#endif
_Static_assert(sizeof(db_class) == 152 && sizeof(db_method) == 544 && sizeof(db_module248) == 784 &&
                   sizeof(pp218_message) == 268,
               "v1 records");
#ifdef REDE_DBASEW262
#define MAP267(p) ((p)->runs)
#define MAPSIZE267 12u
#define POLL267(i) (!((i) & 4095u) && db_break263())
#else
#define MAP267(p) ((p)->map)
#define MAPSIZE267 8u
#define POLL267(i) 0
#endif
static void bytes267(void *dst, const void *src, unsigned n)
{
    unsigned char *a = dst;
    const unsigned char *b = src;
    for (unsigned i = 0; i < n; i++)
        a[i] = b[i];
}
unsigned db_hash267(const unsigned char *s, unsigned n)
{
    unsigned h = 2166136261u;
    for (unsigned i = 0; i < n; i++)
    {
#ifdef REDE_DBASEW262
        if (!(i & 65535u) && db_break263())
            return 0;
#endif
        h = (h ^ s[i]) * 16777619u;
    }
    return h;
}
static unsigned checksum267(const unsigned char *s, unsigned n)
{
    /* checksum field excluded */
    return db_hash267(s, 88) ^ db_hash267(s + 92, n - 92);
}
static unsigned entry267(const db_program *p)
{
    unsigned at = 0;
    while (at < p->modules[0].end)
    {
        const db_instruction *j = &DB_INS262(p, at);
        if (j->op != OP_CLASS && j->op != OP_PROC)
            break;
        if (j->a <= at || j->a > p->modules[0].end)
            return 0;
        at = j->a;
    }
    return DB_HEADER267 + at * DB_RECORD267;
}
static int layout267(db_header267 *h)
{
    /* Validate both targets even on a DOS32 host. Decoding only ever uses the
       active target's layout and its own allocation limits. */
    unsigned gui = h->target == 2;
    if ((!gui && h->target != 1) || h->count > (gui ? 16777216u : 16384u) || !h->strings ||
        h->strings > (gui ? 536870912u : 262144u) || !h->scopes ||
        h->scopes > (gui ? 16777216u : 4096u) || h->classes > DB_CLASS_LIMIT ||
        h->methods > (gui ? DB_GUI_METHODS293 : DB_TEXT_METHODS293) || !h->modules || h->modules > DB_MODULE_LIMIT || !h->files ||
        h->files > PP218_FILES || h->inputs > PP218_FILES || h->maps > h->lines ||
        h->messages > PP218_MESSAGES || (!gui && (h->lines > 16384u || h->maps != h->lines)))
        return 0;
    unsigned map_size = gui ? 12 : 8;
    h->code = DB_HEADER267;
    h->data = h->code + h->count * DB_RECORD267;
    h->init = h->data + h->strings;
    unsigned n = h->init + h->scopes * 4 + h->classes * sizeof(db_class) +
                 h->methods * sizeof(db_method) + h->modules * sizeof(db_module248) +
                 h->files * 256 + h->messages * sizeof(pp218_message);
    if (h->maps > (0x7fffffffu - n - h->inputs * sizeof(db_input267)) / map_size)
        return 0;
    h->dependencies = n + h->maps * map_size;
    h->total = h->dependencies + h->inputs * sizeof(db_input267);
    return 1;
}
/* A PRO/WFO holds at most two self-contained images. Each checksum covers
   one image. Offsets in the second header are relative to its own start. */
static int one267(const unsigned char *s, unsigned n, db_header267 *h)
{
    if (!s || n < DB_HEADER267)
        return 0;
    bytes267(h, s, DB_HEADER267);
    db_header267 t = *h;
    unsigned extent = h->alternate ? h->alternate : n;
    return h->magic == DB_MAGIC267 && h->format == DB_FORMAT267 && h->compiler == DB_VERSION267 &&
           h->total == n && extent <= n && h->date[15] == 0 && h->time[15] == 0 && h->flags <= 1 &&
           layout267(&t) && t.code == h->code && t.data == h->data && t.init == h->init &&
           t.dependencies == h->dependencies && t.total == extent && h->entry >= h->code &&
           h->entry <= h->data && (h->entry - h->code) % DB_RECORD267 == 0 &&
           h->checksum == checksum267(s, extent);
}
int db_header_ok267(const unsigned char *s, unsigned n, db_header267 *h)
{
    if (!one267(s, n, h))
        return 0;
    db_header267 other;
    return !h->alternate || (one267(s + h->alternate, n - h->alternate, &other) &&
                             other.target != h->target && !other.alternate);
}
/* 0 malformed, 1 target present, 2 valid file for the other target. */
int db_select267(const unsigned char *s, unsigned n, db_header267 *h, unsigned *offset)
{
    *offset = 0;
    if (!db_header_ok267(s, n, h))
        return 0;
    if (h->target == DB_TARGET267)
        return 1;
    if (!h->alternate)
        return 2;
    *offset = h->alternate;
    bytes267(h, s + *offset, sizeof *h);
    return h->target == DB_TARGET267;
}
static void seal267(unsigned char *data, unsigned total, unsigned next)
{
    db_header267 h;
    bytes267(&h, data, sizeof h);
    h.total = total;
    h.alternate = next;
    bytes267(data, &h, sizeof h);
    h.checksum = checksum267(data, next ? next : total);
    bytes267(data, &h, sizeof h);
}
/* Both inputs have already passed the v1 envelope checks. Keep the opposite
   target intact when replacing the active image. Never append a third one. */
int db_pair267(db_blob267 current, db_blob267 old, db_blob267 *out)
{
    db_header267 h;
    *out = current;
    if (!old.data)
        return 1;
    bytes267(&h, old.data, sizeof h);
    unsigned off = 0, size = h.alternate ? h.alternate : old.size;
    if (h.target == DB_TARGET267)
    {
        if (!h.alternate)
            return 1;
        off = h.alternate;
        size = old.size - off;
    }
    if (size > 0x7fffffffu - current.size)
        return 0;
    unsigned total = current.size + size;
    unsigned char *p = bc_alloc267(total);
    if (!p)
        return 0;
    bytes267(p, current.data, current.size);
    bytes267(p + current.size, old.data + off, size);
    seal267(p, total, current.size);
    seal267(p + current.size, size, 0);
    *out = (db_blob267){p, total};
    return 1;
}
static void put_string267(char *dst, const char *src)
{
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}
int db_encode267(db_program *p, pp218 *pp, const db_inputs267 *deps, db_blob267 *out)
{
    db_header267 h = {.magic = DB_MAGIC267,
                      .format = DB_FORMAT267,
                      .compiler = DB_VERSION267,
                      .target = DB_TARGET267,
                      .entry = entry267(p),
                      .count = p->code_count,
                      .strings = p->pool_used,
                      .scopes = p->lex_count,
                      .classes = p->count,
                      .methods = p->method_count,
                      .modules = p->module_count,
                      .files = pp->files,
                      .lines = pp->lines,
                      .messages = pp->messages,
                      .inputs = deps->count,
                      .flags = deps->volatile_input};
#ifdef REDE_DBASEW262
    h.maps = pp->run_count;
#else
    h.maps = h.lines;
#endif
    if (p->error || pp->error[0] || !layout267(&h) || !h.entry)
        return 0;
    put_string267(h.date, pp->date);
    put_string267(h.time, pp->time);
    unsigned char *s = bc_alloc267(h.total);
    if (!s)
        return 0;
    unsigned off = h.code;
#define WRITE267(ptr, n)                                                                           \
    do                                                                                             \
    {                                                                                              \
        unsigned len267 = (n);                                                                     \
        bytes267(s + off, (ptr), len267);                                                          \
        off += len267;                                                                             \
    } while (0)
    for (unsigned k = 0; k < h.count; k++)
    {
        if (POLL267(k))
        {
            bc_free267(s);
            return 0;
        }
        db_instruction *j = &DB_INS262(p, k);
        s[off++] = (unsigned char)j->op;
        unsigned arg[] = {j->line, j->a, j->b, j->c, j->d, j->lex};
        WRITE267(arg, 24);
    }
    for (unsigned i = 0; i < h.strings; i++)
        s[off++] = (unsigned char)*DB_STR262(p, i);
    for (unsigned i = 0; i < h.scopes; i++)
        WRITE267(&DB_PARENT262(p, i), 4);
    for (unsigned i = 0; i < h.classes; i++)
    {
        db_class c = p->classes[i];
        for (unsigned j = length(c.name); j < DB_NAME_CAP; j++)
            c.name[j] = 0;
        for (unsigned j = length(c.base_name); j < DB_NAME_CAP; j++)
            c.base_name[j] = 0;
        WRITE267(&c, sizeof c);
    }
    for(unsigned i=0;i<h.methods;i++) WRITE267(&DB_METHOD293(p,i),sizeof(db_method));
    for (unsigned i = 0; i < h.modules; i++)
    {
        db_module248 m = p->modules[i];
        for (unsigned j = length(m.path); j < 256; j++)
            m.path[j] = 0;
        for (unsigned j = m.argc; j < DB_PARAM_LIMIT; j++)
            m.params[j] = 0;
        WRITE267(&m, sizeof m);
    }
    for (unsigned i = 0; i < h.files; i++)
    {
        put_string267((char *)s + off, pp->names[i]);
        off += 256;
    }
    WRITE267(MAP267(pp), h.maps * MAPSIZE267);
    for (unsigned i = 0; i < h.messages; i++)
    {
        pp218_message m = pp->message[i];
        for (unsigned j = length(m.text); j < 256; j++)
            m.text[j] = 0;
        WRITE267(&m, sizeof m);
    }
    WRITE267(deps->item, h.inputs * sizeof(db_input267));
#undef WRITE267
    bytes267(s, &h, sizeof h);
    h.checksum = checksum267(s, h.total);
    bytes267(s, &h, sizeof h);
    *out = (db_blob267){s, h.total};
    return 1;
}
static int terminated267(const char *v, unsigned n)
{
    for (unsigned k = 0; k < n; k++)
        if (!v[k])
            return 1;
    return 0;
}
static int string267(const db_program *p, unsigned k)
{
    if (k >= p->pool_used)
        return 0;
    unsigned n = p->pool_used - k;
#ifdef REDE_DBASEW262
    unsigned bank = 65536 - (k & 65535u);
    if (n > bank)
        n = bank;
#endif
    return terminated267(DB_STR262(p, k), n < DB_TEXT_CAP ? n : DB_TEXT_CAP);
}
static int validate267(db_program *p, unsigned at, unsigned first, unsigned end)
{
    db_instruction *j = &DB_INS262(p, at);
    unsigned a = j->a, b = j->b, c = j->c, d = j->d;
    if (j->lex >= p->lex_count || !j->line)
        return 0;
#define STR267(x) string267(p, (x))
#define RANGE267(x) ((x) > at && (x) <= end)
#define TYPE267(x) ((x) < p->count + DB_CLASS_BIAS && (x) != DB_CLASS_BIAS - 1)
    switch (j->op)
    {
    case OP_CLASS:
    case OP_PROC:
    case OP_METHOD:
    case OP_BREAK:
        return RANGE267(a);
    case OP_JUMP:
        return a >= first && a <= end;
    case OP_IF:
        return RANGE267(b) && a >= b && a <= end;
    case OP_TRY:
        if (!RANGE267(a) || b < a || c < b || c > end)
            return 0;
        for (unsigned k = a; k < b;)
        {
            db_instruction *handler = &DB_INS262(p, k);
            if (handler->op != OP_CATCH || handler->b <= k || handler->b > b)
                return 0;
            k = handler->b;
        }
        return 1;
    case OP_CATCH:
        return STR267(a) && RANGE267(b) && STR267(c) && TYPE267(d);
    case OP_LOCAL:
        if (!STR267(a) || b > 1 || d != p->last_local262)
            return 0;
        p->last_local262 = at + 1;
        return 1;
    case OP_NEW:
#ifdef REDE_DBASEW262
        if (b > NEW275 && b < NEW275 + TYPES275)
            return STR267(a) && RANGE267(d) &&
                   (!nonvisual292((int)b - NEW275) ? c == 1 || c == 2 : c <= 1);
#endif
        return STR267(a) && TYPE267(b) && c <= 2 && RANGE267(d);
    case OP_CALL:
    case OP_PROC_CALL:
    case OP_DO:
        return STR267(a) && STR267(b) && RANGE267(c) && d <= DB_PARAM_LIMIT;
    case OP_BIND:
    case OP_PROPERTY:
        return STR267(a) && STR267(b);
    case OP_INVOKE:
        return STR267(a) && b <= DB_PARAM_LIMIT;
    case OP_PRINT:
    case OP_PRINT_MORE:
    case OP_RETURN:
        return RANGE267(b);
    case OP_THROW:
        return RANGE267(b) && STR267(a) && (!a || TYPE267(d));
    case OP_ASSIGN:
    case OP_SET:
        return STR267(a) && RANGE267(b);
    case OP_DECLARE:
        return STR267(a) && RANGE267(b) && c <= DB_PRIVATE &&
               (!d || (d == b && d == at + 2 && DB_INS262(p, d - 1).op == OP_PROPERTY));
    case OP_LITERAL:
    case OP_VAR:
        return STR267(a);
    case OP_PRINTER:
        return a >= 1 && a <= 3;
    case OP_NUMBER:
    case OP_ADD:
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
    case OP_NEG:
    case OP_EQ:
    case OP_NE:
    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE:
    case OP_NOT:
    case OP_AND:
    case OP_XOR:
    case OP_OR:
        return 1;
    default:
        return 0;
    }
#undef STR267
#undef RANGE267
#undef TYPE267
}
/* Destination is a fresh VM owned by DBRUN. No execution before all indices,
   class chains and source locations have been validated. */
int db_decode267(db_program *p, pp218 *pp, const unsigned char *s, unsigned size)
{
    db_header267 h;
    unsigned offset;
    if (db_select267(s, size, &h, &offset) != 1 || h.count > DB_CODE_LIMIT ||
        h.strings > DB_POOL_CAP || h.scopes > DB_SCOPE_LIMIT)
        return 0;
    s += offset;
    unsigned off = h.code;
#define READ267(ptr, n)                                                                            \
    do                                                                                             \
    {                                                                                              \
        unsigned len267 = (n);                                                                     \
        bytes267((ptr), s + off, len267);                                                          \
        off += len267;                                                                             \
    } while (0)
    p->code_count = p->pool_used = p->lex_count = p->last_local262 = 0;
    while (p->code_count < h.count)
    {
        if (POLL267(p->code_count))
            return 0;
#ifdef REDE_DBASEW262
        if (!room_instruction262(p))
            return 0;
#endif
        unsigned op = s[off++], v[6];
        READ267(v, 24);
        DB_INS262(p, p->code_count) = (db_instruction){op, v[0], v[1], v[2], v[3], v[4], v[5]};
        ++p->code_count;
    }
    while (p->pool_used < h.strings)
    {
        unsigned n = h.strings - p->pool_used;
#ifdef REDE_DBASEW262
        if (n > 65536)
            n = 65536;
        if (!room_string262(p, n))
            return 0;
#endif
        READ267(DB_STR262(p, p->pool_used), n);
        p->pool_used += n;
    }
    if (*DB_STR262(p, 0))
        return 0;
    while (p->lex_count < h.scopes)
    {
#ifdef REDE_DBASEW262
        if (!room_scope262(p))
            return 0;
#endif
        int parent;
        READ267(&parent, 4);
        if (parent < -1 || parent >= (int)p->lex_count)
            return 0;
        DB_PARENT262(p, p->lex_count) = parent;
        ++p->lex_count;
    }
    READ267(p->classes, h.classes * sizeof(db_class));
    p->count = h.classes;
    if(h.methods>DB_METHOD_LIMIT)return 0;
    p->method_count=0;
    while(p->method_count<h.methods){
#ifdef REDE_DBASEW262
        if(!room_method293(p))return 0;
#endif
        READ267(&DB_METHOD293(p,p->method_count),sizeof(db_method));
        p->method_count++;
    }
    READ267(p->modules, h.modules * sizeof(db_module248));
    p->module_count = h.modules;
    unsigned first = 0;
    for (unsigned i = 0; i < h.modules; i++)
    {
        db_module248 *m = p->modules + i;
        if (!terminated267(m->path, 256) || m->argc > DB_PARAM_LIMIT || m->lex >= h.scopes ||
            m->start != first || m->end < first || m->end > h.count)
            return 0;
        for (unsigned j = 0; j < m->argc; j++)
            if (!string267(p, m->params[j]))
                return 0;
        for (unsigned k = first; k < m->end; k++)
            if (!validate267(p, k, first, m->end))
                return 0;
        first = m->end;
    }
    if (first != h.count || entry267(p) != h.entry)
        return 0;
    p->entry267 = (h.entry - h.code) / DB_RECORD267;
    for (unsigned i = 0; i < h.classes; i++)
    {
        db_class *c = p->classes + i;
        if (!terminated267(c->name, 64) || !terminated267(c->base_name, 64) || !c->start ||
            c->start > c->end || c->end > h.count || DB_INS262(p, c->start - 1).op != OP_CLASS ||
            DB_INS262(p, c->start - 1).a != c->end)
            return 0;
        int parent = (int)i;
        for (unsigned k = 0; parent >= 0; k++)
        {
            if (k >= h.classes || (unsigned)parent >= h.classes)
                return 0;
            parent = p->classes[parent].parent;
        }
        if (
#ifdef REDE_DBASEW262
            parent < class275(TYPES275-1) ||
#else
            parent < DB_BASE_PRINTER ||
#endif
            parent == -1 || c->form != (parent == DB_BASE_FORM))
            return 0;
    }
    for (unsigned i = 0; i < h.methods; i++)
    {
        db_method *m = &DB_METHOD293(p,i);
        if (m->declaring < -1 || m->declaring >= (int)h.classes || m->argc > DB_PARAM_LIMIT ||
            !string267(p, m->name) || !string267(p, m->param) || !m->start || m->start >= m->end ||
            m->end > h.count ||
            DB_INS262(p, m->start - 1).op != (unsigned)(m->declaring < 0 ? OP_PROC : OP_METHOD) ||
            DB_INS262(p, m->start - 1).a != m->end)
            return 0;
        for (unsigned j = 0; j < m->argc; j++)
            if (!string267(p, m->params[j]))
                return 0;
    }
    pp->files = h.files;
    pp->lines = h.lines;
    pp->messages = h.messages;
    pp->where = (pp218_pos){0, 1};
    READ267(pp->names, h.files * 256);
    for (unsigned i = 0; i < h.files; i++)
        if (!terminated267(pp->names[i], 256))
            return 0;
#ifdef REDE_DBASEW262
    if (h.maps)
    {
        pp->runs = allocate262(h.maps * MAPSIZE267);
        if (!pp->runs)
            return 0;
    }
    pp->run_count = pp->run_capacity = h.maps;
#endif
    READ267(MAP267(pp), h.maps * MAPSIZE267);
    for (unsigned i = 0; i < h.maps; i++)
    {
#ifdef REDE_DBASEW262
        if (pp->runs[i].pos.file >= h.files || pp->runs[i].first > h.lines ||
            (!i ? pp->runs[i].first != 1 : pp->runs[i - 1].first >= pp->runs[i].first))
            return 0;
#else
        if (pp->map[i].file >= h.files)
            return 0;
#endif
    }
    READ267(pp->message, h.messages * sizeof(pp218_message));
    for (unsigned i = 0; i < h.messages; i++)
        if (pp->message[i].pos.file >= h.files || !terminated267(pp->message[i].text, 256))
            return 0;
#undef READ267
    put_string267(pp->date, h.date);
    put_string267(pp->time, h.time);
    p->error = p->runtime_error = 0;
    return off == h.dependencies;
}
