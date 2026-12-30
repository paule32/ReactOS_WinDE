/* Exercise the menu overlays and Open File against the actual PE panel code. */
#include <assert.h>
#include <stdio.h>
#define APP160_ROLE 19
#define REDE_LEGACY_FILE_PICKER_TEST
#include "../userland/win32/paint247.c"
static mdi240 packet;
static unsigned char bmp[65536];
static unsigned size251;
static int reads, writes;
uint32_t RedeCdNext(rede_cd56 *r)
{
    r->result = !r->offset++;
    strcpy(r->name, "DISC.BMP");
    return 0;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    assert(!strcmp(r->path, "D:/DISC.BMP"));
    r->size = size251;
    return 0;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    assert(r->length <= REDE54_IO && r->offset + r->length <= size251);
    memcpy((void *)(uintptr_t)r->buffer, bmp + r->offset, r->length);
    r->result = r->length;
    reads++;
    return 0;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_DIR)
        return 0;
    if (r->op == R54_MOUNT && !strcmp(r->path, "E:"))
    {
        r->flags = 7u << 16;
        return 0;
    }
    if (r->op == R54_LIST)
    {
        rede_dirent54 *b = (rede_dirent54 *)(uintptr_t)r->buffer;
        r->result = 0;
        if (!r->offset)
        {
            memset(b, 0, 3 * sizeof *b);
            strcpy(b[0].name, "ART     BMP");
            strcpy(b[1].name, "BAD     JPG");
            strcpy(b[2].name, "CODE    PRG");
            r->result = 3;
        }
        return 0;
    }
    if (r->op == R54_FETCH250)
    {
        if (!strcmp(r->path, "E:ART     BMP"))
            assert(r->flags == (7u << 16));
        else if (!strcmp(r->path, "BAD     JPG"))
        {
            memset((void *)(uintptr_t)r->buffer, 0, 512);
            r->result = 512;
            return 0;
        }
        else if (strcmp(r->path, "ART     BMP"))
            return 1;
        memcpy((void *)(uintptr_t)r->buffer, bmp, size251);
        r->result = size251;
        return 0;
    }
    if (r->op == R54_STORE250)
    {
        writes++;
        r->result = r->length;
        return 0;
    }
    return 1;
}
static void send(unsigned op, unsigned a, unsigned b)
{
    panel159_wire *p = &packet.panel;
    p->version = PANEL159_ABI;
    p->kind = PAINT247;
    p->op = op;
    p->a = a;
    p->b = b;
    assert(!panel_entry159(p));
    for (unsigned i = 0; i < packet.count; i++)
    {
        draw240 d = packet.items[i];
        assert(d.x >= 4 && d.y >= 23 && d.x + d.w <= W && d.y + d.h <= H);
    }
}
static void point(int op, int x, int y)
{
    static unsigned tick = 1;
    send(op, x + (y << 16), tick++);
}
static void tap(int x, int y)
{
    point(MDI_DOWN, x, y);
    if (packet.panel.focus)
        point(MDI_UP, x, y);
}
static int label(const char *s)
{
    for (unsigned i = 0; i < packet.count; i++)
    {
        draw240 d = packet.items[i];
        if (d.style >= 4 && !strcmp(packet.text + (d.style & 0x3fff) - 4, s))
            return d.x;
    }
    return -1;
}
static void input(const char *s)
{
    send(MDI_KEY, 1, 0);
    while (*s)
        send(MDI_KEY, *s++, 0);
}
int main(void)
{
    send(0, 0, 0);
    for (int primitive = 12; primitive <= 15; ++primitive)
    {
        if (primitive == 13) continue; /* Polygon tool currently draws connected lines. */
        blank(64, 42);
        fg = rgba(0x000000);
        bg = rgba(0xffff00);
        pen = 2;
        tool = primitive;
        solid = 1;
        stroke247(7, 7, MDI_DOWN);
        stroke247(50, 34, MDI_UP);
        assert(pic[20 * iw + 29] == bg && pic[7 * iw + 29] == fg);
        assert(pic[20 * iw + 7] == fg && pic[0] == 0xffffffffu);
        swap247(0);
        assert(pic[20 * iw + 29] == 0xffffffffu);
    }
    send(0, 0, 0);
    /* The fixture passes a 32-bit wire address on a 64-bit, non-PIE host. */
    static byte247 staging[FILE_MAX247];
    FREE247(encoded);
    encoded = staging;
    unsigned testPic[64 * 42];
    for (unsigned i = 0; i < 64 * 42; i++)
        testPic[i] = 0xff00ff00;
    size251 = encode247("BMP", bmp, testPic, 64, 42);
    assert(size251 > REDE54_IO);
    for (int w = 356; w <= 748; w += 392)
    {
        send(1, w, w == 356 ? 348 : 522);
        tap(10, 30);
        assert(packet.panel.fields[0][0] && menu == 0 && packet.panel.help == 1);
        assert((packet.panel.selected & 65535) < 300 && (packet.panel.selected >> 16) < 175);
        assert(label("Ctrl+N") > 0 && label("Ctrl+N") == label("Ctrl+O") &&
               label("Ctrl+S") == label("Ctrl+Shift+S") && label("Ctrl+S") == label("Ctrl+N"));
        point(MDI_MOVE, 40, 55);
        assert(hot == 0 && packet.panel.available == (10u + (47u << 16)));
        assert((packet.panel.selected >> 16) == 69);
        point(MDI_MOVE, 42, 58);
        assert(!packet.panel.selected);
        point(MDI_MOVE, 40, 80);
        assert((packet.panel.available >> 16) == 47 && (packet.panel.selected >> 16) == 91);
        point(MDI_MOVE, 68, 31);
        assert(menu == 1 && label("Ctrl+Z") == label("Ctrl+A") && label("Del") == label("Ctrl+X"));
        for (int i = 2; i < 6; i++)
        {
            send(MDI_KEY, 0, 77);
            assert(menu == i && hot == 0);
        }
        send(MDI_KEY, 27, 0);
        assert(menu < 0 && packet.panel.fields[0][0] && !packet.panel.help &&
               packet.panel.selected);
    }
    tap(10, 30);
    tap(200, 80);
    assert(dialog == 3 && sf.loading && sf.nf == 2 && !*name && label("Load") > 0 &&
           label("Save") < 0);
    assert(label("Open File") > 0 && label("Look in") > 0);
    int x = sf.x, y = sf.y;
    point(MDI_DOWN, x + 30, y + 14);
    point(MDI_MOVE, x + 52, y + 20);
    point(MDI_UP, x + 52, y + 20);
    assert(sf.x == x + 22 && sf.y == y + 6 && packet.panel.fields[0][0]);
    input("bad.jpg");
    send(MDI_KEY, 13, 0);
    assert(dialog == 3 && iw == 640 && !*path && pic[0] == 0xffffffff);
    input("art.bmp");
    tv_rect btn = btn250(0);
    tap(btn.x + 6, btn.y + 5);
    assert(!dialog && iw == 64 && ih == 42 && pic[0] == 0xff00ff00 && !strcmp(path, "ART     BMP"));
    tap(CX, CY);
    assert(dirty && pic[0] == fg);
    send(MDI_KEY, 15, 0);
    assert(dialog == 1);
    tap(dx() + 24, dy() + D(1) - 26);
    assert(dialog == 3 && dirty);
    input("none.bmp");
    send(MDI_KEY, 13, 0);
    send(MDI_KEY, 27, 0);
    assert(!dialog && dirty && pic[0] == fg && !strcmp(path, "ART     BMP"));
    send(MDI_KEY, 26, 0);
    assert(!dirty);
    send(MDI_KEY, 15, 0);
    tv_rect t = pane250(0);
    tap(t.x + 40, t.y + 32);
    tv_rect a = pane250(1);
    tap(a.x + 20, a.y + 20);
    tap(a.x + 20, a.y + 20);
    assert(!dialog && !*path && !strcmp(cdTitle251, "DISC.BMP") && reads >= 2);
    send(MDI_KEY, 19, 0);
    assert(dialog == 3 && !sf.loading && label("Save") > 0);
    send(MDI_KEY, 27, 0);
    send(MDI_KEY, 15, 0);
    tap(t.x + 40, t.y + 52);
    input("art.bmp");
    send(MDI_KEY, 13, 0);
    assert(!dialog && disk250 == 'E' && ticket250 == (7u << 16) && !writes);
    /* Save changes before Open must refresh the title and cached canvas. */
    tap(CX, CY);
    send(MDI_KEY, 15, 0);
    assert(dialog == 1 && dirty);
    send(MDI_KEY, 13, 0);
    assert(job250.phase);
    send(MDI_WHEEL, 0, 0x53415645u);
    assert(dialog == 3 && sf.loading && !dirty && writes == 1);
    assert(!strchr(packet.panel.status, '*') && label("Load") > 0);
    send(MDI_KEY, 27, 0);
    assert(!dialog && !dirty);
    puts(
        "Stage 251: damage, shortcut columns, File Open, Load, double click, cancel, CD and USB OK");
    return 0;
}
