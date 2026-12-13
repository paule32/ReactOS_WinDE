#include <assert.h>
#include <string.h>
#include "../userland/win32/regedit160.c"
uint32_t RedeFsCall(rede_request54 *r){(void)r;return 1;}
int main(void)
{
    registry160_wire w = {0};
    w.panel.version = PANEL159_ABI;
    w.panel.kind = REG160_KIND;
    w.keys[0].parent = 0xffffffffu;
    w.keys[1].parent = 1;
    strcpy(w.keys[1].name, "Software");
    w.keys[2].parent = 2;
    strcpy(w.keys[2].name, "ReactOS");
    w.values[0].key = 3;
    w.values[0].type = 1;
    w.values[0].length = 5;
    strcpy(w.values[0].name, "Name");
    memcpy(w.values[0].data, "Test", 5);
    assert(!panel_entry159(&w.panel));
    assert(!strcmp(w.panel.lines[0], "Registry"));
    assert(!strcmp(w.panel.lines[1], " Software"));
    assert(!strcmp(w.panel.lines[2], "  ReactOS"));
    w.panel.op = 2;
    w.panel.a = 12;
    assert(!panel_entry159(&w.panel));
    assert(w.panel.selected == 2);
    assert(!strcmp(w.panel.lines[0] + 24, "Name: Test"));
    w.panel.op = 3;
    w.panel.b = 0x48;
    assert(!panel_entry159(&w.panel));
    assert(w.panel.selected == 1);
    assert(!w.panel.lines[0][24]);
    return 0;
}
