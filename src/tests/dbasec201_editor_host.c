/* Exercise the actual editor -> SHELL32 -> DBASEC host protocol. */
#define main stage144_main
#include "dbasec144_host.c"
#undef main
int main(void)
{
    const char *src =
        "o=NEW Child() o.Value=41\n"
        "?? 'value=' ?? o.F(1) ?? ' overload=' ?? o.F(2,3)\n"
        "s=NEW STRING('hello') s.Append(' world') ? s.Upper()\n"
        "FOR i=1 TO 10 IF i==2 BREAK ENDIF ENDFOR ? 'break=' ?? i\n"
        "CLASS Base OF TObject\n PRIVATE n=0\n PUBLIC PROPERTY Value READ n WRITE n\n"
        " PROTECTED FUNCTION F(a) RETURN a+THIS.Value\n ENDCLASS\n"
        "CLASS Child OF Base\n PUBLIC FUNCTION F(a) RETURN super().F(a)\n"
        " PUBLIC FUNCTION F(a,b) RETURN a+b\n ENDCLASS\n";
    mock_init122(); textui_init();
    assert(gui_launch(GUI_EDIT,'C',0,""));
    int ed=gui_focus;
    assert(RedeClipboardSet(src,strlen(src)));
    gui_edit_action141(ed,GUI_ED_PASTE);
    key(0x3c,0,0);
    int slot=gui_focus;
    assert(token(slot,"Parse successful.",0x2f));
    assert(token(slot,"value=42 overload=5",0x2f));
    assert(token(slot,"HELLO WORLD",0x2f));
    assert(token(slot,"break=2",0x2f));
    free(clipboard);
    puts("Stage201: editor -> SHELL32 -> DBASEC language and output OK");
    return 0;
}
