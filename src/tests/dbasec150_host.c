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
int main(void)
{
    run("TRY\n THROW NEW Exception(\"Error 123\")\n ? 'unreachable'\nCATCH (DivideByZeroException E)\n ? 'wrong'\nCATCH (Exception E)\n ? E.ClassName + ': ' + E.Message\nFINALLY\n ? 'cleanup'\nENDTRY");
    assert(p.output_count == 2);
    out(0, "Exception: Error 123");
    out(1, "cleanup");
    run("zero=3-3\nTRY\n x=12/zero\n ? 'unreachable'\nCATCH (DivideByZeroException E)\n ? E.ClassName\n ? E.Message\nCATCH (Exception E)\n ? 'wrong'\nFINALLY\n ? 'cleanup'\nENDTRY\n? 2+3*4\n? (2+3)*4\n? -7/2");
    assert(p.output_count == 6);
    out(0, "DivideByZeroException");
    out(1, "Division by zero");
    out(2, "cleanup");
    out(3, "14");
    out(4, "20");
    out(5, "-3");
    run("TRY\n THROW NEW ChildError('child')\nCATCH (DivideByZeroException E)\n ? E.ClassName + ': ' + E.Message\nCATCH (Exception E)\n ? 'wrong'\nENDTRY\nCLASS ChildError OF ParentError ENDCLASS\nCLASS ParentError OF DivideByZeroException ENDCLASS");
    out(0, "ChildError: child");
    assert(p.output_count == 1);
    run("TRY\n ? 1/0\nCATCH (Exception E)\n ? E.ClassName\nCATCH (DivideByZeroException E)\n ? 'wrong'\nENDTRY");
    out(0, "DivideByZeroException");
    assert(p.output_count == 1);
    run("TRY\n TRY\n ? 1/0\n CATCH (OverflowException E)\n ? 'wrong'\n FINALLY\n ? 'inner cleanup'\n ENDTRY\nCATCH (DivideByZeroException E)\n ? E.Message\nFINALLY\n ? 'outer cleanup'\nENDTRY");
    assert(p.output_count == 3);
    out(0, "inner cleanup");
    out(1, "Division by zero");
    out(2, "outer cleanup");
    run("TRY\n TRY\n THROW NEW Exception('original')\n CATCH (Exception E)\n ? 1/0\n CATCH (DivideByZeroException E)\n ? 'wrong'\n FINALLY\n ? 'cleanup'\n ENDTRY\nCATCH (DivideByZeroException E)\n ? E.ClassName\nENDTRY");
    assert(p.output_count == 2);
    out(0, "cleanup");
    out(1, "DivideByZeroException");
    run("TRY\n ? 2147483647+1\nCATCH (OverflowException E)\n ? E.ClassName\nENDTRY\nTRY\n ? 'x'/2\nCATCH (TypeException E)\n ? E.ClassName\nENDTRY\nTRY\n THROW NEW DivideByZeroException()\nCATCH (Exception E)\n ? E.Message\nENDTRY");
    assert(p.output_count == 3);
    out(0, "OverflowException");
    out(1, "TypeException");
    out(2, "DivideByZeroException");
    run("TRY\n ? 'success'\nCATCH (Exception E)\n ? 'wrong'\nCATCH (DivideByZeroException E)\n ? 'wrong'\nFINALLY\n ? 'finally'\nENDTRY");
    assert(p.output_count == 2);
    out(0, "success");
    out(1, "finally");
    assert(parse("? 1/0"));
    assert(db_execute(&p) == DB_FAILED && p.runtime_type == DB_DIV_ZERO && p.runtime_line == 1 &&
           !strcmp(p.runtime_error, "Division by zero"));
    assert(!parse("THROW NEW FORM('bad')"));
    assert(!parse("TRY ? 0 CATCH (FORM E) ? E.Message ENDTRY"));
    assert(!parse("THROW NEW Missing('bad')"));
    assert(parse(
        "TRY\n ? 1/0\nCATCH (DivideByZeroException E)\n f=NEW FORM()\n f.ReadModal()\n ? E.ClassName + ': ' + E.Message\nFINALLY\n f.Free()\nENDTRY"));
    assert(db_execute(&p) == DB_WAIT_MODAL && !p.output_count);
    assert(db_resume_modal(&p, 0) == DB_DONE && !p.objects[0].active);
    out(0, "DivideByZeroException: Division by zero");
    assert(parse("TRY\n ? 1/0\nFINALLY\n f=NEW FORM()\n f.ReadModal()\n f.Free()\nENDTRY"));
    assert(db_execute(&p) == DB_WAIT_MODAL);
    assert(db_resume_modal(&p, 0) == DB_FAILED && p.runtime_type == DB_DIV_ZERO);
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int ed = gui_focus;
    replace_text(ed, "TRY\n ? 1/0\nCATCH (DivideByZeroException E)\n ? E.Message\nENDTRY");
    key(0x3c, 0, 0);
    int log = gui_focus;
    assert(token(log, "Division by zero", 0x2f));
    replace_text(ed, "? 1/0");
    key(0x3c, 0, 0);
    assert(token(log, "Division by zero", 0x4f) && token(log, "DivideByZeroException", 0x4f));
    free(clipboard);
    puts(
        "Stage150: typed THROW, ordered CATCH, inherited exception classes, integer division, unwind, modal continuation and GUI colors OK");
    return 0;
}
