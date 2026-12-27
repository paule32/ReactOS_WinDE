/* Named PRJ files through the Project Manager's actual pointer and key handlers. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static int chooseProject(int mode,const char *path)
{
    tap242(PROJECT_FILE261,mode,0);
    assert(!dialog241 && ide_picker365.mode && requested365.drives==IDE_DRIVE_C365);
    if (!mode) {
        open_dialog_file365('C',path);
        return 1;
    }
    if (mode==1) {
        assert(ide_picker365.mode==IDE_NEW_PROJECT366 &&
               equal(requested365.choices.caption,"New Project") &&
               equal(requested365.choices.filename,"PROJECT1.PRJ"));
    } else {
        assert(ide_picker365.mode==IDE_SAVE_PROJECT365 &&
               (requested365.flags&REDE_FILE_CREATE_DIR366));
    }
    return save_dialog_file365(path);
}

int main(void)
{
    send(0, 0, 0);
    assert(save_catalog241());
    assert(!fat_call(R54_MKDIR, "WORK       ", 0, 0, 0));
    assert(chooseProject(1,"WORK       /FIRST   PRJ"));
    assert(!dialog241 && equal(projectTitle247, "FIRST.PRJ"));
    assert(equal(projectBase259, "WORK       ") && !catalog[0].count);
    assert(link246(1, "WORK       /TEST    PRG"));
    TestFile *one = lookup("WORK       /FIRST   PRJ");
    assert(one && !memcmp(one->data, "DBIDE02", 7));
    unsigned sig = digest241(one->data, one->size);
    assert(chooseProject(2,"COPY    PRJ"));
    assert(!dialog241 && equal(projectName241, "COPY    PRJ"));
    assert(equal(projectBase259, "WORK       ") && catalog[1].count == 1);
    assert(link246(0, "WORK       /EXTRA   WFM"));
    assert(digest241(one->data, one->size) == sig);
    chooseProject(0,"WORK       /FIRST   PRJ");
    assert(!dialog241 && !catalog[0].count && equal(chosen241(1), "WORK       /TEST    PRG"));
    chooseProject(0,"COPY    PRJ");
    assert(!dialog241 && catalog[0].count && equal(chosen241(0), "WORK       /EXTRA   WFM"));
    assert(!chooseProject(1,"COPY    PRJ"));
    assert(ide_picker365.mode && catalog[0].count && strstr(published365.error,"exists"));
    cancel_dialog365();
    diskFull = 1;
    assert(!chooseProject(1,"WORK       /NOSPACE PRJ"));
    assert(ide_picker365.mode && equal(projectTitle247,"COPY.PRJ") && catalog[0].count);
    assert(!lookup("WORK       /NOSPACE PRJ"));
    cancel_dialog365();
    diskFull = 0;
    one->data[0] ^= 1;
    chooseProject(0,"WORK       /FIRST   PRJ");
    assert(!ide_picker365.mode && equal(projectTitle247, "COPY.PRJ") && catalog[0].count &&
           strstr(message,"Invalid"));
    assert(changeBase259(""));
    chooseProject(0,"DBIDE   PRJ");
    assert(!ide_picker365.mode && pendingProject261 && equal(projectTitle247, "COPY.PRJ") &&
           strstr(message,"Save the current project"));
    send(MDI_KEY, 19, 0);
    assert(!pendingProject261);
    readOnly = 1;
    chooseProject(0,"DBIDE   PRJ");
    assert(!dialog241 && equal(projectTitle247, "DBIDE.PRJ") && catalog[2].count);
    puts("Project 366: shared New/Open/Save As, project contents, rollback and read-only open OK");
    return 0;
}
