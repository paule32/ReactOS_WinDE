#define main stage144_main
#include "dbasec144_host.c"
#undef main
static db_program p;
static int parse(const char *s)
{
    return db_parse(&p, (const unsigned char *)s, (unsigned)strlen(s));
}
static void run(const char *s)
{
    assert(parse(s));
    assert(db_execute(&p) == DB_DONE);
}
static void out(unsigned i, const char *s)
{
    assert(i < p.output_count && !strcmp(p.output[i], s));
}
static void replace_text(int slot, const char *s)
{
    gui_raise(slot);
    gui_edit_action141(slot, GUI_ED_ALL);
    assert(RedeClipboardSet(s, strlen(s)));
    gui_edit_action141(slot, GUI_ED_PASTE);
}
static void mouse_at149(int x, int y, int buttons)
{
    mouse(x * 8 + 4 - s.mx, y * 16 + 8 - s.my, buttons, 0);
}
static void click149(int x, int y)
{
    mouse_at149(x, y, 1);
    mouse_at149(x, y, 0);
}
static void alt149(int reverse)
{
    u32 e[4] = {1, 0x0f, 0, 4u | (reverse ? 8u : 0u)};
    textui_event(e);
}
static void wait149(const char *s)
{
    assert(parse(s));
    assert(db_execute(&p) == DB_WAIT_MODAL);
}
int main(void)
{
    const char *example =
        "TRY\n oref = NEW Form1()\n ? 'before'\n oref.ReadModal()\n ? 'after'\nCATCH (Exception E)\n ? E.Message\nFINALLY\n oref.Free()\n ? 'cleanup'\nENDTRY\nCLASS Form1 OF FORM ENDCLASS";
    wait149(example);
    assert(p.exec.modal_object == 0 && p.objects[0].active && p.objects[0].open &&
           p.output_count == 1);
    out(0, "before");
    assert(db_resume_modal(&p, 1) == DB_WAIT_MODAL && p.output_count == 1);
    assert(db_resume_modal(&p, 0) == DB_DONE && p.output_count == 3 && !p.objects[0].active &&
           !p.objects[0].open);
    out(1, "after");
    out(2, "cleanup");
    assert(db_resume_modal(&p, 0) == DB_DONE && p.output_count == 3);
    wait149(
        "TRY\n THROW 'outer'\nCATCH (Exception E)\n a=NEW FORM()\n a.ReadModal()\n ? E.Message\nFINALLY\n a.Free()\nENDTRY");
    assert(db_resume_modal(&p, 0) == DB_DONE && p.output_count == 1);
    out(0, "outer");
    wait149(
        "TRY\n THROW 'original'\nFINALLY\n a=NEW FORM()\n a.ReadModal()\n a.Free()\n ? 'cleanup'\nENDTRY");
    assert(db_resume_modal(&p, 0) == DB_FAILED && p.runtime_line == 2 &&
           !strcmp(p.runtime_error, "original"));
    out(0, "cleanup");
    wait149(
        "TRY\n a=NEW FORM()\n TRY\n a.ReadModal()\n THROW 'inner'\n FINALLY\n ? 'inner cleanup'\n ENDTRY\nCATCH (Exception E)\n ? E.Message\nFINALLY\n a.Free()\nENDTRY");
    assert(db_resume_modal(&p, 0) == DB_DONE && p.output_count == 2);
    out(0, "inner cleanup");
    out(1, "inner");
    wait149("a=NEW FORM()\na.ReadModal()\na.ReadModal()\na.Free()\n? 'end'");
    assert(db_resume_modal(&p, 0) == DB_WAIT_MODAL && p.objects[0].open && !p.output_count);
    assert(db_resume_modal(&p, 0) == DB_DONE && !p.objects[0].active);
    out(0, "end");
    wait149(
        "a=NEW FORM()\nb=NEW FORM()\na.Open()\nb.ReadModal()\na.ReadModal()\nb.Free()\na.Free()");
    assert(p.exec.modal_object == 1 && p.objects[0].open && p.objects[1].open);
    assert(db_resume_modal(&p, 1) == DB_WAIT_MODAL && p.exec.modal_object == 0 &&
           !p.objects[1].open);
    assert(db_resume_modal(&p, 0) == DB_DONE && !p.objects[0].active && !p.objects[1].active);
    run("TRY\n a=NEW TObject()\n a.ReadModal()\nCATCH (Exception E)\n ? E.Message\nENDTRY");
    out(0, "ReadModal requires a FORM object");
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int ed = gui_focus;
    replace_text(ed, example);
    key(0x3c, 0, 0);
    int log = gui_focus;
    assert(gui_count == 2 && log_opens == 1 && gui_modal149() == log && token(log, "Form1", 0x1f) &&
           !token(log, "cleanup", 0x2f));
    alt149(0);
    alt149(1);
    key(0x3c, 0, 0);
    key(0x44, 0, 0);
    click149(0, 0);
    click149(75, 22);
    action(A_CALC);
    assert(gui_focus == log && gui_modal149() == log && log_opens == 1 && gui_count == 2 &&
           !TGadgetActive() && !token(log, "cleanup", 0x2f));
    /* Modal form title double-click still maximizes/restores. */
    tick144 += 60;
    click149(12, 2);
    tick144 += 20;
    click149(12, 2);
    assert(gui_views[log].cells[80] == 0x1fda && gui_modal149() == log);
    tick144 += 60;
    click149(12, 1);
    tick144 += 20;
    click149(12, 1);
    assert(gui_views[log].cells[2 * 80 + 4] == 0x1fda);
    click149(5, 2);
    assert(gui_modal149() == NONE && gui_focus == log && !token(log, "Form1", 0x1f) &&
           token(log, "cleanup", 0x2f));
    alt149(0);
    assert(gui_focus == ed);
    replace_text(ed, "a=NEW FORM()\na.ReadModal()\na.ReadModal()\na.Free()\n? 'end'");
    key(0x3c, 0, 0);
    assert(gui_modal149() == log);
    key(0, 27, 0);
    assert(gui_modal149() == log && !token(log, "end", 0x2f));
    key(0x3e, 0, 0);
    assert(gui_modal149() == NONE && token(log, "end", 0x2f));
    replace_text(ed, "a=NEW FORM()\na.ReadModal()\nTHROW 'bad'\n");
    key(0x3c, 0, 0);
    assert(gui_modal149() == log);
    key(0, 27, 0);
    assert(gui_modal149() == NONE && token(log, "bad", 0x4f));
    free(clipboard);
    puts(
        "Stage149: modal suspension/resume, nested exceptions, repeat modal, desktop focus lock, close, zoom and error palette OK");
    return 0;
}
