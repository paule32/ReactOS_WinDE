/* Compile twice. The GUI path exercises the actual panel drawing and hit
   testing. DOS32 exercises the same property setters and getters in cells. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef REDE_DBASEW262
#define main original_mdi240
#include "mdi240_host.c"
#undef main

static void frame272(int left, int top, int w, int h)
{
    Rect a = children[FORM].normal;
    assert(a.x == left && a.y == top && a.w == w && a.h == h);
    Rect screen = frames246[FORM];
    assert(screen.x == view.x + left - axis[0].pos && screen.y == view.y + top - axis[1].pos);
    assert(screen.w == w && screen.h == h);
    if (screen.x >= view.x && screen.y >= view.y &&
        screen.x + w <= view.x + view.w && screen.y + h <= view.y + view.h)
    {
        for (unsigned i = 0; i < packet.count; i++)
        {
            draw240 d = packet.items[i];
            if (d.x == screen.x && d.y == screen.y && d.w == w && d.h == h)
                return;
        }
        assert(!"Frame missing from actual draw list");
    }
}
static void pointer272(int op, int x, int y, int ticks)
{
    event(op, x + (y << 16), ticks);
}
static void geometry_test272(void)
{
    event(0, 0, 0);
    run240 *r = runs;
    assert(active == FORM && !r->failed && r->form == 0 && r->count == 1);
    assert(r->width == 401 && r->height == 100);
    assert(!strcmp(r->output[0], "100"));
    frame272(143, 101, 401, 100);
    int x = frames246[FORM].x + 3 + 296;
    int y = frames246[FORM].y + 24 + 40;
    Hit *h = target242(x, y);
    assert(h && h->action == BUTTON && h->area.w == 83 && h->area.h == 27);
    assert(h->area.x == x && h->area.y == y && target242(x+82, y+26) == h);
    assert(target242(x+83, y) != h && target242(x, y+27) != h);
    /* The button overlaps the old interpreter footer. Its last pixel
       must be clickable, and a one-pixel resize must stay one pixel. */
    pointer272(MDI_DOWN, x+82, y+26, 10);
    pointer272(MDI_UP, x+82, y+26, 11);
    frame272(143, 101, 401, 101);
    assert(!strcmp(r->output[1], "101"));
    int tx = frames246[FORM].x + 95, ty = frames246[FORM].y + 9;
    pointer272(MDI_DOWN, tx, ty, 120);
    pointer272(MDI_MOVE, tx+6, ty+7, 121);
    pointer272(MDI_UP, tx+6, ty+7, 122);
    frame272(149, 108, 401, 101);
    pointer272(MDI_DOWN, x+7, y+8, 200);
    pointer272(MDI_UP, x+7, y+8, 201);
    frame272(149, 109, 951, 701);
    assert(axis[0].max > 0 && axis[1].max > 0);
    event(MDI_KEY, 13, 0);
    assert(r->form < 0 && !r->failed && !strcmp(r->output[r->lines-1], "closed"));
    event(MDI_KEY, 0, 0x3c);
    frame272(143, 101, 401, 100);
    puts("GUI: exact pixel geometry, button edges, drag, resize, scroll, resume and restart OK");
}
#else
#include "../userland/dbasec/parser.h"
static db_program vm;
static void geometry_test272(void)
{
    const char *src = "f=NEW FORM();f.Left=8;f.Top=3;f.Width=63;f.Height=17;"
                      "b=NEW PUSHBUTTON(f);b.Left=12;b.Top=5;b.Width=11;b.Height=1;"
                      "? f.Height;f.ReadModal()";
    assert(db_parse(&vm, (const unsigned char *)src, strlen(src)));
    assert(db_execute(&vm) == DB_WAIT_MODAL);
    db_object *f = &vm.objects[0], *b = &vm.objects[1];
    assert(f->x == 8 && f->y == 3 && f->w == 63 && f->h == 17);
    assert(b->x == 12 && b->y == 5 && b->w == 11 && b->h == 1);
    assert(!strcmp(vm.output[0], "17"));
    assert(db_resume_modal(&vm, 0) == DB_DONE);
    puts("DOS32: position, size and button properties remain in cells");
}
#endif

static void run272(const char *src, int status)
{
    assert(db_parse(&vm, (const unsigned char *)src, strlen(src)));
    assert(db_execute(&vm) == status);
    if (status == DB_FAILED)
        assert(vm.runtime_error && strstr(vm.runtime_error, "Geometry out of range"));
}
int main(void)
{
    geometry_test272();
    run272("f=NEW FORM(); b=NEW PUSHBUTTON(f)", DB_DONE);
#ifdef REDE_DBASEW262
    assert(vm.objects[0].w == 354 && vm.objects[0].h == 226);
    assert(vm.objects[1].w == 66 && vm.objects[1].h == 24);
    run272("CLASS Sample OF FORM; THIS.Height=317; ENDCLASS", DB_DONE);
    assert(vm.objects[0].w == 354 && vm.objects[0].h == 317);
    run272("f=NEW FORM();f.Height=16385", DB_FAILED);
#else
    assert(vm.objects[0].w == 40 && vm.objects[0].h == 10);
    assert(vm.objects[1].w == 8 && vm.objects[1].h == 1);
    run272("f=NEW FORM();f.Height=100", DB_FAILED);
    run272("f=NEW FORM();f.Width=133", DB_FAILED);
#endif
    run272("f=NEW FORM();f.Height=0", DB_FAILED);
    run272("f=NEW FORM();f.Width=-1", DB_FAILED);
    run272("f=NEW FORM();b=NEW PUSHBUTTON(f);b.Left=-1", DB_FAILED);
    return 0;
}
