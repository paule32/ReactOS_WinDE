/* Linux i386 test harness: actually execute the generated PE32 machine code
 * after mapping/binding via the new loader. No Windows or guest kernel ABI. */
#include "dll.h"
#include "app.h"
#include "pe_fixtures45.h"
static ul_modules modules;
static app45 a;
static tv_cell cells[80 * 25];
static unsigned char data[65536];
static void terminate(unsigned n)
{
    __asm__ volatile("int $0x80" ::"a"(1), "b"(n) : "memory");
    for (;;)
    {
    }
}
#define CHECK(x) do{if(!(x))terminate((__LINE__%250)+1);}while(0)
static ul32 sys3(ul32 n, ul32 x, ul32 y, ul32 z)
{
    ul32 r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(x), "c"(y), "d"(z) : "memory", "cc");
    return r;
}
static ul8 *reserve(ul32 base, ul32 size)
{
    ul32 p[6] = {base, size, 3, 0x100022u, 0xffffffffu, 0};
    ul32 r = sys3(90, (ul32)p, 0, 0);
    CHECK(r == base);
    return (ul8 *)r;
}
static void protect(const ul_pe *p, ul32 base)
{
    CHECK(!sys3(125, base, 4096, 1));
    for (ul32 i = 0; i < p->count; i++)
    {
        const ul_section *s = &p->sec[i];
        ul32 prot = 1;
        if (s->flags & 0x80000000u)
            prot |= 2;
        if (s->flags & 0x20000000u)
            prot |= 4;
        CHECK(!sys3(125, base + s->va, (s->span + 4095) & ~4095u, prot));
    }
}
typedef int (*entry_fn)(app45 *);
static entry_fn load_app(const ul8 *f, ul32 n)
{
    ul_pe p;
    ul8 *m;
    ul32 mask;
    CHECK(ul_pe_parse(f, n, &p));
    m = reserve(p.base, p.size);
    CHECK(ul_pe_map(f, n, &p, m, p.size, p.base));
    CHECK(ul_module_bind(&modules, &p, m, &mask) && mask);
    protect(&p, p.base);
    return (entry_fn)(p.base + p.entry);
}
static int event(entry_fn f, unsigned event, unsigned key)
{
    a.event = event;
    a.key = key;
    return f(&a);
}
static void setup(void)
{
    for (ul32 i = 0; i < sizeof a; i++)
        ((ul8 *)&a)[i] = 0;
    a.magic = APP45_MAGIC;
    a.screen = (tv_surface){cells, 80, 25};
    a.data = data;
    a.capacity = sizeof data;
    a.year = 126;
    a.month = 12;
    a.day = 1;
}
void _start(void)
{
    ul_pe p;
    ul8 *m;
    ul_module *s;
    entry_fn ed, des, db;
    ul32 hdr, rec;
    ul_modules_init(&modules);
    CHECK(ul_pe_parse(pe_tvision, sizeof pe_tvision, &p));
    m = reserve(p.base, p.size);
    s = ul_module_load(&modules, "TVISION.DLL", pe_tvision, sizeof pe_tvision, m, p.size, p.base);
    CHECK(s);
    protect(&s->pe, s->base);
    ed = load_app(pe_editor, sizeof pe_editor);
    des = load_app(pe_dbfdes, sizeof pe_dbfdes);
    db = load_app(pe_dbfedit, sizeof pe_dbfedit);
    CHECK(s->refs == 4);
    setup();
    data[0] = 'A';
    a.size = 1;
    CHECK(event(ed, APP45_OPEN, 0));
    CHECK(event(ed, APP45_KEY, 257));
    CHECK(event(ed, APP45_KEY, 'B'));
    CHECK(a.size == 2 && data[0] == 'A' && data[1] == 'B');
    CHECK(event(ed, APP45_RENDER, 0));
    CHECK((cells[2 * 80 + 1] & 255) == 'A');
    CHECK(event(ed, APP45_SAVE, 0) == APP45_DIRTY);
    setup();
    CHECK(event(des, APP45_OPEN, 0));
    CHECK(event(des, APP45_KEY, APP45_K_ADD));
    CHECK(event(des, APP45_KEY, 'n'));
    CHECK(event(des, APP45_KEY, 'a'));
    CHECK(event(des, APP45_KEY, 'm'));
    CHECK(event(des, APP45_KEY, 'e'));
    CHECK(!event(des, APP45_KEY, 228));
    CHECK(event(des, APP45_RENDER, 0));
    CHECK(event(des, APP45_SAVE, 0) == APP45_DIRTY);
    CHECK(data[0] == 3 && data[32] == 'N' && data[35] == 'E' && data[43] == 'C');
    hdr = a45_16(data + 8);
    rec = a45_16(data + 10);
    CHECK(hdr == 65 && rec == 33 && data[hdr] == 26);
    CHECK(event(des, APP45_KEY, APP45_K_INDEX));
    CHECK(event(des, APP45_SAVE, 0) == APP45_ERROR);
    /* Add two records to the generated empty DBF for editing. */
    data[4] = 2;
    for (ul32 i = 0; i < rec * 2; i++)
        data[hdr + i] = ' ';
    data[hdr + 1] = 'A';
    data[hdr + rec + 1] = 'B';
    data[hdr + rec * 2] = 26;
    setup();
    a.size = hdr + rec * 2 + 1;
    CHECK(event(db, APP45_OPEN, 0));
    CHECK(event(db, APP45_KEY, APP45_K_DOWN));
    CHECK(event(db, APP45_KEY, 'Z'));
    CHECK(data[hdr + rec + 1] == 'Z' && data[hdr + 1] == 'A');
    CHECK(event(db, APP45_RENDER, 0));
    CHECK((cells[4 * 80 + 10] & 255) == 'Z');
    CHECK(event(db, APP45_SAVE, 0) == APP45_DIRTY);
    a.size = 32;
    CHECK(event(db, APP45_OPEN, 0) == APP45_ERROR);
    terminate(0);
}
