/* Named PRJ files through the Project Manager's actual pointer and key handlers. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void chooseProject(int mode, const char *path)
{
    tap242(PROJECT_FILE261, mode, 0);
    assert(dialog241 == EDITOR_SAVE252 && sf.loading == (mode == 0) && targetCat246 == 7);
    for (; *path; path++)
        send(MDI_KEY, *path, 0);
    send(MDI_KEY, 13, 0);
}

int main(void)
{
    send(0, 0, 0);
    assert(save_catalog241());
    assert(!fat_call(R54_MKDIR, "WORK       ", 0, 0, 0));
    chooseProject(1, "c:/work/first");
    assert(!dialog241 && equal(projectTitle247, "FIRST.PRJ"));
    assert(equal(projectBase259, "WORK       ") && !catalog[0].count);
    assert(link246(1, "WORK       /TEST    PRG"));
    TestFile *one = lookup("WORK       /FIRST   PRJ");
    assert(one && !memcmp(one->data, "DBIDE02", 7));
    unsigned sig = digest241(one->data, one->size);
    chooseProject(2, "c:/copy.prj");
    assert(!dialog241 && equal(projectName241, "COPY    PRJ"));
    assert(equal(projectBase259, "WORK       ") && catalog[1].count == 1);
    assert(link246(0, "WORK       /EXTRA   WFM"));
    assert(digest241(one->data, one->size) == sig);
    chooseProject(0, "work/first");
    assert(!dialog241 && !catalog[0].count && equal(chosen241(1), "WORK       /TEST    PRG"));
    chooseProject(0, "c:/copy");
    assert(!dialog241 && catalog[0].count && equal(chosen241(0), "WORK       /EXTRA   WFM"));
    chooseProject(1, "copy");
    assert(dialog241 && catalog[0].count && strstr(sf.note, "exists"));
    send(MDI_KEY, 27, 0);
    diskFull = 1;
    chooseProject(1, "c:/work/nospace");
    assert(dialog241 && equal(projectTitle247, "COPY.PRJ") && catalog[0].count);
    assert(!lookup("WORK       /NOSPACE PRJ"));
    send(MDI_KEY, 27, 0);
    diskFull = 0;
    one->data[0] ^= 1;
    chooseProject(0, "work/first");
    assert(dialog241 && equal(projectTitle247, "COPY.PRJ") && catalog[0].count);
    send(MDI_KEY, 27, 0);
    assert(changeBase259(""));
    chooseProject(0, "dbide");
    assert(dialog241 && pendingProject261 && equal(projectTitle247, "COPY.PRJ"));
    send(MDI_KEY, 27, 0);
    send(MDI_KEY, 19, 0);
    assert(!pendingProject261);
    readOnly = 1;
    chooseProject(0, "dbide");
    assert(!dialog241 && equal(projectTitle247, "DBIDE.PRJ") && catalog[2].count);
    puts("Project 261: named projects, separate lists, rollback and read-only open OK");
    return 0;
}
