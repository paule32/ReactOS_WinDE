/* Exercise the actual graphical DOS model and shared panel-kind admission. */
#define main previous_main
#include "ping160_console_host.c"
#undef main
int main(void)
{
    assert(!previous_main());
    assert(panel159_valid_kind(PANEL159_VOLUME_KIND));
    assert(!panel159_valid_kind(14) && !panel159_valid_kind(16));
    req(0,0,0); req(1,80,40);
    command("AUDIOTST.EXE /TEST");
    assert(w.mode==3 && w.selected==3 && !strcmp(w.status,"/TEST"));
    output("Playing 440 Hz test tone\n",APP70_RUNNING);
    assert(w.available && contains("Playing 440 Hz"));
    req(5,0,0); assert(w.available);
    output("DMA completed: 200\n",APP70_DONE);
    assert(!w.available && contains("DMA completed: 200"));
    command("D:\\WIN32\\APPS\\AUDIOTST.EXE /STATUS");
    assert(w.mode==3 && w.selected==3 && !strcmp(w.status,"/STATUS"));
    output("Audio backend: 1\n",APP70_DONE);
    assert(!net_command169("D:/WRONG/AUDIOTST.EXE"));
    assert(!net_command169("D:/WIN32/APPS/NET/AUDIOTST.EXE"));
    return 0;
}
