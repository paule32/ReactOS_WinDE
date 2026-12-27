/* Exercise the same panel messages and packed FAT paths used by DBIDE. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void enter259(void)
{
    send(MDI_KEY, 13, 0);
}
static void save259(void)
{
    send(MDI_KEY, 19, 0x201f);
}
static void directory259(const char *s)
{
    TestFile *dir = lookup("");
    strcpy(dir->name, s);
    dir->dir = 1;
}
static void select259(void)
{
    int x = edit241.ox, y = edit241.oy + 6;
    at242(MDI_DOWN, x + 8, y);
    assert(selecting259 == active && packet.panel.focus && code243.anchor == 1);
    at242(MDI_MOVE, x + 40, y);
    assert(edit241.pos == 5);
    send(MDI_KEY, 0, 0x2052);
    assert(packet.panel.focus && packet.panel.automatic == 4 &&
           !memcmp(packet.panel.lines, "bcde", 4));
    send(MDI_WHEEL, -1, 0x53454c39);
    assert(edit241.top == 3 && edit241.pos == starts246[3] + 5 && code243.anchor == 1);
    send(MDI_WHEEL, -9, 0x53454c39);
    assert(edit241.top > edit241.rows && edit241.pos == starts246[edit241.top] + 5);
    send(MDI_WHEEL, 10, 0x53454c39);
    at242(MDI_UP, x + 40, y);
    assert(!packet.panel.focus && edit241.pos == 5 && code243.anchor == 1);
    at242(MDI_MOVE, x, y);
    assert(edit241.pos == 5);
    send(MDI_KEY, 0, 0x2052);
    assert(packet.panel.automatic == 4 && !memcmp(packet.panel.lines, "bcde", 4));
    at242(MDI_DOWN, x, y);
    at242(MDI_UP, x, y);
    send(MDI_KEY, 0, 0x852);
    assert(!memcmp(edit241.data, "bcdeabcdef", 10) && edit241.pos == 4);
    send(MDI_KEY, 26, 0);
    assert(!memcmp(edit241.data, "abcdef", 6));
    at242(MDI_DOWN, x + 40, y);
    at242(MDI_MOVE, x + 8, y);
    at242(MDI_UP, x + 8, y);
    assert(code243.anchor == 5 && edit241.pos == 1);
    send(MDI_KEY, 0, 0x2052);
    assert(packet.panel.automatic == 4 && !memcmp(packet.panel.lines, "bcde", 4));
}
int main(void)
{
    const char *work = "WORK       ", *src = "WORK       /SRC        ";
    const char *program = "WORK       /PROGRAM1PRG";
    directory259(work);
    directory259(src);
    static unsigned char data[4096];
    for (int i = 0; i < 200; i++)
        memcpy(data + i * 8, "abcdef\r\n", 8);
    assert(publish241(program, data, 1600, NULL, -1));
    send(0, 0, 0);
    Hit h = find242(ICON, 0);
    popup(h.area.x + 5, h.area.y + 5);
    assert(popup243.count == 6 && equal(popup243.rows[0].name, "Run") &&
           equal(popup243.rows[0].key, "F2") && equal(popup243.rows[1].name, "Edit") &&
           equal(popup243.rows[1].key, "F5") && equal(popup243.rows[2].name, "Add") &&
           equal(popup243.rows[3].name, "New") && equal(popup243.rows[3].key, "Ins") &&
           !popup243.rows[4].name && equal(popup243.rows[5].name, "Delete"));
    assert(WdmMenuNext243(&popup243, 3, 1) == 5);
    pick_action(3);
    assert(!dialog241 && document246(active) && edit241.cat == 0 && edit241.fresh);
    send(MDI_KEY, 27, 0);
    tap242(EDIT_DROP, 0, 0);
    assert(active == PROJECT);
    send(MDI_KEY, 0, 0x50);
    popup(400, 265);
    assert(!allowItem241 && popup243.rows[3].enabled);
    send(MDI_KEY, 0, 0x50);
    send(MDI_KEY, 0, 0x50);
    assert(menuChoice241 == 3);
    enter259();
    assert(!dialog241 && document246(active) && edit241.cat == 1 && edit241.fresh);
    send(MDI_KEY, 27, 0);
    tap242(EDIT_DROP, 0, 0);
    send(MDI_KEY, 0, 0x50);
    assert(selected == 2);
    popup(400, 265);
    pick_action(3);
    assert(dialog241 == NEW241 && !strncmp(typed241, "TABLE", 5) && equal(extension241[selected], "DBF"));
    send(MDI_KEY, 27, 0);
    send(MDI_KEY, 0, 0x48);
    send(MDI_KEY, 0, 0x48);
    assert(selected == 0);
    send(MDI_KEY, 0, 0x3c);
    assert(packet.run.action == RUN_OPEN && packet.run.file == 0);
    close_child(FORM);
    send(1, 748, 522);
    tap242(PROJECT_BROWSE259, 0, 1);
    assert(!dialog241);
    tap242(PROJECT_BROWSE259, 0, 0);
    assert(ide_picker365.mode==IDE_PROJECT_FOLDER366 && !dialog241 &&
           (requested365.flags&REDE_FILE_FOLDER366) && requested365.drives==IDE_DRIVE_C365 &&
           !requested365.initial_file.path[0]);
    cancel_dialog365();
    assert(!*projectBase259);
    tap242(PROJECT_PATH259, 0, 0);
    type242("c:/missing");
    enter259();
    assert(pathFocus259 && !*projectBase259);
    send(MDI_KEY, 1, 0);
    type242("c:/work/src");
    enter259();
    assert(equal(projectBase259, src) && !pathFocus259);
    tap242(PROJECT_BROWSE259, 0, 0);
    assert(ide_picker365.mode==IDE_PROJECT_FOLDER366 &&
           equal(requested365.initial_file.path,src));
    open_dialog_file365('C',"");
    assert(!dialog241 && !projectBase259[0]);
    tap242(PROJECT_BROWSE259,0,0);
    open_dialog_file365('C',work);
    assert(!dialog241 && equal(projectBase259, work));
    assert(equal(chosen241(1), program));
    save259();
    assert(lookup(projectName241) && !memcmp(lookup(projectName241)->data, "DBIDE02", 7));
    assert(insert241(1, "OTHER   PRG"));
    save259();
    load_catalog241();
    assert(!locked241 && equal(projectBase259, work) && position241(1, "OTHER   PRG") >= 0);
    assert(position241(1, program) == 0);
    selected = 1;
    send(MDI_KEY, 0, 0x3f);
    assert(document246(active) && equal(edit241.path, program));
    select259();
    send(MDI_KEY, 1, 0);
    send(MDI_KEY, 0, 0x2052);
    assert(largeClip243 && packet.panel.automatic == sizeof packet.panel.lines - 1);
    send(MDI_KEY, 0, 0x204f);
    send(MDI_KEY, 0, 0x0852);
    assert(edit241.n == 3200 && !memcmp(edit241.data, edit241.data + 1600, 1600));
    send(MDI_KEY, 26, 0);
    assert(!edit241.dirty && edit241.n == 1600);
    send(MDI_KEY, 27, 0);
    assert(active == PROJECT);
    send(MDI_KEY, 0, 0x52);
    assert(document246(active) && edit241.fresh && edit241.cat == 1);
    save259();
    assert(ide_picker365.mode==IDE_SAVE365 && !dialog241 &&
           !strncmp(requested365.initial_file.path,"WORK       /",12));
    cancel_dialog365();
    assert(edit241.fresh && edit241.dirty && !lookup(edit241.path));
    tap242(HEADER, 0, 0);
    tap242(MENUITEM, 2, 0);
    assert(ide_picker365.mode==IDE_SAVE365);
    diskFull = 1;
    assert(!save_dialog_file365("WORK       /SRC        /DEMO    PRG") &&
           edit241.dirty && edit241.fresh);
    diskFull = 0;
    assert(save_dialog_file365("WORK       /SRC        /DEMO    PRG"));
    assert(!dialog241 && !edit241.dirty &&
           equal(edit241.path, "WORK       /SRC        /DEMO    PRG"));
    type242("abc");
    save259();
    assert(!dialog241 && !edit241.dirty && !memcmp(lookup(edit241.path)->data, "abc", 3));
    send(MDI_KEY, 27, 0);
    send(MDI_KEY, 0, 0x3c);
    assert(packet.run.action == RUN_OPEN &&
           equal(packet.run.path, "WORK       /SRC        /DEMO    PRG"));
    close_child(PROGRAM);
    new_doc246(0);
    send(MDI_KEY, 0, 0x3c);
    assert(ide_picker365.mode==IDE_SAVE365 && !packet.run.action);
    assert(save_dialog_file365(edit241.path));
    assert(packet.run.action == RUN_OPEN && lookup(packet.run.path));
    close_child(FORM);
    new_doc246(0);
    send(MDI_KEY, 0, 0x203e);
    assert(dialog241 == ASK241);
    enter259();
    assert(ide_picker365.mode==IDE_SAVE365);
    int id = active;
    assert(save_dialog_file365(edit241.path));
    assert(!dialog241 && !children[id].state);
    puts("Project 259: selection, Insert, wheel, folder, relative paths, menu, F2/F5 and save OK");
    return 0;
}
