/* Exercise the complete DBIDE event loop with the Project 241 FAT fixture.
 * Inject failure of the last DBF rename, after the new DBT was verified. */
#define TEST_FILE_CAP261 262144
#define FIXTURE_ONLY243
#define REDE_TEST_MEMO270
#include "dbf242_host.c"
static const char tableName270[] = "SALES   DBF", side[] = "SALES   DBT";
static void key270(int c)
{
    send(MDI_KEY, c, 0);
}
static void save270(void)
{
    key270(19);
    complete242();
    assert(!pending270.data && !lookup("DB242   TMP"));
}
static void check270(int i, const char *s)
{
    const unsigned char *text;
    int n = memo_text270(i, &text);
    assert(n == (int)strlen(s) && !memcmp(text, s, n));
}
static void import270(const char *fileName, const char *diskName)
{
    FILE *f = fopen(fileName, "rb");
    TestFile *dst = lookup("");
    assert(f && dst);
    strcpy(dst->name, diskName);
    dst->size = fread(dst->data, 1, sizeof dst->data, f);
    assert(feof(f) && dst->size && !fclose(f));
}
static void text_table270(const char *dbfPath, const char *dbtPath)
{
    /* Start from actual text-mode designer output (no index sidecar). */
    import270(dbfPath, "TEXT    DBF");
    import270(dbtPath, "TEXT    DBT");
    assert(add_path241("TEXT    DBF", 0));
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN && table.count == 1 && table.fields[0].type == 'M');
    save_as246();
    save_to246("LARGE   DBF");
    complete242();
    assert(lookup("LARGE   DBT") && lookup("TEXT    DBT")->size == 512);
    open_viewer242();
    send(1, 748, 522);
    assert(active == VIEWER && !db242.total);
    tap242(RECORD242, 1, 0);
    memset(clipboard242, 'x', MEMO_TEXT270);
    clipboard242[MEMO_TEXT270] = 0;
    key270(22);
    key270('z');
    assert(cell.pos == MEMO_TEXT270 && length(cell.value) == MEMO_TEXT270);
    save270();
    assert(lookup("LARGE   DBT")->size == 130 * 512 && !viewer.dirty);
    key270(27);
    open_viewer242();
    send(1, 748, 522);
    check270(0, clipboard242);
    tap242(VALUE242, 0, 0);
    type242("discard");
    tap242(RECORD242, 7, 0);
    assert(viewerAsk == 1);
    tap242(VCONF242, 2, 0);
    assert(!draft270[0] && !children[VIEWER].state);
    open_viewer242();
    check270(0, clipboard242);
    key270(27);
    puts("Project 270: text designer to DBIDE, Save As, maximum length and discard OK");
}
int main(int argc, char **argv)
{
    send(0, 0, 0);
    selected = 2;
    if (argc == 3)
    {
        text_table270(argv[1], argv[2]);
        return 0;
    }
    assert(memo_bytes270(0) == 0 && memo_bytes270(504) == 512 && memo_bytes270(505) == 1024);
    assert(add_path241(tableName270, 1));
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN && table.count == 1 && typeCombo.count == 6);
    tap242(ADD, 0, 0);
    type242("notes");
    tap242(FIELD, 5, 0);
    tap242(COMBO_ITEM269, 5, 0);
    assert(!typeCombo.open && table.fields[1].type == 'M');
    type242("\t99\t2");
    assert(table.fields[1].width == 10 && !table.fields[1].dec);
    tap242(ADD, 0, 0);
    type242("info\tm");
    assert(table.fields[2].type == 'M');
    failDbf270 = 1;
    save270();
    assert(table.dirty && lookup(tableName270)->data[0] == 3 && !lookup(side));
    save270();
    TestFile *dbf = lookup(tableName270), *dbt = lookup(side);
    assert(!table.dirty && dbf->data[0] == 0x8b && dbf->data[75] == 'M' &&
           dbf->data[80] == 10 && dbf->data[81] == 0 && dbf->data[107] == 'M');
    assert(dbt && dbt->size == 512 && le242(dbt->data) == 1 &&
           !memcmp(dbt->data + 8, "SALES   ", 8) && !dbt->data[20] && dbt->data[21] == 2);
    key270(27);
    open_viewer242();
    send(1, 748, 522);
    assert(active == VIEWER && !db242.total);
    tap242(RECORD242, 1, 0);
    type242("1\t");
    char longText[1001];
    for (int i = 0; i < 1000; i++)
        longText[i] = 'a' + i % 26;
    longText[1000] = 0;
    type242(longText);
    key270(1);
    key270(24);
    assert(!cell.value[0] && packet.panel.automatic == 575);
    key270(22);
    assert(equal(cell.value, longText));
    type242("\tline1");
    send(MDI_KEY, 13, 0x081c);
    type242("line2");
    save270();
    assert(!viewer.dirty && db242.total == 1);
    check270(1, longText);
    check270(2, "line1\nline2");
    dbf = lookup(tableName270);
    dbt = lookup(side);
    assert(dbt->size == 2048 && le242(dbt->data) == 4 && le242(dbt->data + 512) == 0x8ffff &&
           le242(dbt->data + 516) == 1008 && !memcmp(dbt->data + 520, longText, 1000));
    assert(!memcmp(dbf->data + 129 + 9, "         1         3", 20));
    tap242(RECORD242, 7, 0);
    open_viewer242();
    send(1, 748, 522);
    assert(active == VIEWER);
    check270(1, longText);
    tap242(VALUE242, 1, 0);
    assert(equal(cell.value, longText));
    type242("cancel");
    key270(27);
    assert(!viewer.dirty);
    check270(1, longText);
    tap242(VALUE242, 1, 0);
    type242("second");
    dbt->data[600] ^= 1;
    save270();
    assert(viewer.dirty && lookup(side)->data[600] == dbt->data[600] &&
           lookup(tableName270)->data[147] == '1');
    dbt->data[600] ^= 1;
    failDbf270 = 1;
    save270();
    assert(viewer.dirty && lookup(side)->size == 2048 &&
           !memcmp(lookup(side)->data, db242.memo.data, 2048));
    check270(1, "second");
    save270();
    assert(!viewer.dirty && lookup(side)->size == 1536);
    check270(1, "second");
    check270(2, "line1\nline2");
    tap242(VALUE242, 2, 0);
    key270(8);
    save270();
    check270(2, "");
    assert(!memcmp(lookup(tableName270)->data + 148, "          ", 10));
    tap242(RECORD242, 1, 0);
    type242("2\tother");
    save270();
    assert(viewer.row == 1);
    tap242(RECORD242, 3, 0);
    check270(1, "second");
    tap242(RECORD242, 6, 0);
    check270(1, "other");
    save_as246();
    save_to246("COPY    DBF");
    complete242();
    assert(lookup("COPY    DBT") && !memcmp(lookup("COPY    DBT")->data + 8, "COPY    ", 8));
    assert(!memcmp(lookup("COPY    DBT")->data + 512, lookup(side)->data + 512,
                   lookup(side)->size - 512));
    tap242(RECORD242, 2, 0);
    tap242(VCONF242, 1, 0);
    complete242();
    assert(db242.live == 1 && db242.total == 2 && lookup(tableName270)->data[158] == ' ');
    check270(1, "second");
    key270(27);
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN && schema242.total == 2);
    send(MDI_KEY, 0, 0x3c);
    type242("num\r");
    save270();
    assert(!memcmp(lookup("COPY    DBF")->data + 32, "NUM", 3));
    key270(27);
    manage241(3);
    erase241 = 1;
    remove241();
    assert(!lookup("COPY    DBF") && !lookup("COPY    DBT") && lookup(side));
    catalog[2].index = position241(2, tableName270);
    dbt = lookup(side);
    strcpy(dbt->name, "OTHER   DBT");
    open_file(2);
    assert(!children[DESIGN].state && strstr(message, "DBT"));
    strcpy(dbt->name, side);
    dbt->data[21] = 0;
    open_viewer242();
    assert(!children[VIEWER].state && strstr(message, "DBT"));
    dbt->data[21] = 2;
    dbt->data[8] = 'Z';
    open_viewer242();
    assert(!children[VIEWER].state && strstr(message, "DBT"));
    dbt->data[8] = 'S';
    dbf = lookup(tableName270);
    dbf->data[147] = '9';
    open_viewer242();
    assert(!children[VIEWER].state && strstr(message, "DBT"));
    dbf->data[147] = '1';
    open_viewer242();
    assert(active == VIEWER);
    check270(1, "second");
    key270(27);
    /* A new DBF must not claim an unrelated DBT in the target directory. */
    assert(add_path241("EXTRA   DBF", 1));
    open_file(2);
    send(1, 748, 522);
    type242("\tm");
    TestFile *other = lookup("");
    strcpy(other->name, "EXTRA   DBT");
    other->size = 1;
    other->data[0] = 42;
    save270();
    assert(table.dirty && other->data[0] == 42 && lookup("EXTRA   DBF")->data[0] == 3);
    other->name[0] = 0;
    save270();
    assert(lookup("EXTRA   DBT"));
    key270('C');
    save270();
    assert(!lookup("EXTRA   DBT") && lookup("EXTRA   DBF")->data[0] == 3);
    key270(27);
    assert(add_path241("WORK       /MEMOS   DBF", 1));
    open_file(2);
    send(1, 748, 522);
    type242("\tm");
    save270();
    assert(lookup("WORK       /MEMOS   DBT") && !lookup("MEMOS   DBT"));
    key270(27);
    open_viewer242();
    assert(active == VIEWER);
    key270(27);
    manage241(3);
    remove241();
    assert(lookup("WORK       /MEMOS   DBT") && lookup("WORK       /MEMOS   DBF"));
    puts("Project 270: memo creation, DBT blocks, edit, rollback, Save As, delete, bad files OK");
    return 0;
}
