#define main bytecode267_main
#include "bytecode267_host.c"
#undef main
int main(void)
{
    path="C:/FORM1.WFM";
    compile267(read267("FORM1.WFM"),1);
    assert(run267()==DB_WAIT_MODAL);
#ifdef REDE_DBASEW262
    assert(runner.objects[0].y==31);
    assert(runner.object_count==10 && runner.objects[4].state275==1);
    assert(!strcmp(runner.objects[1].text,"Say \"hi\"") && runner.objects[1].x==18);
    assert(db_click(&runner,0));
    assert(db_click(&runner,1));
    assert(db_click(&runner,2) && runner.objects[2].state275==1);
    assert(db_click(&runner,3) && runner.objects[3].state275==1);
    assert(runner.output_count==3);
    assert(!strcmp(runner.output[0],"Form_click"));
    assert(!strcmp(runner.output[1],"PushButton1_onClick"));
    assert(!strcmp(runner.output[2],"Box_click"));
#else
    assert(runner.object_count==1 && runner.objects[0].w==48 && runner.objects[0].h==10);
#endif
    puts("Project 275: WFO round trip and events OK");
    return 0;
}
