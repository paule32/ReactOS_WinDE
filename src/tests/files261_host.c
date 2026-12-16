/* Compile the same four entry variants as the seven standalone PE images. */
#define main older241
#include "project241_host.c"
#undef main
#include "../userland/shell32/app.h"
#include "../userland/shell32/heap.h"

static unsigned char transfer[65536];
void *GetProcessHeap(void)
{
    return transfer;
}
void *HeapAlloc(void *heap, uint32_t flags, uint32_t n)
{
    assert(heap == transfer && !flags);
    return n <= sizeof transfer ? transfer : 0;
}
int HeapFree(void *heap, uint32_t flags, void *p)
{
    assert(heap == transfer && !flags && p == transfer);
    return 1;
}
int md261(rede_app70 *);
int cp261(rede_app70 *);
int mv261(rede_app70 *);
int rm261(rede_app70 *);

static unsigned run261(int (*app)(rede_app70 *), const char *src, const char *dst)
{
    static rede_app70 req;
    req = (rede_app70){.version = REDE_APP70_ABI, .op = APP70_START};
    strcpy(req.input, src);
    if (dst)
        strcpy(req.input + strlen(src) + 1, dst);
    assert(!app(&req) && req.length);
    return req.status;
}
static void execute261(void)
{
    const char *a = "C:DEMO    PRG", *b = "C:COPY    PRG", *folder = "C:TEST       ";
    const char *moved = "TEST       /COPY    PRG";
    assert(publish241(a + 2, code, sizeof code - 1, 0, -1));
    assert(run261(md261, folder, NULL) == APP70_DONE && lookup(folder + 2)->dir);
    assert(run261(cp261, a, b) == APP70_DONE);
    assert(run261(cp261, a, b) == APP70_FAILED);
    assert(!memcmp(lookup(b + 2)->data, code, sizeof code - 1));
    assert(run261(mv261, b, a) == APP70_FAILED && lookup(a + 2) && lookup(b + 2));
    diskFull = 1;
    assert(run261(mv261, b, folder) == APP70_FAILED && lookup(b + 2) && !lookup(moved));
    diskFull = 0;
    assert(run261(mv261, b, folder) == APP70_DONE && lookup(moved) && !lookup(b + 2));
    assert(!memcmp(lookup(moved)->data, code, sizeof code - 1));
    assert(run261(mv261, a, b) == APP70_DONE && !lookup(a + 2) && lookup(b + 2));
    assert(run261(rm261, b, NULL) == APP70_DONE && !lookup(b + 2));
    assert(run261(rm261, "D:/TEST.PRG", NULL) == APP70_FAILED);
    assert(run261(mv261, "D:/TEST.PRG", a) == APP70_FAILED);
    assert(run261(rm261, "C:", NULL) == APP70_FAILED);
    puts("File PE entry points: create, copy, conflict, failed write, move and delete OK");
}
/* The guest passes stack addresses through uint32_t. Run on a low address
   stack so R54_RENAME117 uses exactly the same ABI on an x86-64 host. */
#include <ucontext.h>
int main(void)
{
    static unsigned char lowStack[256 * 1024];
    ucontext_t caller, guest;
    assert(!getcontext(&guest));
    guest.uc_stack.ss_sp = lowStack;
    guest.uc_stack.ss_size = sizeof lowStack;
    guest.uc_link = &caller;
    makecontext(&guest, execute261, 0);
    assert(!swapcontext(&caller, &guest));
    return 0;
}
