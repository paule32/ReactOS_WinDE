#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void menuSaveAs252(void)
{
    tap242(HEADER, 0, 0);
    tap242(MENUITEM, 3, 0);
    assert(dialog241 == EDITOR_SAVE252 && saveOwner252 == active);
}
static void addDir252(const char *path)
{
    TestFile *dir = lookup("");
    strcpy(dir->name, path);
    dir->dir = 1;
}
static void tapPoint252(int x, int y)
{
    at242(MDI_DOWN, x, y);
    at242(MDI_UP, x, y);
}
static void typeName252(const char *s)
{
    send(MDI_KEY, 1, 0);
    type242(s);
}
int main(void)
{
    const char *work = "WORK       ", *src = "WORK       /SRC        ";
    const char *target = "WORK       /SRC        /COPY    PRG";
    const char *other = "WORK       /BEFORE  PRG";
    addDir252(work);
    addDir252(src);
    assert(publish241(fatnames[1], code, sizeof code - 1, NULL, -1));
    assert(publish241(other, code, sizeof code - 1, NULL, -1));
    send(0, 0, 0);
    selected = 1;
    send(MDI_KEY, 0, 0x3c);
    assert(document246(active) && equal(edit241.path, fatnames[1]));
    int editor = active;
    typeName252("return 123");
    assert(edit241.dirty);
    menuSaveAs252();
    assert(sf.nt == 2 && sf.nf == 1 && equal(name, "PROGRAM1.PRG"));
    int x = sf.x, y = sf.y;
    at242(MDI_DOWN, x + 90, y + 11);
    at242(MDI_MOVE, x + 101, y + 19);
    at242(MDI_UP, x + 101, y + 19);
    assert(sf.x == x + 11 && sf.y == y + 8);
    tv_rect t = pane250(0);
    tapPoint252(t.x + 49, t.y + 32);
    assert(sf.cur == 1 && sf.nt == 3 && sf.nf == 1 && equal(sf.directory, "C:/WORK"));
    tv_rect icon = pane250(1);
    tapPoint252(icon.x + 20, icon.y + 18);
    assert(equal(name, "BEFORE.PRG"));
    send(MDI_KEY, 13, 0);
    assert(dialog241 && edit241.dirty && lookup(other)->size == sizeof code - 1);
    tapPoint252(t.x + 52, t.y + 52);
    assert(equal(sf.directory, "C:/WORK/SRC"));
    tv_rect box = input250();
    tapPoint252(box.x + 15, box.y + 8);
    typeName252("copy");
    diskFull = 1;
    send(MDI_KEY, 13, 0);
    assert(dialog241 && !lookup(target) && !lookup("WORK       /SRC        /DB241   TMP"));
    assert(equal(edit241.path, fatnames[1]) && edit241.dirty);
    diskFull = 0;
    tv_rect s = btn250(0);
    tapPoint252(s.x + 20, s.y + 9);
    assert(active == editor && !dialog241 && !edit241.dirty && equal(edit241.path, target));
    assert(position241(1, target) >= 0 && position241(1, fatnames[1]) >= 0);
    assert(lookup(target)->size == 10 && !memcmp(lookup(target)->data, "return 123", 10));
    typeName252("return 456");
    send(MDI_KEY, 19, 0);
    assert(!edit241.dirty && !memcmp(lookup(target)->data, "return 456", 10));
    assert(lookup(fatnames[1])->size == sizeof code - 1 &&
           !memcmp(lookup(fatnames[1])->data, code, sizeof code - 1));
    menuSaveAs252();
    assert(equal(sf.directory, "C:/WORK/SRC") && equal(name, "COPY.PRG"));
    tv_rect d = directoryBox252();
    tapPoint252(d.x + 20, d.y + 10);
    typeName252("c:/missing");
    send(MDI_KEY, 13, 0);
    assert(sf.editDir && dialog241 && equal(edit241.path, target));
    typeName252("c:\\work");
    send(MDI_KEY, 13, 0);
    assert(!sf.editDir && equal(sf.directory, "C:/WORK"));
    typeName252("invalid.wfm");
    send(MDI_KEY, 13, 0);
    assert(dialog241 && !lookup("WORK       /INVALID WFM"));
    typeName252("new.prg");
    send(MDI_KEY, 13, 0);
    assert(!dialog241 && lookup("WORK       /NEW     PRG"));
    menuSaveAs252();
    typeName252("C:/WORK/SRC/MORE.PRG");
    send(MDI_KEY, 13, 0);
    assert(!dialog241 && lookup("WORK       /SRC        /MORE    PRG"));
    typeName252("keep edits");
    menuSaveAs252();
    send(MDI_KEY, 27, 0);
    assert(!dialog241 && edit241.dirty && !strcmp((char *)edit241.data, "keep edits"));
    load_catalog241();
    assert(position241(1, target) >= 0 && position241(1, "WORK       /NEW     PRG") >= 0);
    puts(
        "Stage 252: F2/Save As, folder tree, typed paths, conflict, failed write, cancel, Ctrl+S and project reload OK");
}
