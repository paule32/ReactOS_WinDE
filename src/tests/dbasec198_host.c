#define main stage144_main
#include "dbasec144_host.c"
#undef main
static db_program p198;
static void parse198(const char *src)
{
    if (!db_parse(&p198, (const unsigned char *)src, strlen(src)))
        fprintf(stderr, "Parse line %u: %s\n", p198.error_line, p198.error);
    assert(!p198.error);
}
static void run198(const char *src)
{
    parse198(src);
    int rc = db_execute(&p198);
    if (rc != DB_DONE) fprintf(stderr, "Runtime line %u: %s\n", p198.runtime_line, p198.runtime_message);
    assert(rc == DB_DONE);
    assert(!p198.exec.local_count);
}
static void output198(unsigned i, const char *s)
{
    assert(i < p198.output_count && !strcmp(p198.output[i], s));
}
static void document198(int slot, const char *expected)
{
    gui_begin(slot, GUI_SOURCE);
    assert(gui_reply(slot) && gui_request.search_result == 1);
    assert(gui_request.cliplen == strlen(expected));
    assert(!memcmp(gui_request.clip, expected, strlen(expected)));
}
static void clip198(const char *expected)
{
    assert(clipboard_size == strlen(expected) && !memcmp(clipboard, expected, clipboard_size));
}
int main(void)
{
    parse198("TRY\n TRY\n LOCAL b b=32\n ENDTRY\n b=21\nENDTRY");
    assert(db_execute(&p198) == DB_FAILED && p198.runtime_line == 5);
    assert(strstr(p198.runtime_message, "LOCAL variable is outside its scope"));
    assert(!p198.exec.local_count);
    parse198("TRY; LOCAL b; b=NEW FORM(); ENDTRY; b.Free()");
    assert(db_execute(&p198)==DB_FAILED && strstr(p198.runtime_message,"outside its scope"));
    run198("LOCAL a,b,c; a=1; b=2; c=3; TRY; LOCAL B; b=32; ? b; ? a+c; ENDTRY; ? b");
    output198(0,"32"); output198(1,"4"); output198(2,"2");
    run198("LOCAL x; x=5; IF x<3; ? 'wrong'; ELSE; LOCAL x; x=7; ? x; ENDIF; ? x");
    output198(0,"7"); output198(1,"5");
    run198("TRY; LOCAL o; o=NEW FORM(); o.Text='local object'; ? o.Text; FINALLY; o.Free(); ENDTRY");
    output198(0,"local object"); assert(!p198.objects[0].active);
    run198("TRY; TRY; LOCAL b; b=32; THROW 'inner'; ENDTRY; CATCH (Exception E); ? E.Message; TRY; b=21; CATCH (Exception E); ? E.Message; ENDTRY; ENDTRY");
    output198(0,"inner"); assert(strstr(p198.output[1],"LOCAL variable is outside its scope"));
    run198("walk(5); PROCEDURE walk(n); LOCAL a,b,c; a=n; b=n+1; c=a+b; IF n>0; walk(n-1); ENDIF; ? a; ? c; RETURN");
    assert(p198.output_count == 12);
    for (unsigned i=0;i<6;i++) { assert(p198.output[i*2][0]==(char)('0'+i)); }
    output198(1,"1"); output198(11,"11");
    run198("walk(11); PROCEDURE walk(n); LOCAL a; a=n; IF n>0; walk(n-1); ENDIF; ? a; RETURN");
    assert(p198.output_count==12); output198(0,"0"); output198(11,"11");
    run198("TRY; walk(256); CATCH (Exception E); ? E.Message; ENDTRY; PROCEDURE walk(n); LOCAL a; a=n; IF n>0; walk(n-1); ENDIF; RETURN");
    assert(strstr(p198.output[0],"recursion limit"));
    run198("f=NEW F1(); f.Walk(3); CLASS F1 OF FORM; PUBLIC Count=99; PROCEDURE Walk(n); LOCAL Count; Count=n; IF n>0; THIS.Walk(n-1); ENDIF; ? Count; ? THIS.Count; RETURN; ENDCLASS");
    output198(0,"0"); output198(1,"99"); output198(6,"3"); output198(7,"99");
    parse198("TRY; LOCAL f; f=NEW FORM(); f.ReadModal(); FINALLY; f.Free(); ENDTRY");
    assert(db_execute(&p198)==DB_WAIT_MODAL && p198.exec.local_count==1);
    assert(db_resume_modal(&p198,0)==DB_DONE && !p198.objects[0].active && !p198.exec.local_count);
    assert(!db_parse(&p198,(const unsigned char *)"LOCAL a,a",9));
    mock_init122(); textui_init();
    assert(gui_launch(GUI_EDIT,'C',0,""));
    int slot=gui_focus;
    assert(RedeClipboardSet("abc\ndef\nghi",11));
    gui_edit_action141(slot,GUI_ED_PASTE);
    key(0x47,0,2); /* home, line 3 */
    key(0x48,0,2); key(0x48,0,2); /* beginning of first line */
    key(0x4d,0,10); key(0x4d,0,10);
    assert(gui_views[slot].editor_flags & GUI_EDIT_SELECTED);
    key(0x52,0,0x22); clip198("ab"); document198(slot,"abc\ndef\nghi");
    key(0x4d,0,2); /* collapse selection at end */
    key(0x52,0,10); document198(slot,"ababc\ndef\nghi");
    key(0x4b,0,10); key(0x4b,0,10); /* select pasted ab */
    assert(RedeClipboardSet("XY",2));
    key(0x52,0,10); document198(slot,"abXYc\ndef\nghi");
    assert(!(gui_views[slot].editor_flags & GUI_EDIT_SELECTED));
    key(0x47,0,2); key(0x50,0,10); key(0x4d,0,10);
    key(0x52,0,0x22); clip198("abXYc\nd");
    key(0x48,0,10); key(0x52,0,0x22); clip198("a");
    /* UTF-8 character boundaries are preserved by Shift+Left/Right. */
    gui_edit_action141(slot,GUI_ED_ALL);
    assert(RedeClipboardSet("a\xc3\xa4z",4));
    key(0x52,0,10);
    key(0x4b,0,2); key(0x4b,0,10);
    key(0x52,0,0x22); clip198("\xc3\xa4");
    key(0x52,0,10); document198(slot,"a\xc3\xa4z");
    free(clipboard);
    puts("Stage198: scoped locals, recursion, exceptions, modal continuation and real EDIT keyboard clipboard OK");
    return 0;
}
