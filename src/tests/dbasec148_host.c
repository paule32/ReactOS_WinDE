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
    assert(db_execute(&p));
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
int main(void)
{
    const char *example =
        "TRY\n oref = NEW Form1()\n oref.Open()\nCATCH (Exception E)\n ? \"Ein Fehler ist aufgetreten: \" + E.Message\nFINALLY\n oref.Free()\nENDTRY\nCLASS Form1 OF FORM\nENDCLASS";
    run(example);
    assert(p.count == 1 && p.classes[0].form && p.output_count == 0 && p.object_count == 1 &&
           !p.objects[0].active && !p.objects[0].open);
    run("a=NEW Child()\na.Open()\nCLASS Child OF Parent ENDCLASS\nCLASS Parent OF FORM ENDCLASS");
    assert(p.classes[0].parent == 1 && p.classes[0].form && p.objects[0].open);
    run("TRY\n a=NEW Form1()\n a.Bad()\n ? \"unreachable\"\nCATCH (Exception E)\n ? \"caught: \" + E.Message\nFINALLY\n a.Free()\n ? \"cleanup\"\nENDTRY\n ? \"after\"\nCLASS Form1 OF FORM ENDCLASS");
    assert(p.output_count == 3 && !p.objects[0].active);
    out(0, "caught: Unknown object method");
    out(1, "cleanup");
    out(2, "after");
    run("TRY\n TRY\n THROW \"inner\"\n FINALLY\n ? \"inner cleanup\"\n ENDTRY\nCATCH (Exception E)\n ? E.Message\n TRY\n RAISE \"nested\"\n CATCH (Exception E)\n ? E.Message\n ENDTRY\n ? E.Message\nFINALLY\n ? \"outer cleanup\"\nENDTRY");
    assert(p.output_count == 5);
    out(0, "inner cleanup");
    out(1, "inner");
    out(2, "nested");
    out(3, "inner");
    out(4, "outer cleanup");
    assert(parse(
        "TRY\n THROW \"original\"\nCATCH (Exception E)\n THROW \"handler\"\nFINALLY\n ? \"cleanup\"\nENDTRY\n ? \"unreachable\""));
    assert(!db_execute(&p) && p.runtime_line == 4 && !strcmp(p.runtime_error, "handler") &&
           p.output_count == 1);
    out(0, "cleanup");
    assert(parse("TRY\n THROW \"original\"\nFINALLY\n THROW \"finally\"\nENDTRY"));
    assert(!db_execute(&p) && p.runtime_line == 4 && !strcmp(p.runtime_error, "finally"));
    run("TRY\n missing.Open()\nCATCH (Exception E)\n ? E.Message\nFINALLY\n missing.Free()\nENDTRY");
    out(0, "Object variable is not assigned");
    run("a=NEW Form1()\nb=NEW form1()\na.Open()\nb.Open()\na.Free()\nCLASS Form1 OF FORM ENDCLASS");
    assert(p.object_count == 2 && !p.objects[0].active && p.objects[1].open);
    run("? 'it''s ok' + \"!\"\nCLASS unused OF FORM ENDCLASS");
    out(0, "it's ok!");
    assert(!p.object_count);
    run("CLASS A OF B ENDCLASS\nCLASS B OF FORM ENDCLASS");
    assert(p.object_count == 2 && p.objects[0].open && p.objects[1].open);
    assert(!parse("CLASS A OF B ENDCLASS\nCLASS B OF A ENDCLASS") &&
           !strcmp(p.error, "Cyclic class inheritance"));
    assert(!parse("x=NEW Missing()") && !strcmp(p.error, "Unknown class in NEW"));
    assert(!parse("TRY\n ? \"ok\"\n FINALLY\n ? \"done\"\n END") && p.error_line == 5 &&
           !strcmp(p.error, "Expected ENDTRY"));
    assert(
        !parse("TRY\n ? \"ok\"\n CATCH (Exception E)\n ? E.Message\n FINALLY\n broken\n ENDTRY"));
    assert(!db_execute(&p) && p.output_count == 0);
    assert(!parse("TRY\n ? \"ok\"\n ENDTRY") && !strcmp(p.error, "Expected CATCH or FINALLY"));
    assert(!parse("TRY\n ? \"ok\"\n FINALLY\n ? \"done\""));
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int ed = gui_focus;
    replace_text(ed, example);
    key(0x3c, 0, 0);
    int log = gui_focus;
    assert(gui_count == 2 && log_opens == 1 && token(log, "Parse successful.", 0x2f) &&
           !token(log, "Form1", 0x1f));
    replace_text(
        ed,
        "TRY\n a=NEW Form1()\n a.Bad()\nCATCH (Exception E)\n ? \"caught: \"+E.Message\nFINALLY\n a.Free()\nENDTRY\nCLASS Form1 OF FORM ENDCLASS");
    key(0x3c, 0, 0);
    assert(log_opens == 1 && gui_focus == log &&
           token(log, "caught: Unknown object method", 0x2f) && !token(log, "Form1", 0x1f));
    replace_text(ed, "TRY\n THROW \"bad\"\n FINALLY\n ? \"cleanup\"\n END");
    key(0x3c, 0, 0);
    assert(token(log, "Expected ENDTRY", 0x4f) && !token(log, "cleanup", 0x2f));
    replace_text(ed, "a=NEW Form1()\na.Open()\nCLASS Form1 OF FORM ENDCLASS");
    key(0x3c, 0, 0);
    assert(log_opens == 1 && token(log, "Form1", 0x1f) && token(log, "Parse successful.", 0x2f));
    replace_text(ed, "TRY\n THROW \"bad\"\n FINALLY\n ? \"cleanup\"\n ENDTRY");
    key(0x3c, 0, 0);
    assert(token(log, "cleanup", 0x4f) && token(log, "Runtime error at line 2:", 0x4f) &&
           token(log, "bad", 0x4f));
    free(clipboard);
    puts(
        "Stage148: forward classes, two passes, ENDTRY, nested exception handling, object lifetime, output and F2 integration OK");
    return 0;
}
