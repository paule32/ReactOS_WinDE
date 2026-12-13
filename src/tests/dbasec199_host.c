#define main stage144_main
#include "dbasec144_host.c"
#undef main
static db_program p199;
static const char example[] =
    "f=NEW Derived(); f.ReadModal(); f.Free();\n"
    "CLASS Derived OF Middle\n"
    "WITH(THIS); WITH(PushButton1); Top=4; Left=4; Width=10; Height=3; ENDWITH; ENDWITH\n"
    "ENDCLASS\n"
    "CLASS Middle OF Base; ENDCLASS\n"
    "CLASS Base OF FORM\n"
    "WITH(THIS); Left=10; Top=5; Width=32; Height=15; Text='Inherited form'; ENDWITH\n"
    "THIS.PushButton1=NEW FinalButton(THIS)\n"
    "WITH(THIS.PushButton1); OnClick=CLASS::Clicked; ENDWITH\n"
    "PROCEDURE Clicked(Sender); ? Sender.Text; ? Sender.Owner.Text; RETURN\n"
    "ENDCLASS\n"
    "CLASS FinalButton OF MiddleButton; THIS.Text='Derived'; ENDCLASS\n"
    "CLASS MiddleButton OF BaseButton; THIS.Width=8; ENDCLASS\n"
    "CLASS BaseButton OF PUSHBUTTON; PUBLIC Count=7; ENDCLASS\n";
static int parse199(const char *s)
{
    int ok=db_parse(&p199,(const unsigned char *)s,(unsigned)strlen(s));
    if (!ok) fprintf(stderr,"Parse %u: %s\n",p199.error_line,p199.error);
    return ok;
}
static int run199(void)
{
    int result=db_execute(&p199);
    if(result==DB_FAILED) fprintf(stderr,"Runtime %u: %s\n",p199.runtime_line,p199.runtime_message);
    return result;
}
int main(void)
{
    assert(parse199(example));
    assert(run199()==DB_WAIT_MODAL);
    assert(p199.object_count==2 && p199.objects[1].owner==0);
    assert(db_button_class(&p199,p199.objects[1].class_id));
    assert(p199.objects[1].x==4 && p199.objects[1].y==4 && p199.objects[1].w==10 && p199.objects[1].h==3);
    assert(db_click(&p199,1));
    assert(!strcmp(p199.output[0],"Derived") && !strcmp(p199.output[1],"Inherited form"));
    assert(db_resume_modal(&p199,0)==DB_DONE && !p199.objects[0].active && !p199.objects[1].active);
    assert(parse199("f=NEW F(); ? f.B.Height; f.Free(); CLASS F OF FORM; THIS.PushButton1=NEW PUSHBUTTON(THIS); WITH(THIS.PushButton1); Top=4; Left=4; Width=10; Height=3; ENDWITH; THIS.B=THIS.PushButton1; ENDCLASS"));
    assert(run199()==DB_DONE && !strcmp(p199.output[0],"3"));
    assert(parse199("f=NEW F(); ? f.Child.Grand.Value; ? f.Child.Grand.Owner.Value; f.Free(); CLASS F OF FORM; THIS.Child=NEW Child(THIS); ENDCLASS; CLASS Child OF TObject; PUBLIC Value=5; THIS.Grand=NEW Grand(THIS); ENDCLASS; CLASS Grand OF TObject; PUBLIC Value=9; ENDCLASS"));
    assert(run199()==DB_DONE && !strcmp(p199.output[0],"9") && !strcmp(p199.output[1],"5"));
    assert(!p199.objects[0].active && !p199.objects[1].active && !p199.objects[2].active);
    assert(!parse199("CLASS A OF B; ENDCLASS; CLASS B OF A; ENDCLASS"));
    assert(!parse199("b=NEW B(); CLASS B OF PUSHBUTTON; ENDCLASS"));
    assert(parse199("o=NEW TObject(); b=NEW B(o); CLASS B OF PUSHBUTTON; ENDCLASS"));
    assert(run199()==DB_FAILED && strstr(p199.runtime_message,"FORM owner"));
    assert(parse199("f=NEW F(); CLASS F OF FORM; THIS.Child=NEW F(THIS); ENDCLASS"));
    assert(run199()==DB_FAILED && strstr(p199.runtime_message,"Object limit"));
    for(unsigned i=0;i<p199.object_count;i++) assert(!p199.objects[i].active);
    /* Run actual EDIT -> SHELL -> DBASEC and click bottom row of a 3-row derived button. */
    mock_init122(); textui_init();
    assert(gui_launch(GUI_EDIT,'C',0,""));
    int ed=gui_focus;
    assert(RedeClipboardSet(example,strlen(example)));
    gui_edit_action141(ed,GUI_ED_PASTE);
    key(0x3c,0,0);
    int slot=gui_focus;
    assert(token(slot,"Inherited form",0x1f));
    assert(token(slot,"Derived",0x70));
    for(int y=10;y<=12;y++) assert((gui_views[slot].cells[y*W+15]>>8)==0x70);
    mouse(15*8+4-s.mx,12*16+8-s.my,1,0);
    assert(gui_capture==slot);
    mouse(0,0,0,0);
    assert(gui_capture==NONE);
    /* close modal form, reveal log */
    mouse(12*8+4-s.mx,5*16+8-s.my,1,0); mouse(0,0,0,0);
    assert(token(slot,"Derived",0x2f));
    free(clipboard);
    puts("Stage199: multilevel inheritance, owned objects, nested WITH, 3-row rendering/hit, recursive cleanup OK");
    return 0;
}
