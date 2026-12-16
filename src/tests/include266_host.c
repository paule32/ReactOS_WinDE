#ifdef TEST_GUI266
#define FIXTURE_ONLY243
#include "dbf242_host.c"
static void put266(const char *path, const char *src)
{
    TestFile *f = lookup("");
    assert(f && strlen(src) < sizeof f->data);
    strcpy(f->name, path);
    strcpy((char *)f->data, src);
    f->size = strlen(src);
}
static void load266(const char *src)
{
    replace243(0, edit241.n, (const unsigned char *)src, strlen(src));
    code243.anchor = edit241.pos = 0;
    send(1, 748, 522);
}
static int gray266(const char *name)
{
    for (unsigned i = 0; i < packet.count; ++i)
    {
        draw240 d = packet.items[i];
        if ((d.style & 0x4000) && strstr(packet.text + (d.style & 0x3fff) - 4, name))
            return d.color == CODE_GRAY265;
    }
    fprintf(stderr, "Missing span %s\n", name);
    abort();
}
#else
#define main text_fixture266
#include "dbasec144_host.c"
#undef main
static int editor266;
static void put266(const char *path, const char *src)
{
    assert(mock_file122(path, src));
}
static void load266(const char *src)
{
    gui_edit_action141(editor266, GUI_ED_ALL);
    assert(RedeClipboardSet(src, strlen(src)));
    gui_edit_action141(editor266, GUI_ED_PASTE);
}
static int gray266(const char *name)
{
    assert(token(editor266, name, -1));
    return token(editor266, name, 0x17);
}
#endif
#define ROOT266 "WORK       /"
#define INC266 ROOT266 "INC        /"
static void fixture266(const char *path, const char *file)
{
    char buf[2048] = {0};
    FILE *f = fopen(file, "rb");
    assert(f && fread(buf, 1, sizeof buf, f) > 0 && feof(f) && !ferror(f));
    fclose(f);
    put266(path, buf);
}
int main(int argc, char **argv)
{
    assert(argc == 5);
#ifdef TEST_GUI266
    send(0, 0, 0);
    put266("WORK       ", "");
    lookup("WORK       ")->dir = 1;
    put266(ROOT266 "INC        ", "");
    lookup(ROOT266 "INC        ")->dir = 1;
    put266(INC266 "SUB        ", "");
    lookup(INC266 "SUB        ")->dir = 1;
#else
    mock_init122();
    textui_init();
    assert(mock_mkdir122("WORK       "));
    assert(mock_mkdir122(ROOT266 "INC        "));
    assert(mock_mkdir122(INC266 "SUB        "));
#endif
    fixture266(ROOT266 "MAIN    PRG", argv[1]);
    fixture266(INC266 "CONFIG  INC", argv[2]);
    fixture266(INC266 "SUB        /FLAGS   INC", argv[3]);
    fixture266(INC266 "SHARED  INC", argv[4]);
    put266(ROOT266 "A       INC",
           "\xef\xbb\xbf#ifndef A_GUARD\r\n#define A_GUARD\r\n#include \"b.inc\"\r\n#endif");
    put266(ROOT266 "B       INC", "/*\n#define FAKE\n*/\n#include \"a.inc\"\n#define LOOP_DONE\n");
    put266(ROOT266 "REPEAT  INC",
           "#ifdef SECOND\n#define SECOND_OK\n#else\n#define FIRST_OK\n#endif\n");
    put266(ROOT266 "OFF     INC", "#define LEAK\n");
#ifdef TEST_GUI266
    open_doc246(1, ROOT266 "MAIN    PRG", 0);
    send(1, 748, 522);
    assert(edit241.sources.count == 3);
    const char *program = (const char *)edit241.data;
    const char *level = strstr(program, "LEVEL");
    assert(level && attrs246[level - program] == CODE_PLAIN243);
    assert(!gray266("ReactOS DE GUI") && gray266("dBASE Text"));
#else
    assert(gui_launch(GUI_EDIT, 'C', 0, ROOT266 "MAIN    PRG"));
    editor266 = gui_focus;
    assert(token(editor266, "LEVEL", 0x1e));
    assert(gray266("ReactOS DE GUI") && !gray266("dBASE Text"));
#endif
    assert(!gray266("Nested includes loaded") && gray266("Missing configuration"));
    load266("#ifdef READY\nprior\n#endif\n#define PROJECT\n#include \"inc/config.inc\"\n"
            "#ifdef PROJECT\noldname\n#endif\n#ifdef READY\nafterinc\n#endif\n");
    assert(gray266("prior") && gray266("oldname") && !gray266("afterinc"));
    load266("#include \"a.inc\"\n#ifndef LOOP_DONE\nbadcycle\n#endif\n"
            "#ifdef MISSING\n#include \"off.inc\"\n#endif\n#ifdef LEAK\nbadleak\n#endif\n"
            "#ifdef FAKE\nbadcomment\n#endif\n");
    assert(gray266("badcycle") && gray266("badleak") && gray266("badcomment"));
#ifdef TEST_GUI266
    assert(edit241.sources.count == 2);
#endif
    load266("#include \"repeat.inc\"\n#define SECOND\n#include \"repeat.inc\"\n"
            "#if defined(FIRST_OK) && defined(SECOND_OK)\nrepeated\n#else\nbadrepeat\n#endif");
    assert(!gray266("repeated") && gray266("badrepeat"));
    load266("#include \"late.inc\"\n#ifdef LATE\nlatefound\n#else\nlateabsent\n#endif");
    assert(gray266("latefound") && !gray266("lateabsent"));
    put266(ROOT266 "LATE    INC", "#define LATE\n");
#ifdef TEST_GUI266
    int pos = edit241.pos, dirty = edit241.dirty;
    send(MDI_KEY, 18, 0x2013);
    assert(edit241.pos == pos && edit241.dirty == dirty);
#else
    key(0x13, 18, 32);
#endif
    assert(!gray266("latefound") && gray266("lateabsent"));
    load266("#ifdef LATE\nstale\n#endif\n");
    assert(gray266("stale"));
#ifdef TEST_GUI266
    assert(!edit241.sources.count);
    release247(slot246);
#endif
    puts("Nested preview: paths, macros, guards, disabled branches, refresh and isolation OK");
    return 0;
}
