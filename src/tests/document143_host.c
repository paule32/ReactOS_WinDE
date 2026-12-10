#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static int deny_alloc;
static void *allocate143(size_t n)
{
    return deny_alloc ? 0 : malloc(n);
}
#define TEXT143_ALLOC(n) allocate143(n)
#define TEXT143_FREE(p) free(p)
#include "../userland/edit/document.h"
static void validate(text143 *t, const unsigned char *ref, int n)
{
    assert(t->len == n);
    for (int i = 0; i < n; i++)
        assert(text_at143(t, i) == ref[i]);
    int p = 0, rows = 0, width = 0, block = 0;
    while (p <= n)
    {
        int w, b = block;
        assert(rows < t->rows);
        assert(t->lines[rows].start == p && t->lines[rows].block == b);
        int next = text_scan_line143(t, p, &block, &w, 0);
        assert(w == t->lines[rows].width);
        if (w > width)
            width = w;
        rows++;
        p = next;
    }
    assert(rows == t->rows && width == t->width);
}
int main(void)
{
    text143 t = {0};
    int n = 2 * 1024 * 1024 + 57;
    unsigned char *ref = malloc(n + 4096);
    assert(ref);
    for (int i = 0; i < n; i++)
        ref[i] = (i % 71 == 70 ? '\n' : 'a');
    assert(text_reserve143(&t, n));
    memcpy(t.data, ref, n);
    t.len = t.gap = n;
    text_index143(&t, 0, 0, 0, 0);
    validate(&t, ref, n);
    assert(t.rows > 29000);
    assert(text_row143(&t, 1024 * 1024) > 14000);
    const unsigned char b[] = "CLASS\r\n/* open\nFUNCTION */\nRETURN";
    int a = 65534, removed = 23, added = sizeof b - 1;
    assert(text_replace143(&t, a, a + removed, b, added, a, a + removed, 0));
    memmove(ref + a + added, ref + a + removed, n - a - removed);
    memcpy(ref + a, b, added);
    n += added - removed;
    validate(&t, ref, n);
    int pos, anchor;
    assert(text_undo143(&t, 0, &pos, &anchor, 0) == 1 && pos == a && anchor == a + removed &&
           t.revision == 0);
    assert(t.len == n - added + removed);
    assert(text_undo143(&t, 1, &pos, &anchor, 0) == 1 && pos == a + added);
    validate(&t, ref, n);
    assert(text_undo143(&t, 0, &pos, &anchor, 0) == 1);
    assert(text_replace143(&t, 0, 0, (const unsigned char *)"X", 1, 0, 0, 0));
    assert(t.cursor == t.history_len && text_undo143(&t, 1, &pos, &anchor, 0) == 0);
    text_dispose143(&t);
    assert(!t.data && !t.lines && !t.history);
    /* Compare incremental index to a complete rebuild across randomized edits. */
    srand(143);
    n = 0;
    text_index143(&t, 0, 0, 0, 0);
    for (int i = 0; i < 1000; i++)
    {
        int a = n ? rand() % (n + 1) : 0, del = n - a ? rand() % ((n - a < 6 ? n - a : 6) + 1) : 0;
        int add = rand() % 8;
        unsigned char v[8];
        const char *alphabet = "a\r\n/*&'\"CLASS ";
        for (int j = 0; j < add; j++)
            v[j] = alphabet[rand() % strlen(alphabet)];
        assert(text_replace143(&t, a, a + del, v, add, a, a + del, 0));
        memmove(ref + a + add, ref + a + del, n - a - del);
        memcpy(ref + a, v, add);
        n += add - del;
        validate(&t, ref, n);
    }
    uint64_t rev = t.revision;
    int old = t.len;
    deny_alloc = 1;
    assert(!text_replace143(&t, 0, 0, ref, 1024 * 1024, 0, 0, 0));
    assert(t.len == old && t.revision == rev);
    deny_alloc = 0;
    text_dispose143(&t);
    free(ref);
    puts(
        "Stage143: 2 MiB+ gap buffer, incremental line/lexer index, randomized edits, undo/redo, branching history, OOM preservation OK");
    return 0;
}
