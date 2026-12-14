/* Compile the same parser and renderer used by HELP.EXE, including the PNG decoder. */
#include <assert.h>
#include <stdio.h>
#include "../userland/win32/help254.c"
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return 1;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    (void)r;
    return 1;
}
static mdi240 packet;
static void check_link(const char *s)
{
    for (int i = 0; i < count254; i++)
    {
        Node254 n = nodes[i];
        if (!n.link || !equal(links254[n.link - 1], s))
            continue;
        int x = n.x + 1, y = n.y + 62 - scroll254;
        mouse254(MDI_DOWN, x, y);
        assert(heldLink);
        mouse254(MDI_UP, x, y);
        return;
    }
    assert(!"link missing");
}
static void check_base64(void)
{
    unsigned n;
    byte247 *bytes = base64Decode257(" AAEC\r\n/w==\t", &n);
    assert(bytes && n == 4 && bytes[0] == 0 && bytes[1] == 1 && bytes[2] == 2 && bytes[3] == 255);
    FREE247(bytes);
    assert(!base64Decode257("AA=A", &n));
    assert(!base64Decode257("A", &n));
    assert(!base64Decode257("AA===", &n));
    assert(!base64Decode257("AB==", &n));
    assert(!base64Decode257("!AA=", &n));
    assert(!inflateText257("AAAA"));
}
int main(int argc, char **argv)
{
    check_base64();
    assert(argc == 2);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    unsigned char *b = malloc(FILE_MAX247);
    unsigned size = fread(b, 1, FILE_MAX247, f);
    fclose(f);
    assert(parse254(&book, b, size));
    nodes = malloc(MAX_NODES254 * sizeof *nodes);
    assert(nodes);
    int index = find254(&book, "index");
    assert(index >= 0);
    setPage254(index, 0);
    assert(docHeight > viewHeight254() && linkN >= 5 && anchorN > 0);
    render254(&packet);
    assert(packet.count == 1 && packet.items[0].style == 3);
    check_link("#keys");
    assert(scroll254 > 0);
    action254(0);
    assert(!scroll254);
    check_link("/foo/bar.html");
    assert(page254 == find254(&book, "/foo/bar.html"));
    assert(imageN == 1 && images254[0].pixels && images254[0].w == 32);
    render254(&packet);
    int flags = 0, heads = 0, div = 0, cell100 = 0;
    for (int i = 0; i < count254; i++)
    {
        Node254 d = nodes[i];
        flags |= d.flags;
        heads |= 1 << d.face;
        if (d.kind == FILL254 && d.color == 0xffff00)
            div++;
        if (d.kind == FRAME254 && d.w == 100 && d.ch == 2)
            cell100++;
    }
    assert((flags & 15) == 15 && (heads & 31) == 31 && div && cell100);
    action254(0);
    assert(page254 == index);
    follow254("/missing");
    assert(notice254 && page254 == index);
    if (book.compressed)
    {
        char *page = (char *)topic254(index);
        assert(prefix257(page, "Z1:"));
        assert(!prefix257(topic254(find254(&book, "/img/bild.png")), "Z1:"));
        /* Flip a Base64 digit in the Adler-32 trailer, keeping padding valid. */
        char *digit = page + length(page) - 4;
        char saved = *digit;
        *digit = saved == 'A' ? 'B' : 'A';
        setPage254(index, 0);
        assert(!count254 && notice254 && equal(notice254, "Invalid compressed help text"));
        *digit = saved;
        setPage254(index, 0);
        assert(count254 && !notice254);
    }
    assert(!parse254(&book, b, 27));
    memset(b + 12, 255, 4);
    assert(!parse254(&book, b, size));
    packet.panel.version = PANEL159_ABI;
    packet.panel.kind = HELP254;
    packet.panel.op = MDI_DOWN;
    packet.panel.a = ~0u;
    assert(!panel_entry159(&packet.panel) && packet.panel.mode == 1);
    free(b);
    free(nodes);
    puts("HTML, link targets, anchors, MO bounds, images and styles OK");
    return 0;
}
