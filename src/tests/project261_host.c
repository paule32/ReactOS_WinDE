/* The host uses a 32-bit wire. Keep dynamically allocated editor buffers
   in the low, non-PIE heap for this Linux fixture. */
#include <malloc.h>
#define TEST_FILE_CAP261 (4194304 + 65536)
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void large261(int cat, unsigned size)
{
    TestFile *p = lookup("");
    strcpy(p->name, fatnames[cat]);
    for (unsigned i = 0; i < size; i++)
        p->data[i] = "// ABCDEFGHIJK\r\n"[i % 16];
    p->size = size;
    selected = cat;
    send(MDI_KEY, 0, 0x3f);
    assert(document246(active) && edit241.n == (int)size);
    assert(!memcmp(edit241.data, p->data, size));
    send(MDI_KEY, 0, 0x204f);
    assert(edit241.pos == (int)size && code243.lineCount > 20000);
    send(MDI_KEY, 'A', 0);
    assert(edit241.dirty && edit241.n == (int)size + 1);
    send(MDI_KEY, 26, 0);
    assert(!edit241.dirty && edit241.n == (int)size);
    send(MDI_KEY, 25, 0);
    p->data[size / 2] ^= 1;
    send(MDI_KEY, 19, 0);
    assert(edit241.dirty && p->size == size);
    p->data[size / 2] ^= 1;
    send(MDI_KEY, 19, 0);
    assert(!edit241.dirty && p->size == size + 1 && p->data[size] == 'A');
    send(MDI_KEY, 1, 0);
    send(MDI_KEY, 0, 0x2052);
    send(MDI_KEY, 127, 0x53);
    assert(edit241.n == 0);
    send(MDI_KEY, 26, 0);
    assert(edit241.n == (int)size + 1 && !memcmp(edit241.data, p->data, p->size));
    send(MDI_KEY, 27, 0);
    assert(active == PROJECT);
    send(MDI_KEY, 0, 0x3f);
    assert(edit241.n == (int)size + 1 && edit241.data[size] == 'A');
    send(MDI_KEY, 27, 0);
}
int main(void)
{
    mallopt(M_MMAP_MAX, 0);
    send(0, 0, 0);
    large261(0, 4 * 1024 * 1024);
    large261(1, 466 * 1024 + 417);
    TestFile *tmp = lookup("");
    strcpy(tmp->name, "DB241   TMP");
    tmp->size = 477203;
    tmp->data[0] = 123;
    assert(changeBase259(""));
    selected = 1;
    strcpy(catalog[1].entries[0].path, "MISSING    /PROGRAM1PRG");
    assert(save_catalog241());
    send(1, 748, 522);
    Hit h = find242(ICON, 0);
    popup(h.area.x + 6, h.area.y + 6);
    pick_action(5);
    assert(dialog241 == DELETE241 && !canErase241);
    send(MDI_KEY, 13, 0);
    assert(!catalog[1].count && !dialog241 && lookup(fatnames[1]));
    load_catalog241();
    assert(!catalog[1].count && !locked241);
    selected = 0;
    strcpy(catalog[0].entries[0].path, "MISSING    /FORM1   WFM");
    readOnly = 1;
    manage241(3);
    send(MDI_KEY, 13, 0);
    assert(!catalog[0].count && !dialog241 && strstr(message, "session"));
    assert(lookup("DB241   TMP") == tmp && tmp->size == 477203 && tmp->data[0] == 123);
    puts("Project 261: 4 MiB, 466+ KiB, undo, conflict, save, reopen and stale entries OK");
    return 0;
}
