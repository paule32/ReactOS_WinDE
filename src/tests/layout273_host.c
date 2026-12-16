/* Compile and run newly saved designer output through DBASEW's source path. */
#define main large_source262
#include "dbasew262_host.c"
#undef main
static void open273(const char *path)
{
    static char data[16384];
    FILE *f = fopen(path, "rb");
    assert(f);
    unsigned n = fread(data,1,sizeof data-1,f);
    assert(n && feof(f) && !fclose(f));
    data[n] = 0;
    files262[1] = data;
    start(1,0);
    assert(call.form == 0 && vm.exec.status == DB_WAIT_MODAL);
}
static void check273(int i,int x,int y,int w,int h)
{
    assert(i < call.count && call.buttons[i].x == x && call.buttons[i].y == y);
    assert(call.buttons[i].w == w && call.buttons[i].h == h);
}
#ifndef FIXTURE_ONLY274
int main(void)
{
    mallopt(M_MMAP_MAX,0);
    open273("NEW.WFM");
    assert(call.count == 2 && call.width == 354 && call.height == 226);
    check273(0,23,21,128,49);
    check273(1,200,95,90,27);
    open273("EDITED.WFM");
    assert(call.count == 2 && !strcmp(call.buttons[0].text,"Say hello"));
    check273(0,41,31,129,29);
    check273(1,20,106,106,26);
    call.action = RUN_CLICK;
    call.target = call.buttons[0].id;
    interpret(&call);
    assert(!call.failed && !strcmp(call.output[0],"Hello from Welcome to dBASE"));
    call.action = RUN_RESUME;
    call.target = call.form;
    interpret(&call);
    assert(!call.failed && !strcmp(call.output[1],"Form closed"));
    open273("LEGACY.WFM");
    assert(call.count == 2);
    check273(0,33,27,12,2);
    check273(1,83,39,90,25);
    open273("LARGE.WFM");
    assert(call.count == 16 && call.height == 701 && call.width == 951);
    assert(!strcmp(call.buttons[15].text, "PushButton16"));
    puts("Project 273: WFM round trip through DBASEW, exact geometry and original OnClick OK");
    return 0;
}
#endif
