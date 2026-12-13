/* Exercise the actual PE mapper, automatic loader, system-call gate,
 * shared-page management and native build of the cabinet C decoder.
 * Ring-3 execution is represented by a callback, not a CPU emulator. */
#include "../kernel/userland/invoke.h"
#include "../kernel/userland/shell_service.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int RedeCabinetExpandImage(unsigned char *, unsigned, unsigned, unsigned);
#define NP 4096u
static ul32 pages[NP][1024], used[NP], kd[1024], live;
static const char *packed_dir, *plain_dir;
static const char *root_name="SHELL32.EXE";
static unsigned attaches, detaches, commits, root_calls, fail_cabinet;
static ul32 max_request229=0xffffffffu;
static ul_shared50 shared;
static ul_processes ps;
static ul32 pa(void *c)
{
    (void)c;
    for (unsigned i = 1; i < NP; i++)
        if (!used[i])
        {
            used[i] = 1;
            return i * 4096;
        }
    return 0;
}
static void pf(void *c, ul32 a)
{
    (void)c;
    assert(a / 4096 < NP && used[a / 4096]);
    used[a / 4096] = 0;
}
static void *ph(void *c, ul32 a)
{
    (void)c;
    return a < NP * 4096 ? pages[a / 4096] : 0;
}
static void *ma(void *c, ul32 n)
{
    (void)c;
    if(n>max_request229)return 0;
    void *p = malloc(n);
    if (p)
        live++;
    return p;
}
static void mf(void *c, void *p)
{
    (void)c;
    assert(live && p);
    live--;
    free(p);
}
static ul8 *read_file(const char *dir, const char *name, ul32 *n)
{
    char path[1024];
    assert(snprintf(path, sizeof path, "%s/%s", dir, name) > 0);
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    assert(!fseek(f, 0, SEEK_END));
    long len = ftell(f);
    assert(len > 0 && len <= UL_MAX_IMAGE);
    *n = (ul32)len;
    rewind(f);
    ul8 *b = malloc(*n);
    assert(b && fread(b, 1, *n, f) == *n);
    fclose(f);
    return b;
}
static int source(void *c, const char *path, const ul_backend *b, ul8 **out, ul32 *n)
{
    (void)c;
    char name[13];
    unsigned k = 0;
    assert(!strncmp(path, "DBASE      /", 12));
    path += 12;
    for (unsigned i = 0; i < 8; i++)
        if (path[i] != ' ')
            name[k++] = path[i];
    name[k++] = '.';
    for (unsigned i = 8; i < 11; i++)
        name[k++] = path[i];
    name[k] = 0;
    *out = 0;
    *n = 0;
    if (fail_cabinet && !strcmp(name, "CABINET.DLL"))
        return 0;
    ul8 *buf = read_file(packed_dir, name, n);
    if (!buf)
        return 0;
    *out = b->alloc(b->ctx, *n);
    assert(*out);
    memcpy(*out, buf, *n);
    free(buf);
    return 1;
}
static ul32 phys_at(ul32 space, ul32 va)
{
    ul32 *d = ph(0, space), *pt = ph(0, d[va >> 22] & ~4095u);
    return pt[(va >> 12) & 1023] & ~4095u;
}
static void verify_code(ul_platform43 *p, ul32 space, ul_pack120 *pk, const char *name)
{
    ul32 n;
    ul8 *f = read_file(plain_dir, name, &n);
    ul_pe pe;
    assert(f && ul_pe_parse(f, n, &pe));
    ul8 *m = malloc(pe.size), *code = malloc(pk->bytes);
    assert(m && code && ul_pe_map(f, n, &pe, m, pe.size, pk->base));
    assert(ul_copy46(p, space, pk->base + pk->code, code, pk->bytes, 0));
    assert(!memcmp(m + pk->code, code, pk->bytes));
    assert(!ul_user_range(p, space, pk->base + pk->code, pk->bytes, 1));
    assert(!ul_user_range(p, space, pk->base + pk->scratch, pk->bytes, 0));
    /* Initialized data is already available at entry, and its pages are RW.
     * Compare the complete .data image including the zero-filled tail. */
    ul32 h=ul_get32(f+60), table=h+24+f[h+20]+((ul32)f[h+21]<<8);
    for (ul32 i=0;i<pe.count;i++) {
        if(memcmp(f+table+i*40,".data\0\0\0",8)) continue;
        ul_section *d=&pe.sec[i];
        ul8 *actual=malloc(d->span);
        assert(actual && ul_user_range(p,space,pk->base+d->va,d->span,1));
        assert(ul_copy46(p,space,pk->base+d->va,actual,d->span,0));
        assert(!memcmp(m+d->va,actual,d->span));
        free(actual);
    }
    free(code);
    free(m);
    free(f);
}
static ul32 gate(ul_context46 *cpu, ul_gate49 *g, ul32 base, ul32 meta, ul32 op, ul32 eip)
{
    ul_trap46 trap = {0};
    trap.cs = 0x1b;
    trap.eip = eip;
    trap.eax = CAB120_SYSCALL;
    trap.ebx = base;
    trap.ecx = meta;
    trap.edx = op;
    assert(!cpu->dispatch(g, &trap));
    return trap.eax;
}
static int enter(void *opaque, ul32 space, ul32 entry, ul32 sp, ul32 *out)
{
    ul_context46 *cpu = opaque;
    ul_gate49 *g = cpu->opaque;
    ul_service49 *s = g->service;
    ul_loader50 *l = s->loader;
    ul_platform43 *p = s->platform;
    ul_process *proc = ul_process_find(s->processes, s->pid);
    ul_pack120 *pk = 0;
    const char *name = 0;
    ul32 stack[4], cabaddr, iat, kind = 0;
    ul8 stub[64];
    ul_pe pe;
    int dll = sp == UL_DLL_STACK_TOP-16u;
    assert(ul_copy46(p, space, sp, stack, dll ? 16 : 4, 0) && stack[0] == UL_CALL_GATE50);
    if (dll)
    {
        kind = stack[2];
        for (unsigned i = 0; i < UL_MODULE_LIMIT; i++)
            if (l->modules.slots[i].refs && l->modules.slots[i].base == stack[1])
            {
                pk = &l->pack120[i];
                name = l->modules.slots[i].name;
                break;
            }
        assert(pk && name && stack[3] == 0);
        if (kind)
            attaches++;
        else
            detaches++;
    }
    else
    {
        pk = &l->root_pack120;
        name = root_name;
        root_calls++;
        assert(proc && entry == proc->entry);
    }
    assert(pk && pk->state && ul_copy46(p, space, entry, stub, sizeof stub, 0));
    /* Inspect actual .loader bytes, including the resolved indirect IAT call. */
    assert(stub[0] == 0x9c && stub[1] == 0x60 && stub[2] == 0xe8 && stub[7] == 0x5b &&
           stub[8] == 0x81 && stub[9] == 0xeb);
    assert(ul_get32(stub + 10) == entry - pk->base + 7 && stub[14] == 0x68 &&
           ul_get32(stub + 15) == pk->meta && stub[19] == 0x53 && stub[20] == 0xff &&
           stub[21] == 0x93);
    ul_module *cab = ul_module_get(&l->modules, "CABINET.DLL");
    assert(cab && ul_module_export(cab, "RedeCabinetUnpackImage", 0, &cabaddr));
    assert(ul_copy46(p, space, pk->base + ul_get32(stub + 22), &iat, 4, 0) && iat == cabaddr);
    assert(gate(cpu, g, pk->base, pk->meta + 1, CAB120_STATUS, cabaddr) == CAB120_ERROR);
    assert(gate(cpu, g, pk->base, pk->meta, CAB120_STATUS, entry) == CAB120_ERROR);
    ul32 status = gate(cpu, g, pk->base, pk->meta, CAB120_STATUS, cabaddr);
    if (status == 0)
    {
        assert(pk->state == CAB120_PENDING);
        ul32 n;
        ul8 *f = read_file(packed_dir, name, &n);
        assert(f && ul_pe_parse(f, n, &pe));
        ul8 *image = calloc(1, pe.size);
        assert(image);
        assert(ul_copy46(p, space, pk->base, image, pe.headers, 0));
        for (unsigned i = 0; i < pe.count; i++)
        {
            ul_section *sec = &pe.sec[i];
            assert(ul_copy46(p, space, pk->base + sec->va, image + sec->va, sec->span, 0));
        }
        assert(RedeCabinetExpandImage(image, pe.size, pk->meta, pk->base));
        assert(ul_copy46(p, space, pk->base + pk->scratch, image + pk->scratch, pk->bytes, 1));
        assert(!ul_copy46(p, space, pk->base + pk->code, image + pk->scratch, pk->bytes, 1));
        assert(gate(cpu, g, pk->base, pk->meta, CAB120_COMMIT, cabaddr) == 1);
        commits++;
        free(image);
        free(f);
    }
    else
        assert(status == 1 && pk->state == CAB120_READY);
    assert(gate(cpu, g, pk->base, pk->meta, CAB120_COMMIT, cabaddr) == CAB120_ERROR);
    verify_code(p, space, pk, name);
    /* The original code target is present. For /noentry DLLs the wrapper returns TRUE. */
    ul_trap46 ret = {0};
    ret.eip = UL_CALL_GATE50 + 9;
    ret.eax = UL49_RETURN;
    ret.ebx = dll ? 1 : 42;
    ret.cs = 0x1b;
    assert(cpu->dispatch(g, &ret) == 1);
    *out = cpu->result;
    return 1;
}
static void init(ul_invoker50 *i, ul_loader50 *l, fat32 *f)
{
    *i = (ul_invoker50){0};
    i->service.platform = &shared.platform;
    i->service.processes = &ps;
    i->service.loader = l;
    i->service.fs = f;
    i->enter = enter;
}
static void clean(void)
{
    assert(!live);
    for (unsigned i = 1; i < NP; i++)
        assert(!used[i]);
    for (unsigned i = 0; i < UL_SHARED_LIMIT; i++)
        assert(!shared.pages[i].refs);
}
static void close_process(ul_loader50 *l, ul_process *p)
{
    ul32 pid = p->pid;
    assert(ul_loader_destroy50(l) && ul_process_exit(&ps, pid, 0) && ul_process_reap(&ps, pid));
}
int main(int argc, char **argv)
{
    assert(argc == 4);
    packed_dir = argv[1];
    plain_dir = argv[2];
    ul_platform43 raw = {0, kd, pa, pf, ph, ma, mf};
    assert(ul_shared_init50(&shared, &raw) && ul_process_init(&ps, &shared.backend));
    ul32 bn;
    ul8 *bundle = read_file(argv[3], "bundle.bin", &bn);
    assert(bundle && ul_shell_bundle54(bundle, bn));
    ul8 *cb;
    ul32 cn;
    assert(ul_shell_image54(bundle, "DBASE      /CABINET DLL", &shared.backend, &cb, &cn));
    ul32 on;
    ul8 *orig = read_file(packed_dir, "CABINET.DLL", &on);
    assert(orig && on == cn && !memcmp(cb, orig, cn));
    shared.backend.release(shared.backend.ctx, cb);
    free(orig);
    free(bundle);
    static ul_loader50 a, b, c;
    static ul_invoker50 ia, ib, ic;
    static fat32 fs;
    init(&ia, &a, &fs);
    init(&ib, &b, &fs);
    init(&ic, &c, &fs);
    ul_process *x =
        ul_spawn_source50(&a, &ps, &shared.platform, &shared, &fs, "DBASE      /SHELL32 EXE", 0,
                          "DBASE      ", ul_dll_invoke50, &ia, source, 0);
    assert(x && attaches == 2 && commits == 2 && a.root_pack120.state == CAB120_PENDING);
    ul32 addr;
    assert(ul_export_auto50(&a, 0x61000000, "TButton", 0, &addr));
    ul_module *tv = ul_module_get(&a.modules, "TVISION.DLL");
    assert(tv);
    ul32 tvcode = phys_at(x->space, tv->base + 4096);
    ul_process *y =
        ul_spawn_source50(&b, &ps, &shared.platform, &shared, &fs, "DBASE      /SHELL32 EXE",
                          0x64000000, "DBASE      ", ul_dll_invoke50, &ib, source, 0);
    assert(y && attaches == 4 && commits == 4 && phys_at(y->space, tv->base + 4096) == tvcode);
    /* The writable data of two instances is private, even with shared DLL code. */
    ul32 fn;
    ul8 *file=read_file(plain_dir,"SHELL32.EXE",&fn);
    ul_pe original;
    assert(file && ul_pe_parse(file,fn,&original));
    ul32 phdr=ul_get32(file+60), stab=phdr+24+file[phdr+20]+((ul32)file[phdr+21]<<8);
    ul32 data_rva=0;
    for(ul32 i=0;i<original.count;i++)
        if(!memcmp(file+stab+i*40,".data\0\0\0",8)) data_rva=original.sec[i].va;
    assert(data_rva && phys_at(x->space,x->base+data_rva)!=phys_at(y->space,y->base+data_rva));
    ul8 before_x, before_y, changed, after_y;
    assert(ul_copy46(&shared.platform,x->space,x->base+data_rva,&before_x,1,0));
    assert(ul_copy46(&shared.platform,y->space,y->base+data_rva,&before_y,1,0));
    changed=before_x^0xffu;
    assert(ul_copy46(&shared.platform,x->space,x->base+data_rva,&changed,1,1));
    assert(ul_copy46(&shared.platform,y->space,y->base+data_rva,&after_y,1,0) && after_y==before_y);
    assert(ul_copy46(&shared.platform,x->space,x->base+data_rva,&before_x,1,1));
    free(file);
    ul32 result, arg = 0;
    assert(ul_call_entry50(&ia, x->pid, x->entry, &arg, 1, 0, &result) && result == 42 &&
           commits == 5);
    assert(ul_call_entry50(&ia, x->pid, x->entry, &arg, 1, 0, &result) && result == 42 &&
           commits == 5);
    assert(ul_call_entry50(&ib, y->pid, y->entry, &arg, 1, 0, &result) && result == 42 &&
           commits == 6);
    close_process(&a, x);
    assert(used[tvcode / 4096]);
    close_process(&b, y);
    assert(attaches == 4 && detaches == 4 && root_calls == 3);
    clean();
    fail_cabinet = 1;
    assert(!ul_spawn_source50(&c, &ps, &shared.platform, &shared, &fs, "DBASE      /SHELL32 EXE", 0,
                              "DBASE      ", ul_dll_invoke50, &ic, source, 0));
    clean();
    fail_cabinet = 0;
    /* Force a collision with TVISION's preferred base to exercise DLL relocations. */
    x = ul_spawn_source50(&c, &ps, &shared.platform, &shared, &fs, "DBASE      /SHELL32 EXE",
                          0x61000000, "DBASE      ", ul_dll_invoke50, &ic, source, 0);
    assert(x);
    tv = ul_module_get(&c.modules, "TVISION.DLL");
    assert(tv && tv->base != 0x61000000);
    assert(ul_call_entry50(&ic, x->pid, x->entry, &arg, 1, 0, &result) && result == 42);
    close_process(&c, x);
    clean();
    /* The real packed interpreter must coexist with the shell and editor. */
    x=ul_spawn_source50(&a,&ps,&shared.platform,&shared,&fs,"DBASE      /SHELL32 EXE",0,
                        "DBASE      ",ul_dll_invoke50,&ia,source,0);
    y=ul_spawn_source50(&b,&ps,&shared.platform,&shared,&fs,"DBASE      /EDIT    EXE",0,
                        "DBASE      ",ul_dll_invoke50,&ib,source,0);
    assert(x && y);
    /* Simulate a too-small contiguous loader allocation, then retry. */
    unsigned before=live;
    max_request229=2*1024*1024u;
    assert(!ul_spawn_source50(&c,&ps,&shared.platform,&shared,&fs,"DBASE      /DBASEC  EXE",0,
                              "DBASE      ",ul_dll_invoke50,&ic,source,0));
    assert(c.spawn_error229==UL_SPAWN_MEMORY229 && live==before);
    max_request229=0xffffffffu;
    root_name="DBASEC.EXE";
    ul_process *z=ul_spawn_source50(&c,&ps,&shared.platform,&shared,&fs,"DBASE      /DBASEC  EXE",0,
                        "DBASE      ",ul_dll_invoke50,&ic,source,0);
    assert(z && c.spawn_error229==UL_SPAWN_NONE229 && z->size>2*1024*1024u);
    assert(ul_module_get(&c.modules,"WINSPOOL.DRV"));
    assert(ps.ops.map(ps.ops.ctx,z->space,UL_DBASE_STACK_BASE201,0,UL_DBASE_STACK_SIZE201,0xc0000000u));
    z->stack=UL_DBASE_STACK_TOP201;
    assert(ul_call_entry50(&ic,z->pid,z->entry,&arg,1,0,&result) && result==42);
    assert(c.root_pack120.state==CAB120_READY);
    close_process(&c,z);close_process(&b,y);close_process(&a,x);clean();
    puts("Stage229: packed DBASEC, WINSPOOL, memory-failure retry and coexistence with EDIT/SHELL OK");
    printf(
        "PE120: %u DLL attaches, %u detaches, %u commits, %u EXE calls; missing CABINET rollback OK\n",
        attaches, detaches, commits, root_calls);
    return 0;
}
