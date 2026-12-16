#define FIXTURE_ONLY274
#include "layout273_host.c"
int main(int argc, char **argv)
{
    assert(argc == 2);
    char mode = argv[1][0];
    mallopt(M_MMAP_MAX,0);
    open273("RESULT.WFM");
    assert(call.width == 354 && call.height == (mode == 'n' ? 100 : 226));
    assert(call.count == 1 + (mode == 'k'));
    if (mode == 'e')
        assert(!strcmp(call.buttons[0].text, "PushButton1"));
    else
    {
        if (mode == 'k')
            check273(0,28,48,108,24);
        else
            check273(0,37,55,108,mode == 'n' ? 18 : 24);
        if (mode != 'n')
        {
            call.action = RUN_CLICK;
            call.target = call.buttons[0].id;
            interpret(&call);
            assert(!call.failed && !strcmp(call.output[0],"Hello from Welcome to dBASE"));
        }
    }
    return 0;
}
