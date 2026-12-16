/* Exercise the same source through the Project Manager and text editor. */
#ifdef REDE_DBASEW262
#define main large_source262
#include "dbasew262_host.c"
#undef main
#else
#define main text_editor218
#include "dbasec144_host.c"
#undef main
static void run264(int ed, const char *src)
{
    gui_raise(ed);
    gui_edit_action141(ed, GUI_ED_ALL);
    assert(RedeClipboardSet(src, strlen(src)));
    gui_edit_action141(ed, GUI_ED_PASTE);
    key(0x3c, 0, 0);
}
#endif

static const char check264[] =
    "#if defined(win32) && defined(dos32)\n#error Both active\n#endif\n"
    "#ifndef Dos32\n"
    "#if WIN32 == 1 && defined(WIN32)\n? 'gui-target'\n#else\n#error Missing GUI macro\n#endif\n"
    "#else\n"
    "#if DOS32 == 1 && !defined(WIN32)\n? 'text-target'\n#else\n#error Missing text macro\n#endif\n"
    "#endif\n";
static const char nested264[] = "#include \"big.inc\"\nDO child\n";

int main(int argc, char **argv)
{
    char source264[1024] = {0};
    assert(argc == 2);
    FILE *f = fopen(argv[1], "rb");
    assert(f && fread(source264, 1, sizeof source264, f) > 0 && feof(f) && !ferror(f));
    fclose(f);
#ifdef REDE_DBASEW262
    mallopt(M_MMAP_MAX, 0);
    files262[0] = source264;
    start(0, 0);
    assert(call.lines == 2 && !strcmp(call.output[0],"ReactOS DE GUI") &&
           !strcmp(call.output[1],"WIN32"));
    files262[1] = nested264;
    files262[2] = files262[3] = check264;
    start(1, 0);
    assert(call.lines == 2 && !strcmp(call.output[0],"gui-target") &&
           !strcmp(call.output[1],"gui-target"));
    db_dispose262(&vm);
    pp_dispose262(&project_pp248);
    puts("DBASEW: WIN32 in PRG, WFM, include and DO OK");
#else
    mock_init122();
    textui_init();
    assert(mock_file122("BIG     INC",check264));
    assert(mock_file122("CHILD   PRG",check264));
    assert(gui_launch(GUI_EDIT,'C',0,""));
    int ed = gui_focus;
    run264(ed,source264);
    int slot = gui_focus;
    assert(token(slot,"dBASE Text",0x2f) && token(slot,"DOS32",0x2f));
    assert(!token(slot,"ReactOS DE GUI",0x2f) && !token(slot,"WIN32",0x2f));
    run264(ed,nested264);
    assert(token(slot,"text-target",0x2f) && !token(slot,"gui-target",0x2f));
    assert(!token(slot,"error",0x4f));
    run264(ed,"? RunScript(\"child.prg\")\n");
    assert(token(slot,"text-target",0x2f) && !token(slot,"gui-target",0x2f));
    puts("DBASEC: DOS32 in editor, include, DO and RunScript OK");
#endif
    return 0;
}
