#define main prior_main197
#include "dos164_host.c"
#undef main
int main(void)
{
    req(0,0,0); req(1,90,40);
    mount_reason197 = D115_PROBE;
    command("DIR C:");
    assert(contains("C: not mounted") && contains("ATA IDENTIFY failed"));
    mount_reason197 = D115_BLANK;
    command("DIR C:");
    assert(contains("Blank boot sector"));
    command("FORMAT.EXE C:");
    assert(view.panel.mode == 3 && view.panel.selected == 6);
    assert(!strcmp(view.panel.status,"C:"));
    command("D:/WIN32/APPS/DISKINFO.EXE C:");
    assert(view.panel.mode == 3 && view.panel.selected == 7);
    command("CHKDSK C:");
    assert(view.panel.mode == 3 && view.panel.selected == 8);
    assert(!net_command169("D:/WIN32/APPS/NET/FORMAT.EXE"));
    mount_reason197 = 0;
    command("DIR C:");
    assert(view.panel.available);
    req(5,0,0); req(5,0,0); req(5,0,0);
    assert(contains("ALPHA.TXT"));
    return 0;
}
