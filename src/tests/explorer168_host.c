#include <assert.h>
#include <string.h>
#include <stdlib.h>
#define APP160_ROLE 6
#include "../userland/win32/apps160.c"
static explorer168_wire v;
static unsigned calls;
void *GetProcessHeap(void)
{
    return 0;
}
void *HeapAlloc(void *h, uint32_t f, uint32_t n)
{
    (void)h;
    (void)f;
    return malloc(n);
}
void *HeapReAlloc(void *h, uint32_t f, void *p, uint32_t n)
{
    (void)h;
    (void)f;
    return realloc(p, n);
}
int HeapFree(void *h, uint32_t f, void *p)
{
    (void)h;
    (void)f;
    free(p);
    return 1;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_MOUNT)
        return 0;
    if (r->op != R54_LIST)
        return REDE54_ERR;
    calls++;
    rede_dirent54 *e = (void *)(uintptr_t)r->buffer;
    r->result = 0;
    if (!r->path[0])
    {
        if (r->offset >= 40)
            return 0;
        unsigned n = 40 - r->offset;
        if (n > r->length)
            n = r->length;
        for (unsigned i = 0; i < n; i++)
        {
            memset(e + i, 0, sizeof *e);
            memcpy(e[i].name, "FILE0000TXT", 11);
            unsigned j = i + r->offset;
            e[i].name[6] = '0' + j / 10;
            e[i].name[7] = '0' + j % 10;
            if (j == 0)
            {
                memcpy(e[i].name, "SYSTEM     ", 11);
                e[i].attr = 16;
            }
        }
        r->result = n;
    }
    return 0;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    r->result = 0;
    if (!strcmp(r->path, "D:/") && !r->offset)
    {
        strcpy(r->name, "WIN32");
        r->attr = 16;
        r->result = 1;
        r->offset = 1;
    }
    else if (!strcmp(r->path, "D:/WIN32") && !r->offset)
    {
        strcpy(r->name, "a long example file name.txt");
        r->attr = 0;
        r->result = 1;
        r->offset = 1;
    }
    return 0;
}
uint32_t RedeCdStat(rede_cd56 *r){(void)r;return REDE54_ERR;}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
static void req(unsigned op, unsigned a, unsigned b)
{
    v.panel.version = PANEL159_ABI;
    v.panel.kind = 6;
    v.panel.op = op;
    v.panel.a = a;
    v.panel.b = b;
    assert(!panel_entry159(&v.panel));
}
int main(void)
{
    req(0, 0, 0);
    assert(v.total[0] == 5 && v.total[1] == 40 && v.selected[0] == 2);
    assert(!strcmp(v.pane[0][0].label, "Desktop"));
    assert(!strcmp(v.pane[1][0].label, "SYSTEM"));
    assert(v.pane[1][0].attr & 16);
    assert(calls == 3);
    req(1, 580, 400);
    assert(v.rows == 15);
    unsigned old = calls;
    req(2, 302, 100);
    assert(v.top[1] == 25);
    req(2, 306, (unsigned)-3);
    assert(v.top[1] == 22);
    assert(calls == old);
    req(2, 300, 400);
    assert(v.split == 400);
    req(2, 300, 0);
    assert(v.split == 80);
    req(2, 302, 0);
    /* Select CD-ROM, then double click WIN32 in right pane; the tree expands. */
    req(2, 204, 100);
    assert(v.selected[0] == 4 && v.total[1] == 40 && calls == old);
    req(2, 204, 110);
    assert(v.selected[0] == 4 && v.total[1] == 1);
    req(2, 240, 200);
    req(2, 240, 220);
    assert(v.total[0] == 6 && v.selected[0] == 5 && v.total[1] == 1);
    assert(!strcmp(v.pane[1][0].label, "a long example file name.txt"));
    req(2, 300, 480);
    req(2, 304, 100);
    assert(v.left[1] > 0 && v.left[1] == v.max_left[1]);
    req(2, 204, 300);
    req(2, 204, 310);
    assert(v.total[0] == 5);
    free(ex_tree168);
    free(ex_files168);
    return 0;
}
