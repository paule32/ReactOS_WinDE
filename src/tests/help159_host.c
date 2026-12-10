#include <assert.h>
#include <string.h>
#include "../userland/win32/help159.c"
uint32_t RedeCdRead(rede_cd56 *r)
{
    const char *s = strstr(r->path, "NETWORK.HTM") ? "<h1>Network</h1><p>Automatic IPv4</p>"
                                                   : "<h1>Editor</h1><p>Save changes</p>";
    r->result = (uint32_t)strlen(s);
    memcpy((void *)(uintptr_t)r->buffer, s, r->result);
    return 0;
}
int main(void)
{
    panel159_wire w = {0};
    w.version = PANEL159_ABI;
    w.kind = 4;
    assert(!panel_entry159(&w));
    assert(!strcmp(w.lines[0], "Network"));
    assert(!strcmp(w.lines[1], "Automatic IPv4"));
    w.op = 2;
    w.a = 2;
    assert(!panel_entry159(&w));
    assert(!strcmp(w.lines[0], "Editor"));
    assert(!strcmp(w.lines[1], "Save changes"));
    return 0;
}
