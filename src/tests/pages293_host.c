#define main source262_main
#include "dbasew262_host.c"
#undef main
static char source293[4*1024*1024];
int main(void)
{
    mallopt(M_MMAP_MAX,0);
    FILE *f=fopen("MASS.WFM","rb");assert(f);
    unsigned n=fread(source293,1,sizeof source293-1,f);assert(n && feof(f) && !fclose(f));
    files262[1]=source293;start(1,0);
    assert(call.position.control_total293==8192 && call.count==16);
    unsigned total=16,gen=call.position.generation,form=call.form;
    while(total<8192){
        unsigned start=call.position.control_next293;
        call=(run240){.action=RUN_PAGE293,.file=0,.target=start,.form=form,.position.generation=gen};
        interpret(&call);
        assert(!call.failed && call.count==16 && call.position.control_total293==8192);
        for(int i=0;i<call.count;i++)assert(call.buttons[i].id==total+i+1);
        total+=call.count;
    }
    call=(run240){.action=RUN_PAGE293,.form=form,.target=17,.position.generation=gen+1};interpret(&call);assert(call.failed);
    call=(run240){.action=RUN_CLICK,.target=8192};interpret(&call);
    assert(!call.failed && !strcmp(call.output[0],"8192"));
    db_dispose262(&vm);pp_dispose262(&project_pp248);
    puts("Project 293: 8192 real VM controls transferred in 512 pages; generation check and last event OK");
    return 0;
}
