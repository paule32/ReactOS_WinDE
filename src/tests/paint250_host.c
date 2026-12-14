/* Exercise the real PAINT panel event protocol with an in-memory directory.
   File service error injection and FAT publication are in store250_host. */
#include <assert.h>
#include <stdio.h>
#define APP160_ROLE 19
#include "../userland/win32/paint247.c"
static mdi240 packet;
static int blocked;
uint32_t RedeCdNext(rede_cd56 *r)
{
    r->result = 0;
    return 0;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return 1;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return 1;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_DIR)
        return 0;
    if (r->op == R54_LIST)
    {
        rede_dirent54 *b = (rede_dirent54 *)(uintptr_t)r->buffer;
        r->result = 0;
        if (!r->offset && !*r->path)
        {
            memset(b, 0, 50 * sizeof *b);
            b[0].attr = 16;
            strcpy(b[0].name, "WORK       ");
            for (int j = 1; j < 50; j++)
                snprintf(b[j].name, 12, "ART%05dBMP", j);
            r->result = 50;
        }
        return 0;
    }
    if (r->op == R54_STORE250)
    {
        assert(!strcmp(r->path, "WORK       /NEW     PNG"));
        if (blocked)
        {
            r->result = STORE250_WRITE;
            return 1;
        }
        r->result = r->length;
        return 0;
    }
    return 1;
}
static void send250(unsigned op, unsigned a, unsigned b)
{
    panel159_wire *p = &packet.panel;
    p->op = op;
    p->a = a;
    p->b = b;
    p->version = PANEL159_ABI;
    p->kind = PAINT247;
    assert(!panel_entry159(p));
    assert(packet.count < MDI_COMMANDS && packet.used < MDI_TEXT);
    for (unsigned i = 0; i < packet.count; i++)
    {
        draw240 d = packet.items[i];
        assert(d.x >= 4 && d.y >= 23 && d.x + d.w <= W && d.y + d.h <= H);
    }
}
static void move250(int op, int x, int y, int right)
{
    send250(op, (unsigned)(uint16_t)x + ((unsigned)(uint16_t)y << 16), right ? ~0u : 100);
}
static void tap250(int x, int y)
{
    move250(MDI_DOWN, x, y, 0);
    if (packet.panel.focus)
        move250(MDI_UP, x, y, 0);
}
static void type250(const char *s)
{
    send250(MDI_KEY, 1, 0);
    while (*s)
        send250(MDI_KEY, *s++, 0);
}
int main(void)
{
    send250(0, 0, 0);
    assert(pic[0] == 0xffffffff && fg == 0xff000000 && bg == 0xffffffff);
    tap250(CX, CY);
    assert(dirty && pic[0] == fg);
    send250(MDI_KEY, 19, 0);
    assert(dialog == 3 && sf.nt == 3 && sf.nf == 49);
    tap250(CX + 1, CY + 1);
    assert(pic[iw + 1] == 0xffffffff);
    move250(MDI_MOVE, 1, 1, 0);
    assert(packet.panel.selected == 0);
    int x = sf.x, y = sf.y;
    move250(MDI_DOWN, x + 30, y + 10, 0);
    move250(MDI_MOVE, x + 50, y + 30, 0);
    assert((packet.panel.available & 65535) == (unsigned)x);
    move250(MDI_UP, x + 50, y + 30, 0);
    assert(sf.x == x + 20 && sf.y == y + 20);
    int split = sf.split, cols = sf.cols;
    x = sf.x + split;
    y = sf.y + 85;
    move250(MDI_DOWN, x, y, 0);
    move250(MDI_MOVE, x - 50, y, 0);
    move250(MDI_UP, x - 50, y, 0);
    assert(sf.split == split - 50 && sf.cols > cols);
    send250(MDI_WHEEL, ~0u, 0);
    assert(sf.top[1] == 2);
    tv_rect a = pane250(1);
    tap250(a.x + 20, a.y + 18);
    assert(equal(name, "ART00009.BMP"));
    a = input250();
    move250(MDI_DOWN, a.x + 9, a.y + 6, 1);
    assert(sf.menuOpen && sf.popup.count == 7);
    WdmRow243 row = sf.popup.rows[1];
    tap250(row.x + 9, row.y + 6);
    assert(packet.panel.automatic == 12 && !memcmp(packet.panel.lines, "ART00009.BMP", 12));
    send250(MDI_KEY, 24, 0);
    assert(!*name);
    send250(MDI_KEY, 22, 0);
    assert(equal(name, "ART00009.BMP"));
    a = btn250(2);
    move250(2, a.x + 3, a.y + 3, 0);
    move250(4, 4, 50, 0);
    move250(5, a.x + 3, a.y + 3, 0);
    assert(dialog == 3);
    send250(MDI_KEY, 0, 59);
    assert(sf.modal == TIPS250);
    send250(MDI_KEY, 27, 0);
    a = pane250(0);
    tap250(a.x + 48, a.y + 32);
    assert(sf.cur == 1 && sf.nf == 0);
    type250("new.png");
    send250(MDI_KEY, 13, 0);
    assert(job250.phase);
    blocked = 1;
    send250(MDI_WHEEL, 0, 0x53415645u);
    assert(dialog == 3 && dirty && !*path);
    blocked = 0;
    send250(MDI_KEY, 13, 0);
    send250(MDI_WHEEL, 0, 0x53415645u);
    assert(!dialog && !dirty && equal(path, "WORK       /NEW     PNG"));
    assert(packet.run.action == RUN_LINK247);
    tap250(CX + 1, CY + 1);
    assert(dirty);
    send250(MDI_KEY, 19, 0x800);
    assert(dialog == 3 && sf.cur == 1);
    send250(MDI_KEY, 27, 0);
    assert(!dialog && dirty);
    send250(MDI_KEY, 19, 0x800);
    a = btn250(1);
    tap250(a.x + 7, a.y + 6);
    assert(sf.modal == DROP250);
    send250(MDI_KEY, 13, 0);
    assert(!dirty && !dialog && pic[0] == fg && pic[iw + 1] == bg);
    send250(MDI_KEY, 19, 0x800);
    for (int w = 356; w <= 800; w += 37)
        send250(1, w, 348 + (w - 356) / 2);
    puts(
        "Stage 250: white canvas, modal Save File, drag, split, icons, clipboard, damage, failure, retry and discard OK");
    return 0;
}
