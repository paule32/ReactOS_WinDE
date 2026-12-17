/* Exercise DBIDE through the same pointer and key messages as Ring 3. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void menu246(int m, int item)
{
    tap242(HEADER, m, 0);
    assert(menu == m && popup243.rows[item].enabled);
    tap242(MENUITEM, item, 0);
}
static void new246(int cat)
{
    menu246(0, 0);
    assert(newMenu246 && submenu246.count == 7);
    tap242(SUBITEM246, cat, 0);
    assert(menu < 0 && !dialog241 && (cat == 2 ? active == DESIGN : document246(active)));
}
static void switch246(int id)
{
    tap242(HEADER, 2, 0);
    assert(popup243.count == count + 4 - !!children[COMMAND285].state && !popup243.rows[2].name && popup243.rows[3].arg == COMMAND285);
    for (int k = 4; k < popup243.count; k++)
    {
        if (popup243.rows[k].arg == id)
        {
            tap242(MENUITEM, k, 0);
            assert(active == id && order[count - 1] == id && children[id].state != 2);
            return;
        }
    }
    assert(0);
}
static void control246(unsigned c)
{
    send(MDI_KEY, c, 0x2000);
}
static void f4(void)
{
    send(MDI_KEY, 0, 0x203e);
}
static void type246(const char *s)
{
    while (*s)
        send(MDI_KEY, *s++, 0);
}
static void reopen246(const char *path)
{
    control246(15);
    assert(opening246);
    do
    {
        for (int i = 0; i < picks241; i++)
            if (equal(pick241[i].file.path, path))
            {
                tap242(DLG_ROW, i, 0);
                send(MDI_KEY, 13, 0);
                assert(!dialog241);
                return;
            }
        if (!more241)
            break;
        send(MDI_KEY, 0, 0x51);
    } while (1);
    assert(0);
}
int main(void)
{
    send(0, 0, 0);
    tap242(HEADER, 0, 0);
    assert(popup243.count == 6 && !popup243.rows[4].name && popup243.rows[2].enabled);
    WdmRow243 newrow = popup243.rows[0];
    at242(MDI_MOVE, newrow.x + 10, newrow.y + 10);
    assert(newMenu246 && submenu246.count == 7);
    tap242(SUBITEM246, 1, 0);
    int first = active;
    assert(document246(first) && edit241.cat == 1 && !dialog241);
    control246(1);
    type246("abc");
    control246(26);
    assert(equal((char *)edit241.data, "ab"));
    menu246(1, 1);
    assert(equal((char *)edit241.data, "abc"));
    menu246(1, 6);
    menu246(1, 4);
    assert(equal(clipboard242, "abc"));
    control246(19);
    assert(dialog241 == EDITOR_SAVE252 && edit241.fresh);
    send(MDI_KEY, 13, 0);
    const char *path = "PROG1   PRG";
    assert(lookup(path) && position241(1, path) >= 0 && !edit241.dirty);
    reopen246(path);
    int second = active;
    assert(first != second && strstr(caption(second), "(2)"));
    menu246(1, 6);
    menu246(1, 3);
    assert(!edit241.n);
    menu246(1, 5);
    assert(equal((char *)edit241.data, "abc"));
    type246("X");
    switch246(first);
    assert(!edit241.dirty && edit241.n == 3);
    control246(1);
    type246("a");
    control246(19);
    switch246(second);
    control246(19);
    assert(edit241.dirty && lookup(path)->size == 1);
    menu246(0, 3);
    type246("copy");
    send(MDI_KEY, 13, 0);
    assert(lookup("COPY    PRG") && lookup("COPY    PRG")->size == 4 && !edit241.dirty &&
           !dialog241);
    menu246(2, 1);
    assert(!axis[0].max && !axis[1].max);
    Rect p = frames246[PROJECT], a = frames246[first], b = frames246[second];
    assert(p.x + p.w <= a.x && a.y + a.h <= b.y);
    at242(MDI_DOWN, p.x + 40, p.y + 12);
    at242(MDI_UP, p.x + 40, p.y + 12);
    assert(active == PROJECT);
    switch246(first);
    tap242(FRAME242, WDM_MIN242, 0);
    assert(children[first].state == 2);
    switch246(first);
    menu246(2, 0);
    assert(children[first].normal.y != children[second].normal.y);
    f4();
    assert(!children[first].state);
    switch246(second);
    menu246(0, 5);
    assert(count == 1 && active == PROJECT);
    menu246(3, 0);
    assert(dialog241 == INFO246);
    Hit h = find242(FLOAT243, 4);
    int x = h.area.x + 20, y = h.area.y + 8;
    at242(MDI_DOWN, x, y);
    at242(MDI_MOVE, x + 20, y + 10);
    at242(MDI_UP, x + 20, y + 10);
    assert(find242(FLOAT243, 4).area.x == h.area.x + 20);
    tap242(DLG_OK, 0, 0);
    new246(2);
    assert(table.dirty);
    Rect design = frames246[DESIGN];
    int rx = design.x + design.w - 2, ry = design.y + design.h - 2;
    at242(MDI_DOWN, rx, ry);
    at242(MDI_MOVE, rx - 90, ry - 86);
    at242(MDI_UP, rx - 90, ry - 86);
    assert(frames246[DESIGN].w == design.w - 90 && designRows242 == 4);
    assert(find242(SAVE, 0).owner == DESIGN);
    control246(19);
    complete242();
    assert(lookup("TABLE2  DBF"));
    menu246(0, 3);
    type246("people");
    send(MDI_KEY, 13, 0);
    complete242();
    assert(lookup("PEOPLE  DBF") && equal(opened241[2].path, "PEOPLE  DBF"));
    f4();
    open_viewer242();
    send(1, 748, 522);
    Rect viewerRect = frames246[VIEWER];
    rx = viewerRect.x + viewerRect.w - 2;
    ry = viewerRect.y + viewerRect.h - 2;
    at242(MDI_DOWN, rx, ry);
    at242(MDI_UP, rx - 20, ry - 90);
    assert(frames246[VIEWER].h == viewerRect.h - 90 && find242(RECORD242, 8).owner == VIEWER);
    f4();
    menu246(0, 0);
    tap242(SUBITEM246, 5, 0);
    type246("art.png");
    send(MDI_KEY, 13, 0);
    assert(packet.run.action == RUN_PAINT247 && packet.run.file &&
           equal(packet.run.path, "ART     PNG"));
    menu246(0, 0);
    tap242(SUBITEM246, 6, 0);
    type246("empty.prj");
    send(MDI_KEY, 13, 0);
    assert(lookup("EMPTY   PRJ") && equal(projectName241, "EMPTY   PRJ") && !catalog[1].count);
    menu246(0, 3);
    type246("second");
    send(MDI_KEY, 13, 0);
    assert(lookup("SECOND  PRJ") && equal(projectName241, "SECOND  PRJ"));
    strcpy(lookup("")->name, "ART     PNG");
    strcpy(packet.run.path, "ART     PNG");
    strcpy((char *)packet.run.output, "EMPTY   PRJ");
    send(MDI_LINK247, 0, 0);
    assert(!catalog[5].count);
    strcpy((char *)packet.run.output, "SECOND  PRJ");
    send(MDI_LINK247, 0, 0);
    assert(catalog[5].count == 1);
    control246(19);
    reopen246("EMPTY   PRJ");
    assert(!catalog[5].count);
    reopen246("SECOND  PRJ");
    assert(catalog[5].count == 1 && equal(chosen241(5), "ART     PNG"));
    lookup("EMPTY   PRJ")->data[0] ^= 1;
    project247("EMPTY   PRJ", 0);
    assert(equal(projectName241, "SECOND  PRJ") && catalog[5].count == 1 && !locked241);
    reopen246("DBIDE   PRJ");
    assert(catalog[1].count && equal(projectName241, "DBIDE   PRJ"));
    f4();
    assert(count == 0);
    reopen246(projectName241);
    assert(active == PROJECT);
    send(MDI_KEY, 0, 0x44);
    send(MDI_KEY, 0, 0x4d);
    send(MDI_KEY, 13, 0);
    assert(document246(active) && edit241.cat == 0);
    new246(3);
    new246(4);
    new246(1);
    new246(0);
    new246(0);
    assert(count == 7);
    send(MDI_DOWN, ~0u, 0);
    assert(dialog241 == ASK241);
    send(MDI_KEY, 27, 0);
    assert(!quit246 && !dialog241 && count == 7);
    send(MDI_DOWN, ~0u, 0);
    for (int i = 0; i < 6; i++)
    {
        assert(dialog241 == ASK241);
        tap242(EDIT_DROP, 0, 0);
    }
    assert(packet.panel.mode == 1);
    quit246 = 0;
    for (int i = 0; i < 128; i++)
        new_doc246(0);
    assert(count == 129 && document246(active));
    int prior = active;
    new_doc246(0);
    assert(active == prior && count == 129);
    send(1, 748, 522);
    menu246(2, 1);
    tap242(HEADER, 2, 0);
    for (int i = 0; i < 12; i++)
        send(MDI_KEY, 0, 0x51);
    assert(first247 > 0);
    int row = 0;
    while (row < popup243.count && !(popup243.rows[row].action == FOCUS && document246(popup243.rows[row].arg))) row++;
    assert(row < popup243.count);
    int target = popup243.rows[row].arg;
    tap242(MENUITEM, row, 0);
    assert(active == target && document246(target));
    menu246(2, 0);
    for (int i = 128; i >= 0; i--)
    {
        int id = order[i];
        if (document246(id))
            docs247[id - DOC246]->editor.dirty = 0;
        close_child(id);
    }
    assert(!count);
    menu246(2, 3);
    assert(active == COMMAND285 && count == 1);
    request(1, RUN_OPEN, 0);
    run240 initial={.file=1,.form=-1,.position.log_total=4};
    received(&initial);
    assert(out->run.action==RUN_LOG285 && out->run.target==0);
    run240 page={.action=RUN_LOG285,.file=1,.target=0,.lines=3,.position.log_total=4};
    strcpy((char *)page.output,"Hallo Welt");
    strcpy((char *)page.output+COMMAND_LINE285,"second");
    strcpy((char *)page.output+2*COMMAND_LINE285,"third");
    command_reply285(&page);
    assert(command_count285==3 && out->run.target==3);
    page.target=3;page.lines=1;strcpy((char *)page.output,"fourth");
    out->run.action=0;command_reply285(&page);
    assert(command_count285==4 && !out->run.action && !strcmp(command285[command_head285].text,"Hallo Welt"));
    close_child(COMMAND285);menu246(2,3);
    assert(command_count285==4 && active==COMMAND285);
    /* Both inner scrollbar thumbs must be distinct from desktop panning. */
    char longline[COMMAND_LINE285];
    memset(longline,'A',sizeof longline-1);longline[sizeof longline-1]=0;
    for(unsigned i=4;i<90;i++)command_add285(1,i,longline);
    send(1,748,522);
    assert(command_axis286[0].max>0 && command_axis286[1].max>0);
    assert(command_left285==0 && command_top285==-1);
    Hit hx=find242(COMMAND_THUMB286,0),hy=find242(COMMAND_THUMB286,1);
    int hx0=hx.area.x+3,hy0=hx.area.y+3;
    at242(MDI_DOWN,hx0,hy0);assert(drag==CHILDREN+2);
    at242(MDI_MOVE,hx0+command_axis286[0].travel,hy0);
    at242(MDI_UP,hx0,hy0); /* release at a new position is normally applied */
    assert(drag==-1);
    hx=find242(COMMAND_THUMB286,0);hx0=hx.area.x+3;hy0=hx.area.y+3;
    at242(MDI_DOWN,hx0,hy0);at242(MDI_MOVE,hx0+command_axis286[0].travel,hy0);
    at242(MDI_UP,hx0+command_axis286[0].travel,hy0);
    assert(command_left285==command_maxcol286());
    int vx=hy.area.x+3,vy=hy.area.y+3;
    at242(MDI_DOWN,vx,vy);assert(drag==CHILDREN+3);
    at242(MDI_MOVE,vx,vy-command_axis286[1].travel);at242(MDI_UP,vx,vy-command_axis286[1].travel);
    assert(command_top285==0&&drag==-1);
    tap242(COMMAND_SCROLL285,1,0);assert(command_top285==1);
    tap242(COMMAND_CLEAR285,0,0);
    assert(!command_count285&&command_top285==-1&&!command_left285);
    command_reply285(&page);assert(!command_count285);
    close_child(COMMAND285);
    puts("Command Window: menu, paged history, reopen and clear OK");
    puts("Stage 247: 128 editors, paged menu, Paint, project switching, rollback and close OK");
}
