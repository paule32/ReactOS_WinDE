#define main bytecode267_main
#include "bytecode267_host.c"
#undef main
#include "../userland/dbasec/controls275.h"
int main(void)
{
    path="C:/DESIGN292.WFM";
    compile267(read267("DESIGN292.WFM"),1);
    assert(run267()==DB_WAIT_MODAL);
    assert(runner.object_count==5);
    assert(kind275(runner.objects[1].class_id)==RECTANGLE292);
    assert(kind275(runner.objects[2].class_id)==COMBOBOX292);
    assert(kind275(runner.objects[3].class_id)==TREEVIEW292);
    assert(kind275(runner.objects[4].class_id)==DATABASE292);
    char text[4096]="f=NEW FORM()\nf.background=123\nf.doubleBuffered=.T.\nf.fontName=\"Arial\"\n? f.background\n? f.doubleBuffered\n? f.fontName\n";
    for(int i=0;i<TYPES275;i++) {
        char s[120];
        snprintf(s,sizeof s,"v%d=NEW %s(f%s)\n",i,classes275[i],nonvisual292(i)?"":",\"Item\"");
        strcat(text,s);
    }
    compile267(text,0);
    assert(run267()==DB_DONE && runner.object_count==TYPES275+1);
    assert(runner.output_count==3 && !strcmp(runner.output[0],"123") && !strcmp(runner.output[1],"1") && !strcmp(runner.output[2],"Arial"));
    for(int i=0;i<TYPES275;i++) {
        assert(kind275(runner.objects[i+1].class_id)==i);
        assert(db_button_class(&runner,runner.objects[i+1].class_id)==!nonvisual292(i));
    }
    puts("Project 292: WFO round trip and every control constructor, form property read/write OK");
    return 0;
}
