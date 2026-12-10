#include "../kernel/userland/memory_info.h"
#include "../userland/shell32/app.h"
#include "../userland/shell32/swap.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int app_entry(rede_app70 *);
static ul32 dir1[1024], dir2[1024], pt1[1024], pt2[1024];
static ul8 bitmap[8192];
static ul_processes ps;
static ul_shared50 sh;
static rede_memory info;
static void *physical(void *ctx, ul32 address)
{
    (void)ctx;
    switch (address)
    {
    case 0x200000:
        return dir1;
    case 0x201000:
        return dir2;
    case 0x202000:
        return pt1;
    case 0x203000:
        return pt2;
    default:
        return 0;
    }
}
static int fail, large;
uint32_t RedeMemoryInfo(rede_memory *r)
{
    assert(r->version == REDE_MEMORY_ABI);
    if (fail)
        return REDE54_ERR;
    *r = info;
    if (large)
    {
        r->process_count = 32;
        for (unsigned i = 0; i < 32; i++)
            r->processes[i] = (rede_mem_process){i + 1000, 65536, 48, 3};
    }
    return 0;
}
static int swap_active;
uint32_t RedeSwapCall(rede_swap *r)
{
    assert(r->version == REDE_SWAP_ABI);
    if (r->op == SWAP_ENABLE)
        swap_active = 1;
    else if (r->op == SWAP_DISABLE)
        swap_active = 0;
    else
        assert(r->op == SWAP_STATUS);
    r->active = swap_active;
    r->slots = swap_active ? 4096 : 0;
    r->page_in = 3;
    r->page_out = 7;
    return 0;
}
static void free_page(unsigned i)
{
    bitmap[i >> 3] &= (ul8) ~(1u << (i & 7));
}
static void command(rede_app70 *r, const char *arg)
{
    *r = (rede_app70){0};
    r->op = APP70_START;
    strcpy(r->input, arg);
    assert(!app_entry(r));
    assert(r->length < APP70_OUT);
    r->output[r->length] = 0;
}
int main(void)
{
    memset(bitmap, 255, sizeof bitmap);
    for (unsigned i = 100; i < 107; i++)
        free_page(i);
    for (unsigned i = 200; i < 203; i++)
        free_page(i);
    ps.slots[0] = (ul_process){.pid = 7, .space = 0x200000, .state = UL_RUNNING, .size = 16384};
    ps.slots[1] = (ul_process){.pid = 8, .space = 0x201000, .state = UL_READY, .size = 8192};
    ps.slots[2] = (ul_process){.pid = 9, .state = UL_EXITED};
    dir1[256] = 0x202000 | 7;
    dir2[256] = 0x203000 | 7;
    pt1[0] = 0x300000 | 7;
    pt1[1] = 0x310000 | 5;
    pt1[2] = 0x320000 | 1;
    pt2[0] = 0x310000 | 5;
    sh.platform.phys = physical;
    sh.pages[0] = (ul_shared_page50){0x310000, 0, 2};
    sh.pages[1] = (ul_shared_page50){0x300000, 0, 1};
    assert(ul_memory_info142(&ps, &sh, bitmap, 20, 9, &info));
    assert(!ul_memory_info142(&ps, &sh, bitmap, 20, 10, &info));
    assert(info.total_pages == 20 && info.free_pages == 10 && info.largest_run == 7 &&
           info.shared_pages == 1 && info.shared_refs == 2 && info.process_count == 2);
    assert(info.processes[0].pid == 7 && info.processes[0].mapped_pages == 2 &&
           info.processes[0].shared_pages == 1 && info.processes[1].mapped_pages == 1);
    rede_app70 r;
    command(&r, "");
    assert(r.status == APP70_DONE && strstr((char *)r.output, "Free for programs:  40") &&
           strstr((char *)r.output, "Largest free run KiB:   28"));
    command(&r, "/D");
    assert(strstr((char *)r.output, "Shared DLL physical KiB: 4"));
    command(&r, "/F");
    assert(strstr((char *)r.output, "Free pages (4 KiB):     10"));
    large = 1;
    command(&r, "/P");
    assert(r.status == APP70_RUNNING);
    unsigned steps = 0;
    char text[4096] = "";
    while (r.status == APP70_RUNNING)
    {
        r.op = APP70_STEP;
        r.length = 0;
        assert(!app_entry(&r) && r.length < APP70_OUT);
        r.output[r.length] = 0;
        strcat(text, (char *)r.output);
        steps++;
    }
    assert(r.status == APP70_DONE && steps == 4 && strstr(text, "1000") && strstr(text, "1031"));
    command(&r, "/SWAP");
    assert(swap_active && strstr((char *)r.output, "PAGEFILE.SYS active") &&
           strstr((char *)r.output, "16384"));
    command(&r, "/S");
    assert(strstr((char *)r.output, "Page-outs:          7"));
    command(&r, "/SWAPOFF");
    assert(!swap_active && strstr((char *)r.output, "PAGEFILE.SYS inactive"));
    fail = 1;
    command(&r, "");
    assert(r.status == APP70_FAILED && strstr((char *)r.output, "unavailable"));
    command(&r, "/?");
    assert(r.status == APP70_DONE);
    puts(
        "MEM: PMM bitmap consistency, largest run, private/shared mappings, process paging and error handling OK");
    return 0;
}
