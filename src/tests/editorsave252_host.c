/* Exercise the IDE against the shared dialog event contract and real IDE writers. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void menuSaveAs252(void)
{
    tap242(HEADER,0,0);
    tap242(MENUITEM,3,0);
    assert(ide_picker365.mode && !dialog241 && ide_picker365.owner==active);
}

int main(void)
{
    const char *work="WORK       ", *target="WORK       /COPY    PRG";
    const char *original="WORK       /SOURCE  PRG";
    assert(fat_call(R54_MKDIR,work,0,0,0)==0);
    assert(publish241(original,code,sizeof code-1,0,-1));
    send(0,0,0);

    send(MDI_KEY,15,0);
    assert(!dialog241 && ide_picker365.mode==IDE_OPEN365 && requested365.cd_root[0]);
    assert(!strcmp(requested365.choices.extensions[1],"PRG") &&
           !strcmp(requested365.extra_extensions[3],"PRJ"));
    open_dialog_file365('C',original);
    assert(document246(active) && equal(edit241.path,original));
    int editor=active;
    send(MDI_KEY,1,0);
    type242("return 123");
    assert(edit241.dirty);

    menuSaveAs252();
    assert(equal(requested365.choices.filename,"SOURCE.PRG") &&
           equal(requested365.initial_file.path,original) &&
           requested365.flags==(REDE_FILE_NEW_ONLY365|REDE_FILE_OWNER_WRITES365));
    send(MDI_KEY,'x',0);
    assert(edit241.n==10);
    cancel_dialog365();
    assert(edit241.dirty && equal(edit241.path,original));

    menuSaveAs252();
    assert(!save_dialog_file365(original) && edit241.dirty);
    assert(!save_dialog_file365("WORK       /WRONG   WFM") && edit241.dirty);
    diskFull=1;
    assert(!save_dialog_file365(target) && !lookup(target) && edit241.dirty);
    diskFull=0;
    assert(save_dialog_file365(target));
    assert(active==editor && !edit241.dirty && equal(edit241.path,target) && !ide_picker365.mode);
    assert(lookup(target)->size==10 && !memcmp(lookup(target)->data,"return 123",10));
    assert(lookup(original)->size==sizeof code-1 && position241(1,target)>=0);

    assert(changeBase259(work) && save_catalog241());
    reveal(PROJECT);
    send(1,748,522);
    tap242(PROJECT_FILE261,2,0);
    assert(ide_picker365.mode==IDE_SAVE_PROJECT365 &&
           !strcmp(requested365.choices.extensions[0],"PRJ"));
    assert(save_dialog_file365("COPY    PRJ"));
    assert(equal(projectName241,"COPY    PRJ") && equal(projectBase259,work));
    assert(lookup("COPY    PRJ") && !memcmp(lookup("COPY    PRJ")->data,"DBIDE02",7));
    tap242(PROJECT_FILE261,0,0);
    assert(ide_picker365.mode==IDE_OPEN_PROJECT365 && requested365.drives==IDE_DRIVE_C365);
    open_dialog_file365('C',"DBIDE   PRJ");
    assert(equal(projectName241,"DBIDE   PRJ") && equal(projectBase259,work) &&
           position241(1,"WORK       /WORK       /COPY    PRG")>=0);

    new_doc246(2);
    assert(active==DESIGN);
    add_field();
    set_type(table.fields+1,'M');
    save_as246();
    assert(ide_picker365.mode==IDE_SAVE365 && requested365.drives==IDE_DRIVE_C365);
    picked365=(REDE_OPENFILE_RESULTA){.drive='C',.path="WORK       /MEMOS   DBF"};
    unsigned reports=reports365;
    send(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(ide_picker365.dbf_pending && save242.phase && reports365==reports);
    diskFull=1;
    for (unsigned i=0;i<400 && reports==reports365;++i)
        send(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(reports365==reports+1 && published365.error[0] && ide_picker365.mode &&
           !lookup(picked365.path) && !lookup("WORK       /DB242   TMP") && table.dirty);
    diskFull=0;
    assert(save_dialog_file365("WORK       /MEMOS   DBF"));
    assert(!table.dirty && lookup("WORK       /MEMOS   DBF") &&
           lookup("WORK       /MEMOS   DBT") && position241(2,"WORK       /MEMOS   DBF")>=0);

    new_doc246(1);
    assert(document246(active) && edit241.fresh);
    int unsaved=active;
    close_child(unsaved);
    answer246(1);
    assert(ide_picker365.mode==IDE_SAVE365 && ide_picker365.after==SAVE_CLOSE259);
    cancel_dialog365();
    assert(children[unsaved].state && edit241.dirty);
    close_child(unsaved);
    answer246(1);
    assert(save_dialog_file365("WORK       /CLOSED  PRG") && !children[unsaved].state);
    puts("Project 365: shared IDE dialogs, project base, unused destinations, DBF/DBT retry, and save-before-close OK");
}
