/* Exercise the native PE32 tree and renderer directly with a real MO. */
#define main original254
#include "help254_host.c"
#undef main

static void click258(int x, int y)
{
    mouse254(MDI_DOWN, x, y);
    mouse254(MDI_UP, x, y);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    unsigned char *b = malloc(FILE_MAX247);
    unsigned size = fread(b, 1, FILE_MAX247, f);
    fclose(f);
    assert(parse254(&book, b, size));
    nodes = malloc(MAX_NODES254 * sizeof *nodes);
    assert(nodes);
    page254 = home258(&book);
    assert(page254 >= 0);
    assert(buildTree258());
    setPage254(page254, 0);
    render254(&packet);
    assert(pane258 > 0 && selected258 >= 0 && topics258[selected258].page == page254);
    assert(target258("index", 0) == page254);
    if (named258(&book, "index.toc", 0) >= 0)
    {
        assert(topicsN258 == 11 && rowsN258 == 11);
        assert(topics258[5].depth == 3 && topics258[5].parent == 4);
        int x = indent258(2) + 4, y = TREE_Y258 + 2 * ROW258 + 9;
        click258(x, y);
        assert(rowsN258 == 8 && !topics258[2].open && topics258[4].open);
        click258(30, 70);
        for (const char *q = "sUBsecTionb31"; *q; ++q)
            key254(*q, 0);
        assert(rowsN258 == 4 && rows258[3] == 5);
        key254(13, 0);
        assert(page254 == find254(&book, "<subsectionb31>{Sub-Sektion B3 1}"));
        assert(imageN == 1 && images254[0].w == 32);
        key254(27, 0);
        assert(!topics258[2].open && rowsN258 == 8);
        action254(0);
        assert(selected258 == 0);
        click258(x, y);
        click258(118, TREE_Y258 + 5 * ROW258 + 8);
        assert(selected258 == 5 && equal(title258(id254(page254)), "Sub-Sektion B3 1"));
        int old = pane258;
        mouse254(MDI_DOWN, old + 1, 200);
        mouse254(MDI_MOVE, old + 31, 200);
        mouse254(MDI_UP, old + 31, 200);
        assert(pane258 == old + 30 && !splitDrag258);
        render254(&packet);
        check_link("abschnittb3");
        assert(selected258 == 4);
        action254(1);
        assert(selected258 == 0);
        check_link("/foo/bar.html");
        assert(selected258 == 10 && imageN == 1 && images254[0].pixels);
        render254(&packet);
    }
    else
        assert(rowsN258 > 0);
    setPage254(-1, 0);
    clearTree258();
    free(nodes);
    free(b);
    puts("Host C: tree, filter, selection, link, history, image and splitter OK");
    return 0;
}
