/* Exercise the presentation packet, including the list row carried by RUN_CLICK. */
#define main large_source262
#include "dbasew262_host.c"
#undef main
int main(int argc, char **argv)
{
    (void)argv;
    mallopt(M_MMAP_MAX,0);
    static char source[8192];
    FILE *f=fopen("FORM1.WFM","rb");
    assert(f && fread(source,1,sizeof source-1,f)>0 && feof(f) && !fclose(f));
    files262[1]=source;
    start(1,0);
    assert(call.count==5 && call.form==0);
    for (int i=0;i<5;i++)
        assert(call.buttons[i].kind==i && call.buttons[i].id==i+1);
    assert(call.buttons[3].state==1);
    unsigned push=call.buttons[0].id, check=call.buttons[1].id, list=call.buttons[3].id;
    call.action=RUN_CLICK;
    call.target=list | (3u<<16);
    interpret(&call);
    assert(!call.failed && call.position.delta294 && call.count==1 && call.buttons[0].id==list && call.buttons[0].state==2);
    if (argc>1)
    {
        assert(call.lines==1 && !strcmp(call.output[0],"2"));
        call.action=RUN_CLICK;
        call.target=push;
        interpret(&call);
        assert(!call.failed && call.lines==2 && !strcmp(call.output[1],"2"));
        call.action=RUN_CLICK;
        call.target=check;
        interpret(&call);
        assert(!call.failed && call.lines==3 && !strcmp(call.output[2],"0"));
        puts("Project 275: sample form, list and checkbox callbacks OK");
        return 0;
    }
    call.action=RUN_CLICK;
    call.target=check;
    interpret(&call);
    assert(!call.failed && call.position.delta294 && call.count==1 && call.buttons[0].id==check && call.buttons[0].state==1 && !strcmp(call.output[0],"Box_click"));
    call.action=RUN_CLICK;
    call.target=check;
    interpret(&call);
    assert(!call.failed && call.position.delta294 && call.count==1 && call.buttons[0].id==check && !call.buttons[0].state);
    puts("Project 275: five visible controls, four nonvisual objects and RUN_CLICK OK");
    return 0;
}
