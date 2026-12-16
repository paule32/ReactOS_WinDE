/* DBIDE panel ABI + in-memory FAT. The Python test independently decodes
 * the emitted trees from the files exported by this executable. */
#define TEST_FILE_CAP261 524288
#define REDE_TEST_MEMO270
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static const char file271[] = "ITEMS   DBF";
static const char *const paths271[] = {"ITEMS   DBF", "ITEMS   DBT", "ITEMS   MDX", "ITEMS   NDX"};
static void apply271(void)
{
    send(MDI_KEY, 19, 0);
    complete242();
    assert(!lookup("DB242   TMP"));
    for (int i = 0; i < 3; i++)
    {
        char path[PATH241];
        sibling271(path, file271, work271[i]);
        assert(!lookup(path));
        sibling271(path, file271, backup271[i]);
        assert(!lookup(path));
    }
}
static void add271(const char *v)
{
    tap242(RECORD242, 1, 0);
    type242(v);
    apply271();
    assert(!viewer.dirty);
}
static void open271(void)
{
    open_viewer242();
    send(1, 748, 522);
    assert(active == VIEWER);
}
static void memo271(const char *value)
{
    const unsigned char *text;
    int n = memo_text270(2, &text);
    assert(n == (int)strlen(value) && !memcmp(text, value, n));
}
static void export271(void)
{
    for (int i = 0; i < 4; i++)
    {
        TestFile *f = lookup(paths271[i]);
        char path[13];
        short241(path, paths271[i]);
        FILE *outFile = fopen(path, "wb");
        assert(f && outFile && fwrite(f->data, 1, f->size, outFile) == f->size);
        assert(fclose(outFile) == 0);
    }
}
static void close271(void)
{
    send(MDI_KEY, 27, 0);
    assert(!viewerAsk && !pending_close);
}
static void key_tests271(void)
{
    const char *numbers[] = {"-99999999999999999", "-999999999", "-10.00", "-3.14159", "-.8", "0", "0.000000000000001",
                             "0.005", "0.1", "1.5", "1919.30", "123456789", "12345678901234567890"};
    for (int mdx = 0; mdx <= 1; mdx++)
    {
        unsigned char prev[12] = {0};
        for (unsigned j = 0; j < sizeof numbers / sizeof *numbers; j++)
        {
            unsigned char key[12] = {0};
            Key271 k = {.numeric = 1, .mdx = mdx, .width = strlen(numbers[j])};
            assert(numeric_key271(&k, (const unsigned char *)numbers[j], key));
            if (!mdx)
            {
                double d = strtod(numbers[j], 0);
                assert(!memcmp(&d, key, sizeof d));
            }
            if (j)
                assert(key_cmp271(&k, prev, key) < 0);
            memcpy(prev, key, sizeof prev);
        }
    }
    const unsigned char dates[] = " 20260201 20251231 20260101";
    const unsigned char flags[] = " Y F T";
    for (int logical = 0; logical < 2; logical++)
    {
        int n = logical ? 1 : 8;
        Layout271 l = {.dbf = logical ? flags : dates, .rows = 3, .stride = n + 1};
        Key271 k = {.type = logical ? 'L' : 'D', .offset = 1, .len = n};
        unsigned char keys[24];
        int rows[3], temp[3];
        assert(sorted_keys271(&l, &k, keys, rows, temp));
        assert(rows[0] == 1 && rows[1] == (logical ? 0 : 2) && rows[2] == (logical ? 2 : 0));
    }
}
int main(void)
{
    key_tests271();
    send(0, 0, 0);
    selected = 2;
    assert(add_path241(file271, 1));
    open_file(2);
    send(1, 748, 522);
    tap242(FIELD_INDEX271, 0, 0);
    send(MDI_KEY, 0, 0x41);
    assert(table.indexes[0] == 3);
    tap242(ADD, 0, 0);
    type242("title");
    send(MDI_KEY, 0, 0x40);
    tap242(ADD, 0, 0);
    type242("notes\tm");
    tap242(FIELD_INDEX271, 4, 0);
    assert(!table.indexes[2] && table.indexes[1] == 1);
    apply271();
    assert(!table.dirty && schema242.bytes[28] && schema242.bytes[63] && schema242.bytes[95]);
    assert(lookup(paths271[2])->data[28] == 2 && lookup(paths271[3])->size == 1024);
    open271();
    add271("10\tAAA\tfirst");
    add271("-2\tZZZ\tsecond");
    add271("5\tBBB\tthird");
    tap242(RECORD242, 3, 0);
    assert(viewer.order == 1 && viewer.row == 1);
    memo271("second");
    tap242(ORDER271, 0, 0);
    assert(viewer.order == 2 && !viewer.row);
    tap242(RECORD242, 5, 0);
    assert(viewer.row == 2);
    send(MDI_KEY, 0, 0x40);
    assert(viewer.order == 3 && viewer.row == 1);
    send(MDI_KEY, 0, 0x40);
    assert(!viewer.order && !viewer.row);
    /* Change both key columns and the memo, then fail the last rename. */
    unsigned hashes[4];
    for (int i = 0; i < 4; i++)
    {
        TestFile *f = lookup(paths271[i]);
        hashes[i] = digest241(f->data, f->size);
    }
    tap242(VALUE242, 0, 0);
    type242("-13\tXYZ\treplaced");
    failDbf270 = 1;
    apply271();
    assert(viewer.dirty);
    for (int i = 0; i < 4; i++)
    {
        TestFile *f = lookup(paths271[i]);
        assert(hashes[i] == digest241(f->data, f->size));
    }
    lookup(paths271[2])->data[4096] ^= 1;
    apply271();
    assert(viewer.dirty && digest241(lookup(paths271[1])->data, 2048) == hashes[1]);
    lookup(paths271[2])->data[4096] ^= 1;
    apply271();
    assert(!viewer.dirty && lookup(paths271[1])->size == 2048);
    memo271("replaced");
    tap242(RECORD242, 2, 0);
    tap242(VCONF242, 1, 0);
    complete242();
    assert(db242.total == 3 && db242.live == 2 && db242.memo.size == 1536);
    assert(!memcmp(db242.bytes + db242.hdr + db242.offset[2], "          ", 10));
    assert(!memcmp(viewer.data + db242.offset[2], "         1", 10));
    memo271("second");
    close271();
    open271();
    memo271("second");
    /* Make a shared reference and leave the old tail unreachable. */
    close271();
    TestFile *f = lookup(file271);
    int off = db242.hdr + 2 * db242.stride + db242.offset[2];
    f->data[off + 9] = '1';
    open_file(2);
    send(1, 748, 522);
    apply271();
    assert(schema242.memo.size == 1024);
    open271();
    memo271("second");
    tap242(RECORD242, 5, 0);
    memo271("second");
    tap242(VALUE242, 2, 0);
    type242("changed");
    apply271();
    assert(db242.memo.size == 1536);
    tap242(RECORD242, 3, 0);
    memo271("second");
    /* Grow a multi-level tree in a single batch to exercise page splits. */
    int countRows = 1250;
    int bytes = db242.hdr + db242.stride * countRows + 1;
    assert(bytes < DATA_MAX242);
    memcpy(staged242, db242.bytes, db242.size);
    for (int i = 3; i < countRows; i++)
    {
        unsigned char *r = staged242 + db242.hdr + i * db242.stride;
        memset(r, ' ', db242.stride);
        char tmp[64];
        snprintf(tmp, sizeof tmp, "%8d", (i * 43) % 317 - 163);
        memcpy(r + 1, tmp, 8);
        snprintf(tmp, sizeof tmp, "TITLE%04d", (i * 79) % 201);
        memcpy(r + 9, tmp, 9);
    }
    staged242[bytes - 1] = 26;
    put32_270(staged242 + 4, countRows);
    assert(schedule242(WRITE_RECORD242, bytes));
    complete242();
    assert(db242.total == countRows);
    close271();
    open271();
    assert(viewer.order == 1 && viewer.ordinal == 1);
    export271();
    save_as246();
    save_to246("COPY    DBF");
    complete242();
    assert(lookup("COPY    MDX") && lookup("COPY    NDX") && lookup("COPY    DBT"));
    close271();
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN && table.indexes[0] == 3);
    tap242(FIELD_INDEX271, 0, 0);
    tap242(FIELD_INDEX271, 1, 0);
    tap242(FIELD_INDEX271, 2, 0);
    apply271();
    assert(!lookup("COPY    MDX") && !lookup("COPY    NDX") && !lookup("COPY    DBF")->data[28]);
    /* Switch to a standalone text NDX. It must open without any MDX flag. */
    tap242(FIELD_INDEX271, 3, 0);
    apply271();
    assert(!lookup("COPY    DBF")->data[28] && !lookup("COPY    MDX"));
    open271();
    assert(viewer.order == 1 && db242.ix[1].size && !db242.ix[0].size);
    memo271("changed");
    close271();
    catalog[2].index = position241(2, file271);
    TestFile *backup = lookup("");
    strcpy(backup->name, "ITEMS   MX0");
    open_viewer242();
    assert(!children[VIEWER].state && strstr(message, "Recovery"));
    assert(lookup("ITEMS   MX0") == backup);
    backup->name[0] = 0;
    TestFile *ndx = lookup(paths271[3]);
    ndx->data[512] ^= 1;
    open_viewer242();
    assert(!children[VIEWER].state && strstr(message, "NDX"));
    ndx->data[512] ^= 1;
    manage241(3);
    erase241 = 1;
    remove241();
    for (int i = 0; i < 4; i++)
        assert(!lookup(paths271[i]));
    assert(lookup("COPY    DBF") && lookup("COPY    DBT"));
    puts("Project 271: multi-level MDX/NDX, memo remapping, rollback, Save As and deletion OK");
    return 0;
}
