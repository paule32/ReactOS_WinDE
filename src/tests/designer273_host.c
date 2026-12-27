/* Drive actual DBIDE mouse messages against the in-memory FAT fixture.
   The separate runtime test opens the saved files through the WFM loader. */
#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void redraw273(void) { send(1, 748, 522); }
static void gesture_test273(int x, int y, int dx, int dy)
{
    at242(MDI_DOWN, x, y);
    assert(packet.panel.focus && motion243 == DRAG_FORM273);
    at242(MDI_MOVE, x+dx, y+dy);
    at242(MDI_UP, x+dx, y+dy);
    assert(!packet.panel.focus && !motion243);
}
static void layout273(int i, int x, int y, int w, int h)
{
    Form273 *d = edit241.design;
    assert(d && i < d->count);
    Rect b = d->buttons[i].bounds;
    if (b.x != x || b.y != y || b.w != w || b.h != h)
        fprintf(stderr, "Button %d: %d %d %d %d, want %d %d %d %d\n", i, b.x, b.y, b.w, b.h, x,y,w,h);
    assert(b.x == x && b.y == y && b.w == w && b.h == h);
}
static void handle_test273(int edges, int dx, int dy)
{
    Hit h = find242(HANDLE273, edges);
    int x = h.area.x + h.area.w/2, y = h.area.y + h.area.h/2;
    at242(MDI_MOVE, x, y);
    assert((packet.panel.help >> 4) == (unsigned)edges);
    gesture_test273(x,y,dx,dy);
}
static void export273(const char *file)
{
    TestFile *saved = lookup(edit241.path);
    assert(saved && saved->size == (unsigned)edit241.n);
    assert(!memcmp(saved->data,edit241.data,saved->size));
    FILE *f = fopen(file,"wb");
    assert(f && fwrite(saved->data,1,saved->size,f) == saved->size);
    assert(!fclose(f));
}
static void check_sample273(void)
{
    static unsigned char source[4096];
    FILE *f = fopen("SAMPLE.WFM","rb");
    assert(f);
    unsigned n = fread(source,1,sizeof source-1,f);
    assert(n && feof(f) && !fclose(f));
    assert(publish241(fatnames[0],source,n,0,-1));
    selected = 0;
    catalog[0].index = position241(0, fatnames[0]);
    assert(catalog[0].index >= 0);
    redraw273();
    tap242(DESIGN_FORM273,0,0);
    Form273 *d = edit241.design;
    assert(d && d->count == 1 && !edit241.dirty);
    layout273(0,28,48,108,24);
    gesture_test273(d->client.x+50, d->client.y+59, 13, -17);
    layout273(0,41,31,108,24);
    handle_test273(10,21,5);
    layout273(0,41,31,129,29);
    assert(strstr((char *)edit241.data,"OnClick = class::HelloClick"));
    assert(strstr((char *)edit241.data,"Left = 4\r\n    Top = 3"));
    tap242(TOOL273,1,0);
    gesture_test273(d->client.x+20,d->client.y+106,0,0);
    layout273(1,20,106,106,26);
#ifdef HOST_CAPTURE273
    FILE *dump=fopen("panel.bin","wb");
    assert(dump && fwrite(&packet,1,sizeof packet,dump)==sizeof packet);
    fclose(dump);
#endif
    send(MDI_KEY,19,0);
    assert(!edit241.dirty);
    export273("EDITED.WFM");
    send(MDI_KEY,27,0);
    assert(active == PROJECT);
    send(MDI_KEY,0,0x3f);
    assert(document246(active) && !edit241.design);
    int id = active;
    tap242(SWITCH273,0,0);
    layout273(0,41,31,129,29);
    layout273(1,20,106,106,26);
    send(MDI_KEY,0,0x3e);
    assert(!edit241.design);
    reveal(PROJECT);
    send(MDI_KEY,0,0x3e);
    assert(active == id && edit241.design);
    send(MDI_KEY,27,0);
}
static void extra273(void)
{
    static const char legacy[] =
        "f = NEW FORM()\n"
        "f.Text = 'Old template'\n"
        "old = NEW PUSHBUTTON(f, 'Original')\n"
        "old.Left = 3; old.Top = 4; old.Width = 12; old.Height = 2\n"
        "f.ReadModal()\nf.Free()\n";
    static const char large[] =
        "f = NEW FORM()\nf.Width = 951\nf.Height = 701\nf.ReadModal()\n";
    static const char computed[] = "f = NEW FORM()\nf.Width = 140 + 20\nf.ReadModal()\n";
    new_doc246(0);
    toggle273();
    replace243(0, edit241.n, (const unsigned char *)legacy, sizeof legacy-1);
    send(MDI_KEY,0,0x3e);
    Form273 *d = edit241.design;
    assert(d && d->count == 1);
    layout273(0,3,4,12,2);
    gesture_test273(d->client.x+7,d->client.y+4,30,23);
    layout273(0,33,27,12,2);
    assert(strstr((char*)edit241.data,"old.Left = 3; old.Top = 4;"));
    tap242(DELETE_BUTTON273,0,0);
    assert(d->count == 1 && strstr(message,"Custom"));
    send(MDI_KEY,0,0x52);
    gesture_test273(d->client.x+83,d->client.y+39,90,25);
    layout273(1,83,39,90,25);
    send(MDI_KEY,19,0);
    assert(save_dialog_file365(edit241.path) && !edit241.dirty);
    export273("LEGACY.WFM");
    send(MDI_KEY,0,0x3e);
    replace243(0, edit241.n, (const unsigned char *)computed, sizeof computed-1);
    send(MDI_KEY,0,0x3e);
    assert(!edit241.design && !strcmp((char *)edit241.data,computed));
    replace243(0, edit241.n, (const unsigned char *)large, sizeof large-1);
    send(MDI_KEY,0,0x3e);
    d = edit241.design;
    assert(d && code243.bar[0].range && code243.bar[1].range);
    send(MDI_WHEEL,(unsigned)-3,0);
    assert(d->scroll[0] == 96);
    tap242(TEXT_BAR243,3,0);
    assert(d->scroll[1] == 16);
    Hit thumb = find242(TEXT_THUMB243,1);
    int sx = thumb.area.x + 5, sy = thumb.area.y + 5;
    at242(MDI_DOWN,sx,sy);
    at242(MDI_UP,sx+64,sy);
    assert(d->scroll[1] > 16);
    for (int i=0; i<16; i++)
    {
        tap242(TOOL273,1,0);
        int x = d->viewport.x+20+i%4*116, y=d->viewport.y+17+i/4*41;
        gesture_test273(x,y,0,0);
        layout273(i,x-d->client.x,y-d->client.y,106,26);
    }
    tap242(TOOL273,1,0);
    assert(d->adding && d->count == 16);
    send(MDI_KEY,27,0);
    assert(!d->adding);
    send(MDI_KEY,9,0);
    assert(!d->selected);
    send(MDI_KEY,9,0x800);
    assert(d->selected == 15);
    send(MDI_KEY,0,0x3b);
    assert(editorHelp243);
    tap242(TEXT_CLOSE243,0,0);
    assert(!editorHelp243);
    send(MDI_KEY,19,0);
    export273("LARGE.WFM");
}
int main(void)
{
    send(0,0,0);
    send(MDI_KEY,0,0x52);
    assert(document246(active) && !edit241.cat && edit241.design && edit241.fresh);
    Form273 *d = edit241.design;
    Rect c = d->client;
    assert(c.w == 348 && c.h == 199);
    tap242(TOOL273,1,1);
    assert(!d->adding);
    tap242(TOOL273,1,0);
    gesture_test273(c.x+18,c.y+19,110,31);
    layout273(0,18,19,110,31);
    assert(history246.count == 1);
    gesture_test273(c.x+40,c.y+34,8,7);
    layout273(0,26,26,110,31);
    assert(history246.count == 2);
    handle_test273(1,2,0);
    handle_test273(2,2,0);
    handle_test273(4,0,3);
    handle_test273(8,0,3);
    layout273(0,28,29,110,31);
    handle_test273(5,-4,-5);
    handle_test273(6,4,-3);
    handle_test273(9,-1,4);
    handle_test273(10,9,6);
    layout273(0,23,21,128,49);
    int n = history246.count;
    at242(MDI_DOWN,c.x+40,c.y+35);
    at242(MDI_MOVE,c.x+140,c.y+135);
    send(MDI_KEY,27,0);
    assert(!motion243 && history246.count == n);
    layout273(0,23,21,128,49);
    send(MDI_KEY,26,0);
    layout273(0,23,21,119,43);
    send(MDI_KEY,25,0);
    layout273(0,23,21,128,49);
    tap242(TOOL273,1,0);
    gesture_test273(c.x+310,c.y+108,-90,-27);
    layout273(1,220,81,90,27);
    gesture_test273(c.x+265,c.y+95,700,400);
    layout273(1,258,172,90,27);
    gesture_test273(c.x+281,c.y+183,-58,-77);
    layout273(1,200,95,90,27);
    send(MDI_KEY,0,0x53);
    assert(d->count == 1);
    send(MDI_KEY,26,0);
    layout273(1,200,95,90,27);
    tap242(SWITCH273,0,0);
    assert(!edit241.design && strstr((char*)edit241.data,"THIS.PushButton2"));
    tap242(SWITCH273,0,0);
    layout273(1,200,95,90,27);
    tap242(SAVE_DOC246,0,0);
    assert(ide_picker365.mode==IDE_SAVE365);
    assert(save_dialog_file365(edit241.path));
    assert(!dialog241 && !edit241.fresh && !edit241.dirty);
    export273("NEW.WFM");
    tap242(EDIT_EXEC,0,0);
    assert(packet.run.action == RUN_OPEN && !packet.run.file);
    close_child(FORM);
    send(MDI_KEY,27,0);
    assert(active == PROJECT);
    check_sample273();
    extra273();
    puts("Project 273: place, move, eight handles, clamp, cancel, undo/redo, save, reopen, F2 and F4 OK");
    return 0;
}
