#ifdef TEST_GUI265
#define FIXTURE_ONLY243
#include "dbf242_host.c"
static void load265(const char *src)
{
    replace243(0,edit241.n,(const unsigned char *)src,strlen(src));
    code243.anchor = edit241.pos = 0;
    send(1,748,522);
}
static int style265(const char *name)
{
    const char *data = (const char *)edit241.data;
    const char *p = strstr(data,name);
    assert(p);
    return attrs246[p-data];
}
static int gray265(const char *name)
{
    for (unsigned i = 0; i < packet.count; ++i)
    {
        draw240 d = packet.items[i];
        if ((d.style & 0x4000) && d.color == CODE_GRAY265 && !(d.style & 0x8000) &&
            strstr(packet.text+(d.style & 0x3fff)-4,name)) return 1;
    }
    return 0;
}
#else
#define main text_fixture265
#include "dbasec144_host.c"
#undef main
static int editor265;
static void load265(const char *src)
{
    gui_edit_action141(editor265,GUI_ED_ALL);
    assert(RedeClipboardSet(src,strlen(src)));
    gui_edit_action141(editor265,GUI_ED_PASTE);
}
static int gray265(const char *name) { return token(editor265,name,0x17); }
#endif

int main(int argc, char **argv)
{
    assert(argc==2);
    char sample[1024]={0};
    FILE *f=fopen(argv[1],"rb");
    assert(f && fread(sample,1,sizeof sample,f)>0 && feof(f) && !ferror(f));
    fclose(f);
#ifdef TEST_GUI265
    send(0,0,0);
    new_doc246(1);
    assert(document246(active));
#else
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT,'C',0,""));
    editor265=gui_focus;
#endif
    load265(sample);
    assert(gray265("Inactive in both"));
    assert(!gray265("Common code"));
#ifdef TEST_GUI265
    assert(gray265("dBASE Text") && !gray265("WIN32 branch"));
    assert(style265("DOS32 branch")==CODE_INACTIVE265);
    assert(style265("Common code")==CODE_PLAIN243);
    replace243(7,12,(const unsigned char *)"DOS32",5);
    assert(style265("ReactOS DE GUI")==CODE_INACTIVE265);
    assert(style265("dBASE Text")==CODE_PLAIN243);
    replay246(0);
    assert(style265("ReactOS DE GUI")==CODE_PLAIN243);
    replay246(1);
    assert(style265("ReactOS DE GUI")==CODE_INACTIVE265);
    load265("#ifdef DOS32\r\n\r\n#else\r\nDO active\r\n#endif");
    replace243(starts246[1],starts246[1],(const unsigned char *)"DO hidden",9);
    assert(style265("DO hidden")==CODE_INACTIVE265 && style265("DO active")==CODE_CALL249);
#else
    assert(gray265("WIN32 branch") && token(editor265,"DOS32 branch",0x1e));
    assert(token(editor265,"Common code",0x1e));
#endif
    load265("  #iFdEf Absent // test\r\n#define LEAK\r\nDO hidden WITH 1\r\n"
            "#else\r\n#define FLAG 0\r\n#endif\r\n#ifdef flag\r\n"
            "/*\r\n#else\r\n*/\r\nDO visible WITH '#endif'\r\n#endif\r\n"
            "#undef flag\r\n#ifdef LEAK\r\nwrong1\r\n#endif\r\n#ifdef FLAG\r\nwrong2\r\n#endif");
#ifdef TEST_GUI265
    assert(style265("DO hidden")==CODE_INACTIVE265 && style265("DO visible")==CODE_CALL249);
    assert(style265("wrong1")==CODE_INACTIVE265 && style265("wrong2")==CODE_INACTIVE265);
#else
    assert(token(editor265,"DO",0) && gray265("wrong1") && gray265("wrong2"));
#endif
    load265("#ifdef MISSING\nouter\n#ifdef WIN32\na\n#else\nb\n#endif\n#else\nshown\n#endif");
    assert(gray265("outer") && !gray265("shown"));
#ifdef TEST_GUI265
    assert(style265("a\n")==CODE_INACTIVE265 && style265("b\n")==CODE_INACTIVE265);
#else
    gui_edit_action141(editor265,GUI_ED_UNDO);
    key(0x4f,0,2); /* Drop the restored selection so syntax colours are visible. */
    assert(gray265("wrong2"));
    gui_edit_action141(editor265,GUI_ED_REDO);
    assert(gray265("outer"));
#endif
    /* The first 32 levels are all open above the visible text viewport. */
    char deep[2048] = "#ifdef MISSING\n";
    for (int i=1; i<32; ++i) strcat(deep,"#ifndef MISSING\n");
    strcat(deep,"depth32\n#else\ninnerelse\n#endif\n");
    for (int i=1; i<32; ++i) strcat(deep,"#endif\n");
    strcat(deep,"afterend");
    load265(deep);
#ifdef TEST_GUI265
    assert(style265("depth32")==CODE_INACTIVE265);
    assert(style265("innerelse")==CODE_INACTIVE265);
    assert(style265("afterend")==CODE_PLAIN243);
    /* Changing one directive only must refresh all subsequent rows. */
    replace243(7,14,(const unsigned char *)"WIN32",5);
    assert(style265("depth32")==CODE_PLAIN243);
    assert(style265("innerelse")==CODE_INACTIVE265);
    assert(style265("afterend")==CODE_PLAIN243);
#else
    assert(token(editor265,"afterend",0x1e));
    for (int i=0; i<35; ++i) key(0x48,0,2);
    assert(gray265("depth32") && gray265("innerelse"));
#endif
    puts("Nested inactive code, 32 levels, macro scope and live edits OK");
    return 0;
}
