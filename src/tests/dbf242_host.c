/* Reuse the FAT fixture, including its non-PIE static 32-bit I/O buffers. */
#define main project241_fixture
#include "project241_host.c"
#undef main
static int tick242 = 100;
static void at242(unsigned op, int x, int y)
{
    send(op, (unsigned)x + ((unsigned)y << 16), tick242 += 3);
}
static Hit find242(int action, int arg)
{
    for (int i = nhits - 1; i >= 0; i--)
        if (hits[i].action == action && hits[i].arg == arg)
            return hits[i];
    fprintf(stderr, "Missing action %d arg %d, active %d, message %s\n", action, arg, active,
            message);
    assert(0);
}
static void tap242(int action, int arg, int cancel)
{
    Hit h = find242(action, arg);
    int x = h.area.x + 5, y = h.area.y + 5;
    at242(MDI_DOWN, x, y);
    if (cancel)
    {
        assert(packet.panel.focus);
        at242(MDI_MOVE, 6, 36);
        at242(MDI_MOVE, x, y);
        assert(!tvPress.armed && !framePress.pressed);
    }
    at242(MDI_UP, x, y);
}
static void complete242(void)
{
    assert(save242.phase);
    for (int i = 0; i < 400 && save242.phase; i++)
        send(MDI_WHEEL, 0, 0x53415645);
    assert(!save242.phase);
}
static void type242(const char *text)
{
    while (*text)
        send(MDI_KEY, *text++, 0);
}
#ifndef FIXTURE_ONLY243
int main(void)
{
#ifdef REDE_TABLE_EDITOR350
    TestFile *table_file = disk;
    strcpy(table_file->name, "SALES   DBF");
    const unsigned char header[66] = {
        [0] = 3, [8] = 65, [10] = 9, [32] = 'N', [33] = 'A', [34] = 'M', [35] = 'E',
        [43] = 'C', [48] = 8, [64] = 13, [65] = 26
    };
    memcpy(table_file->data, header, sizeof header);
    table_file->size = sizeof header;
    send(0, 0, 0);
    assert(!children[PROJECT].state && ide_picker365.mode && operation365 == OPEN364_START);
    assert(!strcmp(requested365.choices.caption, "Open DBF Table"));
    assert(!strcmp(requested365.choices.extensions[0], "DBF") && requested365.drives == IDE_DRIVE_C365);
    open_dialog_file365('C', "SALES   DBF");
    assert(active == VIEWER && !db242.live && !strcmp(viewer.path, table_file->name));
    record_action242(1);
    type242("JENS");
    send(MDI_KEY, 13, 0);
    record_action242(0);
    complete242();
    assert(lookup("SALES   DBF")->data[4] == 1);
    assert(!memcmp(lookup("SALES   DBF")->data + 66, "JENS", 4));
    return 0;
#else
    send(0, 0, 0);
    selected = 2;
    assert(add_path241("SALES   DBF", 1));
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN);
    tap242(ADD, 0, 1);
    assert(table.count == 1 && !table.dirty);
    tap242(ADD, 0, 0);
    assert(table.count == 2);
    send(MDI_KEY, 0, 0x3c);
    assert(cell.mode == DESIGN);
    type242("abcdefghijk");
    assert(equal(cell.value, "ABCDEFGHIJ"));
    send(MDI_KEY, 1, 0);
    send(MDI_KEY, 3, 0);
    send(MDI_KEY, 0, 0x53);
    assert(!cell.value[0]);
    send(MDI_KEY, 22, 0);
    send(MDI_KEY, 13, 0);
    assert(equal(table.fields[1].name, "ABCDEFGHIJ"));
    tap242(FIELD, 4, 0);
    tap242(FIELD, 4, 0);
    assert(cell.mode == DESIGN);
    type242("name");
    send(MDI_KEY, 13, 0);
    for (int i = 0; i < 13; i++)
        tap242(ADD, 0, 0);
    send(MDI_KEY, 0, 0x50);
    assert(packet.panel.adapter == 0x50 && !packet.panel.selected);
    send(MDI_WHEEL, 1, 0);
    assert(table.top == 3);
    send(MDI_WHEEL, 10, 0);
    assert(!table.top);
    for (int i = 0; i < 10; i++)
        send(MDI_KEY, 0, 0x48);
    assert(packet.panel.adapter == 0x48 && table.row == 0);
    Hit b = find242(BAR_GRAB242, 0);
    at242(MDI_DOWN, b.area.x + 2, b.area.y + 1);
    at242(MDI_MOVE, b.area.x + 2, b.area.y + 192);
    at242(MDI_UP, b.area.x + 2, b.area.y + 192);
    assert(table.top == 6);
    tap242(SAVE, 0, 1);
    assert(!save242.phase);
    tap242(SAVE, 0, 0);
    diskFull = 1;
    complete242();
    assert(table.dirty && lookup("SALES   DBF")->size == 66 && !lookup("DB242   TMP"));
    diskFull = 0;
    send(MDI_KEY, 19, 0);
    complete242();
    assert(!table.dirty);
    tap242(FRAME242, WDM_MIN242, 1);
    assert(children[DESIGN].state == 1);
    tap242(FRAME242, WDM_SYSTEM242, 0);
    Hit item = find242(SYSTEM_ITEM242, WDM_MAX242);
    at242(MDI_MOVE, item.area.x + 2, item.area.y + 5);
    assert(hot == 2);
    tap242(SYSTEM_ITEM242, WDM_MAX242, 0);
    assert(children[DESIGN].state == 3);
    tap242(FRAME242, WDM_RESTORE242, 0);
    assert(children[DESIGN].state == 1);
    tap242(FRAME242, WDM_SYSTEM242, 0);
    tap242(FRAME242, WDM_SYSTEM242, 0);
    assert(!children[DESIGN].state);
    tap242(ICON, 1, 0);
    tap242(ICON, 1, 0);
    assert(active == VIEWER && !db242.live);
    tap242(RECORD242, 1, 0);
    type242("123");
    send(MDI_KEY, 9, 0);
    type242("Alice");
    tap242(RECORD242, 0, 0);
    complete242();
    assert(db242.live == 1 && !viewer.dirty);
    assert(!memcmp(db242.bytes + db242.hdr, "      123Alice", 14));
    tap242(RECORD242, 1, 0);
    type242("124");
    send(MDI_KEY, 9, 0);
    type242("Bob");
    tap242(RECORD242, 0, 0);
    complete242();
    assert(viewer.row == 1 && db242.total == 2);
    tap242(RECORD242, 3, 0);
    assert(viewer.row == 0);
    tap242(RECORD242, 5, 0);
    assert(viewer.row == 1);
    tap242(RECORD242, 4, 0);
    assert(viewer.row == 0);
    tap242(RECORD242, 6, 0);
    assert(viewer.row == 1);
    send(MDI_WHEEL, ~0u, 0);
    assert(viewer.top == 3);
    send(MDI_WHEEL, 1, 0);
    assert(!viewer.top);
    tap242(RECORD242, 2, 0);
    assert(viewerAsk == 2);
    tap242(VCONF242, 0, 0);
    assert(db242.live == 2);
    tap242(RECORD242, 2, 0);
    tap242(VCONF242, 1, 0);
    complete242();
    assert(db242.live == 1 && db242.total == 2 && viewer.row == 0);
    tap242(VALUE242, 1, 0);
    type242("Alice2");
    tap242(RECORD242, 0, 0);
    complete242();
    assert(!memcmp(db242.bytes + db242.hdr + 9, "Alice2", 6));
    send(MDI_KEY, 0, 0x203e);
    assert(!children[VIEWER].state);
    open_file(2);
    send(MDI_KEY, 0, 0x3c);
    type242("number");
    send(MDI_KEY, 13, 0);
    send(MDI_KEY, 19, 0);
    complete242();
    assert(schema242.live == 1 && !memcmp(schema242.bytes + 32, "NUMBER", 6));
    assert(
        !memcmp(schema242.bytes + schema242.hdr, db242.bytes + db242.hdr, db242.size - db242.hdr));
    open_viewer242();
    send(1, 748, 522);
    tap242(VALUE242, 1, 0);
    type242("changed");
    lookup("SALES   DBF")->data[1] ^= 1;
    tap242(RECORD242, 0, 0);
    complete242();
    assert(viewer.dirty && !lookup("DB242   TMP"));
    assert(date_ok242((unsigned char *)"20240229") && !date_ok242((unsigned char *)"20250229"));
    unsigned char tmp[9];
    Field price = {"PRICE", 'N', 8, 2};
    assert(record_value242(&price, tmp, (unsigned char *)"3.5", 3) && !memcmp(tmp, "    3.50", 8));
    assert(!record_value242(&price, tmp, (unsigned char *)"23.123", 6));
    puts("Stage 242 DBF editing, scrolling, WDM/TVISION capture and FAT publication OK");
    return 0;
#endif
}
#endif
