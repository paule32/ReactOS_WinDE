#define main paint251_tests
#include "paint251_host.c"
#undef main
int main(void)
{
    send(0, 0, 0);
    send(1, 748, 522);
    action247(5, 1);
    send(1, 748, 522);
    assert(dialog == 6);
    int x = about254.x, y = about254.y;
    point(MDI_DOWN, x + 30, y + 14);
    assert(packet.panel.focus);
    point(MDI_MOVE, x + 60, y + 44);
    point(MDI_UP, x + 60, y + 44);
    assert(about254.x == x + 30 && about254.y == y + 30 && !packet.panel.focus);
    tv_rect r = about254.ok.bounds;
    point(MDI_DOWN, r.x + 10, r.y + 10);
    assert(about254.ok.armed && dialog == 6);
    point(MDI_MOVE, r.x - 10, r.y);
    assert(!about254.ok.armed);
    point(MDI_UP, r.x + 10, r.y + 10);
    assert(dialog == 6);
    tap(r.x + 10, r.y + 10);
    assert(!dialog);
    send(MDI_KEY, 0, 59);
    assert(packet.run.action == RUN_HELP254);
    return 0;
}
