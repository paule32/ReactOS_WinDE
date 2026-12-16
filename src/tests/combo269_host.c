/* Drive DBIDE through its panel ABI, including the actual paint and hit lists. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void check_list269(int selected)
{
    assert(typeCombo.open && typeCombo.highlight == selected && (packet.panel.help & 1));
    Rect a = find242(FIELD, table.row * 4 + 1).area;
    for (int i = 0; i < typeCombo.count; i++)
    {
        Rect r = find242(COMBO_ITEM269, i).area;
        assert(r.w > 75 && r.h >= 16 && r.y >= view.y && r.y + r.h <= view.y + view.h);
        assert(r.y >= a.y + a.h || r.y + r.h <= a.y);
        assert(target242(r.x + 3, r.y + 3)->arg == i);
        int found = 0;
        for (unsigned j = 0; j < packet.count; j++)
        {
            draw240 d = packet.items[j];
            if (d.style >= 4 && contains(r, d.x, d.y) &&
                equal(packet.text + ((d.style & 0x3fff) - 4), type_names[i]) &&
                d.color == (i == selected ? WHITE : INK))
                found = 1;
        }
        assert(found);
    }
}
int main(void)
{
    send(0, 0, 0);
    selected = 2;
    assert(add_path241("SALES   DBF", 1));
    open_file(2);
    send(1, 748, 522);
    Field *f = table.fields;
    assert(active == DESIGN && table.count == 1 && f->type == 'N' && f->width == 8);
    tap242(FIELD, 1, 1);
    assert(!typeCombo.open);
    Rect area = find242(FIELD, 1).area;
    at242(MDI_DOWN, area.x + area.w - 8, area.y + 8);
    at242(MDI_UP, area.x + area.w - 8, area.y + 8);
    check_list269(1);
    Rect r = find242(COMBO_ITEM269, 3).area;
    at242(MDI_MOVE, r.x + 5, r.y + 5);
    check_list269(3);
    send(MDI_WHEEL, ~0u, 0);
    check_list269(4);
    send(MDI_KEY, 27, 0);
    assert(!typeCombo.open && active == DESIGN && !table.dirty && packet.panel.selected);
    send(MDI_KEY, 0, 0x3e);
    check_list269(1);
    tap242(COMBO_ITEM269, 1, 0);
    assert(!typeCombo.open && !table.dirty && f->width == 8);
    tap242(FIELD, 1, 0);
    tap242(COMBO_ITEM269, 4, 1);
    assert(typeCombo.open && !table.dirty);
    tap242(ADD, 0, 0); /* Dismiss without firing the covered control. */
    assert(!typeCombo.open && table.count == 1 && !table.dirty);
    const int widths[] = {32, 10, 10, 8, 1};
    for (int i = 0; i < 5; i++)
    {
        tap242(FIELD, 1, 0);
        check_list269(i ? i - 1 : 1);
        tap242(COMBO_ITEM269, i, 0);
        assert(!typeCombo.open && f->type == "CNFDL"[i] && f->width == widths[i] && !f->dec);
    }
    send(MDI_KEY, ' ', 0);
    send(MDI_KEY, 0, 0x47);
    send(MDI_KEY, 0, 0x50);
    check_list269(1);
    assert(f->type == 'L');
    send(MDI_KEY, 9, 0);
    assert(!typeCombo.open && table.col == 2 && f->type == 'N');
    type242("12\t3");
    send(MDI_KEY, 19, 0);
    complete242();
    assert(!table.dirty && f->width == 12 && f->dec == 3);
    tap242(FIELD, 1, 0);
    send(MDI_KEY, 13, 0);
    assert(!table.dirty && f->width == 12 && f->dec == 3);
    send(MDI_KEY, 'f', 0);
    assert(f->type == 'F' && f->width == 10 && !f->dec);
    for (int i = 1; i < 13; i++)
        tap242(ADD, 0, 0);
    children[DESIGN].normal = (Rect){2, 2, min_width246(DESIGN), min_height246(DESIGN)};
    send(1, 748, 522);
    assert(table.top && table.row == 12);
    tap242(FIELD, 49, 0);
    check_list269(0);
    send(MDI_KEY, 0, 0x4f);
    check_list269(5);
    send(MDI_KEY, 0, 0x48);
    send(MDI_KEY, 0, 0x48);
    send(MDI_KEY, 13, 0);
    assert(table.fields[12].type == 'D' && table.fields[11].type == 'C');
    send(MDI_KEY, 19, 0);
    complete242();
    assert(!table.dirty);
    send(MDI_KEY, 27, 0);
    open_file(2);
    send(1, 748, 522);
    assert(table.count == 13 && f->type == 'F' && table.fields[12].type == 'D');
    /* Add a physical blank record to the saved DBF and reopen it. */
    send(MDI_KEY, 27, 0);
    TestFile *file269 = lookup("SALES   DBF");
    unsigned char *data = file269->data;
    int hdr = data[8] + 256 * data[9], stride = data[10] + 256 * data[11];
    data[4] = 1;
    memset(data + hdr, ' ', stride);
    data[hdr + stride] = 26;
    file269->size = hdr + stride + 1;
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN && schema242.total == 1);
    tap242(FIELD, 1, 0);
    send(MDI_KEY, 0, 0x3e);
    send(MDI_KEY, 'c', 0);
    assert(!typeCombo.open && !table.dirty && f->type == 'F');
    puts("Project 269: TComboBox, cancel, keyboard, scrolling, DBF round trip and schema lock OK");
    return 0;
}
