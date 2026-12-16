/* No FAT disk. Exercise the CD loader, MDI commands and actual button hits. */
#define APP160_ROLE 17
#define main project240_main
#include "mdi240_host.c"
#undef main

static unsigned tick274 = 100;
static Rect region274(int action, int arg)
{
    for (int i = nhits - 1; i >= 0; --i)
        if (hits[i].owner == active && hits[i].action == action && hits[i].arg == arg)
            return hits[i].area;
    fprintf(stderr, "Missing control %d in window %d: %s\n", action, active, message);
    assert(0);
}
static void tap274(int action, int arg)
{
    Rect r = region274(action, arg);
    int xy = (r.x + r.w/2) | ((r.y + r.h/2) << 16);
    event(MDI_DOWN, xy, ++tick274);
    event(MDI_UP, xy, ++tick274);
}
static void key274(int scan)
{
    event(MDI_KEY, 0, scan);
}
static void check274(int count274, int height274)
{
    assert(document246(active) && edit241.design && !packet.panel.focus);
    assert(edit241.design->count == count274 && edit241.design->form.bounds.h == height274);
    assert(strstr(caption(active), "Form Designer"));
    assert(region274(CANVAS273,0).w > 50 && region274(TOOL273,1).h > 10);
    assert(packet.panel.selected);
}
static void save274(void)
{
    FILE *f = fopen("RESULT.WFM", "wb");
    assert(f && fwrite(edit241.data,1,edit241.n,f) == (unsigned)edit241.n && !fclose(f));
}
int main(int argc, char **argv)
{
    assert(argc == 2);
    char mode = argv[1][0];
    event(0,0,0);
    assert(active == PROJECT);
    if (mode == 'p' || mode == 'm')
    {
        if (mode == 'p')
            catalog[0] = (Group241){0};
        event(1,748,522);
        tap274(DESIGN_FORM273,0);
        check274(0,226);
        assert(edit241.fresh && !equal(edit241.path, fatnames[0]));
        if (mode == 'm')
            assert(strstr(message, "FORM1.WFM unavailable"));
        return 0;
    }
    if (mode == 'r')
    {
        key274(0x3c);
        assert(packet.run.action == RUN_OPEN);
        packet.run = (run240){.form=0,.width=354,.height=226};
        event(MDI_REPLY,0,0);
        assert(active == FORM);
        catalog[0] = (Group241){0};
    }
    if (mode == 'u' || mode == 'v')
    {
        tap274(PROJECT_PATH259,0);
        assert(pathFocus259);
    }
    if (mode == 's')
    {
        key274(0x3f);
        assert(document246(active) && !edit241.design);
        tap274(SWITCH273,0);
    }
    else if (mode == 'b' || mode == 'l' || mode == 'v')
        tap274(DESIGN_FORM273,0);
    else
        key274(0x3e);
    if (mode == 'd')
    {
        assert(document246(active) && !edit241.design && !edit241.dirty);
        assert(strstr(message,"line 2") && strstr(message,"literal"));
        return 0;
    }
    check274(mode != 'e', mode == 'n' ? 100 : 226);
    assert(!edit241.dirty && !edit241.fresh && edit241.original == -1);
    int id = active;
    key274(0x3e);
    assert(active == id && !edit241.design);
    key274(0x3e);
    assert(active == id && edit241.design && !edit241.dirty);
    Form273 *d = edit241.design;
    int cells = mode == 'l' || mode == 'k';
    if (cells || mode == 'e' || mode == 'n')
    {
        unsigned char before[4096];
        assert(edit241.n < (int)sizeof before);
        memcpy(before, edit241.data, edit241.n+1);
        assert(d->legacy == cells);
        if (mode == 'l' || mode == 'n')
        {
            Rect r = region274(WIDGET273,0);
            int xy = (r.x+r.w/2) | ((r.y+r.h/2)<<16);
            event(MDI_DOWN,xy,++tick274);
            event(MDI_MOVE,xy+9+(7<<16),++tick274);
            event(MDI_UP,xy+9+(7<<16),++tick274);
            assert(d->buttons[0].bounds.x == 37 && d->buttons[0].bounds.y == 55);
        }
        else
        {
            tap274(TOOL273,1);
            tap274(CANVAS273,0);
            assert(d->count == 1+cells);
        }
        assert(edit241.dirty && !d->legacy && !d->blank);
        event(MDI_KEY,26,0);
        assert(!edit241.dirty && edit241.design && !strcmp((char *)edit241.data,(char *)before));
        event(MDI_KEY,25,0);
        assert(edit241.dirty && edit241.design && !d->legacy && !d->blank);
        save274();
    }
    return 0;
}
