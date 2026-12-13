/* Exercise the actual editor -> SHELL32 -> DBASEC protocol, not a second interpreter. */
#define main stage144_main
#include "dbasec144_host.c"
#undef main
int main(void)
{
    const char *src =
        "a=3 IF a==2 ? 'nein' ELSE ? 'ja-stage200' ENDIF\n"
        "i=2 WHILE i=2 i++ ENDWHILE\n"
        "FOR i=1 TO 3 i+=0 ENDFOR\n"
        "foo(4,5)\n"
        "? 'Result: '+result()\n"
        "TRY THROW NEW Exception('stage200-exception') CATCH(Exception E) ? E.Message ENDTRY\n"
        "PROCEDURE foo(p1,p2) IF p1+p2==9 ? 'two-params-ok' ENDIF RETURN\n"
        "FUNCTION result RETURN 'function-ok'\n";
    mock_init122(); textui_init();
    assert(gui_launch(GUI_EDIT,'C',0,""));
    int ed=gui_focus;
    assert(RedeClipboardSet(src,strlen(src)));
    gui_edit_action141(ed,GUI_ED_PASTE);
    key(0x3c,0,0);
    int slot=gui_focus;
    assert(token(slot,"Parse successful.",0x2f));
    assert(token(slot,"ja-stage200",0x2f));
    assert(token(slot,"two-params-ok",0x2f));
    assert(token(slot,"Result: function-ok",0x2f));
    key(0x51,0,2); /* last protocol lines are below the six-row log window */
    assert(token(slot,"stage200-exception",0x2f));
    free(clipboard);
    puts("Stage200: EDIT.EXE -> SHELL32.EXE -> DBASEC.EXE protocol and new language OK");
    return 0;
}
