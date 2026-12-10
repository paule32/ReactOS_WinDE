#define main stage144_main
#include "dbasec144_host.c"
#undef main
static u16 at(int slot, int x, int y)
{
    return gui_views[slot].cells[y * W + x];
}
static tv_rect log_rect(int slot)
{
    for (int y = 1; y < H - 1; y++)
        for (int x = 0; x < W; x++)
            if (at(slot, x, y) == 0x2fda)
            {
                int w = 1, h = 1;
                while (x + w < W && at(slot, x + w, y) != 0x2fbf)
                    w++;
                while (y + h < H - 1 && at(slot, x, y + h) != 0x2fc0)
                    h++;
                assert(x + w < W && y + h < H - 1 && at(slot, x + w, y + h) == 0x2fd9);
                return (tv_rect){x, y, w + 1, h + 1};
            }
    assert(0);
    return (tv_rect){0, 0, 0, 0};
}
static void replace_text(int slot, const char *s)
{
    gui_raise(slot);
    gui_edit_action141(slot, GUI_ED_ALL);
    assert(RedeClipboardSet(s, strlen(s)));
    gui_edit_action141(slot, GUI_ED_PASTE);
}
static void mouse_at(int x, int y, int buttons)
{
    mouse(x * 8 + 4 - s.mx, y * 16 + 8 - s.my, buttons, 0);
}
static void click(int x, int y)
{
    mouse_at(x, y, 1);
    mouse_at(x, y, 0);
}
static void drag_to(int x, int y, int xx, int yy)
{
    mouse_at(x, y, 1);
    assert(gui_capture == gui_focus);
    mouse_at(xx, yy, 1);
    mouse_at(xx, yy, 0);
    assert(gui_capture == NONE);
}
static void same_rect(tv_rect a, tv_rect b)
{
    assert(a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h);
}
static tv_rect form_rect(int slot)
{
    for (int y = 1; y < H - 1; y++)
        for (int x = 0; x < W; x++)
            if (at(slot, x, y) == 0x1fda)
            {
                int w = 1, h = 1;
                while (x + w < W && at(slot, x + w, y) != 0x1fbf)
                    w++;
                while (y + h < H - 1 && at(slot, x, y + h) != 0x1fc0)
                    h++;
                if (x + w < W && y + h < H - 1 && (at(slot, x + w, y + h) & 255) == 0xd9)
                    return (tv_rect){x, y, w + 1, h + 1};
            }
    assert(0);
    return (tv_rect){0, 0, 0, 0};
}
static void timed_click(int x, int y, unsigned delay)
{
    tick144 += delay;
    click(x, y);
}
static void dbl(int x, int y)
{
    timed_click(x, y, 60);
    timed_click(x, y, 20);
}

static tv_rect editor_rect(int slot)
{
    gui_begin(slot, GUI_SOURCE);
    assert(gui_reply(slot));
    return (tv_rect){gui_request.x, gui_request.y, gui_request.pressed, gui_request.held};
}
static db_program p;
static int parse151(const char *s)
{
    return db_parse(&p, (const unsigned char *)s, (unsigned)strlen(s));
}
static void out151(unsigned i, const char *s)
{
    assert(i < p.output_count && !strcmp(p.output[i], s));
}
static const char example151[] =
    "TRY; f=NEW Form1(); f.ReadModal(); FINALLY; f.Free(); ? 'finished'; ENDTRY\n"
    "CLASS Form1 OF FORM\n"
    "WITH(THIS);Left=10;Top=5;Width=32;Height=8;Text='A dBASE Form';ENDWITH\n"
    "THIS.PushButton1=NEW PUSHBUTTON(THIS,'Help')\n"
    "WITH(THIS.PushButton1);Left=10;Top=2;Width=6;Height=1;OnClick=class::PushButton1_OnClick;ENDWITH\n"
    "PRIVATE PROCEDURE PushButton1_OnClick(Sender)\n ? 'onclick button1'; ? Sender.Text; ? THIS.Text; RETURN\n"
    "ENDCLASS";
int main(void)
{
    assert(parse151(example151));
    assert(db_execute(&p) == DB_WAIT_MODAL);
    assert(p.object_count == 2 && p.objects[0].x == 10 && p.objects[0].y == 5 &&
           p.objects[0].w == 32 && p.objects[0].h == 8 &&
           !strcmp(p.objects[0].text, "A dBASE Form"));
    assert(p.objects[1].owner == 0 && p.objects[1].x == 10 && p.objects[1].y == 2 &&
           p.objects[1].w == 6 && p.objects[1].h == 1 && !strcmp(p.objects[1].text, "Help"));
    assert(db_click(&p, 1) && p.exec.status == DB_WAIT_MODAL);
    out151(0, "onclick button1");
    out151(1, "Help");
    out151(2, "A dBASE Form");
    assert(db_resume_modal(&p, 0) == DB_DONE && !p.objects[0].active && !p.objects[1].active);
    out151(3, "finished");
    assert(parse151(
        "a=NEW Child(); b=NEW Child(); a.Change(); ? a.Count; ? b.Count; ? a.Text; TRY; ? a.Secret; CATCH (Exception E); ? 'private blocked'; ENDTRY; TRY; a.Hidden(); CATCH (Exception E); ? 'method blocked'; ENDTRY; TRY; ? a.Inherited; CATCH (Exception E); ? 'protected blocked'; ENDTRY\n"
        "CLASS Child OF Parent\n THIS.Left=10; PUBLIC PROCEDURE Change(); THIS.Count=THIS.Count+THIS.Inherited; THIS.Text='changed'; RETURN; ENDCLASS\n"
        "CLASS Parent OF FORM\n PUBLIC Count=1; PRIVATE Secret=9; PROTECTED Inherited=2; PRIVATE PROCEDURE Hidden(); ? 'not allowed'; RETURN; ENDCLASS"));
    assert(db_execute(&p) == DB_DONE);
    out151(0, "3");
    out151(1, "1");
    out151(2, "changed");
    out151(3, "private blocked");
    out151(4, "method blocked");
    out151(5, "protected blocked");
    assert(parse151(
        "a=NEW Child(); a.Test(); CLASS Child OF Parent; PUBLIC PROCEDURE Test(); THIS.BaseTest(); RETURN; ENDCLASS; CLASS Parent OF FORM; PRIVATE Secret=4; PROTECTED PROCEDURE BaseTest(); ? THIS.Secret; RETURN; ENDCLASS"));
    assert(db_execute(&p) == DB_DONE);
    out151(0, "4");
    assert(parse151(
        "CLASS Form1 OF FORM; THIS.Left=10; THIS.PushButton1=NEW PUSHBUTTON(THIS); WITH(THIS.PushButton1); Left=1; Top=1; ENDWITH; ENDCLASS"));
    assert(db_execute(&p) == DB_DONE && p.object_count == 2 &&
           !strcmp(p.objects[1].text, "Button"));
    assert(parse151(
        "a=NEW F1(); a.Check(); TRY; ? a.Hidden; CATCH (Exception E); ? 'blocked'; ENDTRY; CLASS F1 OF FORM; THIS.Hidden=42; PRIVATE Hidden; PUBLIC PROCEDURE Check(); ? THIS.Hidden; RETURN; ENDCLASS"));
    assert(db_execute(&p) == DB_DONE);
    out151(0, "42");
    out151(1, "blocked");
    assert(!parse151("CLASS F1 OF FORM; PUBLIC X; PRIVATE X; ENDCLASS"));
    assert(parse151("? 'a;b'"));
    assert(db_execute(&p) == DB_DONE);
    out151(0, "a;b");
    assert(!parse151("CLASS F OF FORM; WITH(THIS); Left=1; ENDCLASS"));
    /* Event error must reach outer CATCH and FINALLY without losing continuation. */
    assert(parse151(
        "TRY; f=NEW F1(); f.ReadModal(); CATCH (DivideByZeroException E); ? E.Message; FINALLY; f.Free(); ? 'cleanup'; ENDTRY; CLASS F1 OF FORM; THIS.B=NEW PUSHBUTTON(THIS); WITH(THIS.B); OnClick=class::Click; ENDWITH; PROCEDURE Click(Sender); ? 1/0; RETURN; ENDCLASS"));
    assert(db_execute(&p) == DB_WAIT_MODAL);
    assert(!db_click(&p, 1) && p.exec.status == DB_DONE);
    out151(0, "Division by zero");
    out151(1, "cleanup");
    mock_init122();
    textui_init();
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    int ed = gui_focus;
    tv_rect er = editor_rect(ed);
    dbl(er.x + 7, er.y);
    same_rect(editor_rect(ed), (tv_rect){0, 1, 80, 23});
    dbl(12, 1);
    same_rect(editor_rect(ed), er);
    replace_text(ed, example151);
    key(0x3c, 0, 0);
    int slot = gui_focus;
    assert(token(slot, "A dBASE Form", 0x1f));
    assert(token(slot, "Help", 0x70));
    tv_rect f = form_rect(slot);
    same_rect(f, (tv_rect){10, 5, 32, 8});
    int bx = f.x + 11, by = f.y + 3;
    mouse_at(bx, by, 1);
    mouse_at(bx, by + 2, 1);
    mouse_at(bx, by + 2, 0);
    assert(gui_capture == NONE);
    mouse_at(bx, by, 1);
    assert(gui_capture == slot);
    mouse_at(bx, by, 0);
    assert(gui_capture == NONE);
    /* The modal form overlays the log; close and inspect the output. */
    click(f.x + 2, f.y);
    assert(token(slot, "onclick button1", 0x2f));
    free(clipboard);
    puts(
        "Stage151: class initialization, visibility, WITH, semicolons, owned TButton, events, modal continuation and editor zoom OK");
    return 0;
}
