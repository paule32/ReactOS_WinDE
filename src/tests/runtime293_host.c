#define main bytecode267_main
#include "bytecode267_host.c"
#undef main
static char source293[4*1024*1024];
int main(void)
{
    FILE *f=fopen("MASS.WFM","rb");assert(f);
    unsigned n=fread(source293,1,sizeof source293-1,f);assert(n && feof(f) && !fclose(f));
    path="C:/MASS.WFM";
    compile267(source293,0);
    assert(compiler.method_count==8192);
    assert(run267()==DB_WAIT_MODAL);
    assert(runner.object_count==8193 && runner.member_count==8192 && runner.method_count==8192);
    assert(runner.objects[0].child_count293==8192 && runner.objects[8192].handler==8191);
    assert(db_click(&runner,8192) && !strcmp(runner.output[0],"8192"));
    assert(db_resume_modal(&runner,0)==DB_DONE);
    assert(!runner.objects[8192].active && !runner.objects[0].active);
    clear267(&runner,&rpp);assert(!runner.objects && !runner.members && !runner.method_banks293);
    compile267("f=NEW OverflowForm()\nf.ReadModal()\nCLASS OverflowForm OF FORM\ni=0\nWHILE i<8193\nTHIS.temp=NEW PUSHBUTTON(THIS)\ni++\nENDWHILE\nENDCLASS\n",0);
    assert(run267()==DB_FAILED && runner.runtime_error && strstr(runner.runtime_error,"Object limit"));
    clear267(&runner,&rpp);
    puts("Project 293: WFO with 8192 controls, 8192 unique OnClick routines, last event and disposal OK");
    return 0;
}
