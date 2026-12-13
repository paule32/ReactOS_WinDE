#define main old_explorer168_main
#include "explorer168_host.c"
#undef main
int main(void)
{
    req(0, 0, 0);
    req(1, 580, 400);
    assert(ex_width_dirty169 == 0);
    unsigned old = calls, widest = ex_widest169[1];
    req(2, 302, 100);
    assert(v.panel.available && v.top[1] == 25);
    req(2, 302, 100);
    assert(!v.panel.available && v.top[1] == 25);
    req(2, 306, (unsigned)-3);
    assert(v.panel.available && v.top[1] == 22);
    req(2, 301, 100);
    assert(!v.panel.available && v.top[0] == 0);
    req(2, 304, 0);
    assert(!v.panel.available);
    assert(ex_width_dirty169 == 0 && ex_widest169[1] == widest && calls == old);
    req(2, 204, 100);
    assert(ex_width_dirty169 == 0 && v.total[1] == 40 && calls == old);
    req(2, 204, 110);
    assert(ex_width_dirty169 == 0 && v.total[1] == 1 && ex_widest169[1] != 0);
    free(ex_tree168);
    free(ex_files168);
    return 0;
}
