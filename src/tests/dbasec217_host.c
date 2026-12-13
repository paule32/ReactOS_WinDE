#define main stage144_main
#include "dbasec144_host.c"
#undef main

static const char example217[] =
    "f=NEW Form1(); f.ReadModal(); f.Free();\n"
    "CLASS Form1 OF FORM\n"
    "WITH(THIS); Left=10; Top=5; Width=32; Height=12; Text='Form217'; ENDWITH\n"
    "THIS.B=NEW PUSHBUTTON(THIS)\n"
    "WITH(THIS.B); Left=4; Top=3; Width=10; Height=3; Text='Click'; OnClick=CLASS::Clicked; ENDWITH\n"
    "PROCEDURE Clicked(Sender); ? 'clicked217'; RETURN\n"
    "ENDCLASS\n";
static const char wide217[] =
    "f=NEW Form1(); f.ReadModal(); f.Free();\n"
    "CLASS Form1 OF FORM\n"
    "WITH(THIS); Left=0; Top=1; Width=132; Height=58; Text='Wide217'; ENDWITH\n"
    "THIS.B=NEW PUSHBUTTON(THIS)\n"
    "WITH(THIS.B); Left=100; Top=40; Width=10; Height=3; Text='Click'; OnClick=CLASS::Clicked; ENDWITH\n"
    "PROCEDURE Clicked(Sender); ? 'clicked217'; RETURN\n"
    "ENDCLASS\n";
static void replace217(int ed,const char *source)
{
    gui_raise(ed);
    gui_edit_action141(ed,GUI_ED_ALL);
    assert(RedeClipboardSet(source,strlen(source)));
    gui_edit_action141(ed,GUI_ED_PASTE);
}
static void point217(int x,int y,int buttons)
{
    /* Set the accumulated mouse coordinates; then use actual SHELL dispatch.
       This avoids coupling cell-level tests to the raw HID sensitivity. */
    assert(x>=0&&x<W&&y>=0&&y<H);
    s.mx=x*8+4; s.my=y*16+8;
    mouse(0,0,buttons,0);
}
static void click217(int x,int y)
{
    tick144+=60;
    point217(x,y,1); point217(x,y,0);
}
static void drag217(int slot,int x,int y,int xx,int yy)
{
    tick144+=60;
    point217(x,y,1); assert(gui_capture==slot);
    point217(xx,yy,1); point217(xx,yy,0); assert(gui_capture==NONE);
}
static void dbl217(int x,int y)
{
    tick144+=60; point217(x,y,1); point217(x,y,0);
    tick144+=10; point217(x,y,1); point217(x,y,0);
}
static u16 cell217(int slot,int x,int y)
{
    assert(gui_views[slot].cols==W&&gui_views[slot].rows==H);
    return gui_views[slot].cells[y*W+x];
}
static void clean217(int slot)
{
    for(int x=0;x<W;x++) assert(!cell217(slot,x,0)&&!cell217(slot,x,H-1));
    for(unsigned i=(unsigned)(W*H);i<GUI_CELLS;i++) assert(!gui_views[slot].cells[i]);
}
static void corner217(int slot,int x,int y)
{
    assert(cell217(slot,x,y)==0x1fda);
    clean217(slot);
}
int main(void)
{
    mock_init122(); textui_init();
    assert(gui_launch(GUI_EDIT,'C',0,"")); int ed=gui_focus;
    for(unsigned mode=0;mode<DISPLAY213_COUNT;mode++) {
        display_change213(mode);
        replace217(ed,example217); key(0x3c,0,0);
        int slot=gui_focus; assert(gui_modal149()==slot);
        corner217(slot,10,5);
        /* A partially visible form at the lower right; full frame not clamped. */
        drag217(slot,10,5,W-12,H-5); corner217(slot,W-12,H-5);
        assert((cell217(slot,W-1,H-2)>>8)==0x1f);
        drag217(slot,W-12,H-5,W-1,H-1); corner217(slot,W-2,H-2);
        assert((cell217(slot,W-1,H-2)&255)=='[');
        /* The two visible columns and title row allow dragging back. */
        drag217(slot,W-2,H-2,10,5); corner217(slot,10,5);
        /* Left clipping and recovery, preserving title and logical width. */
        drag217(slot,40,5,0,5);
        assert((cell217(slot,0,5)>>8)==0x1f && (cell217(slot,1,5)&255)==191);
        drag217(slot,0,5,40,5); corner217(slot,10,5);
        /* Maximized window must use the current workspace, not 80x23. */
        dbl217(17,5); corner217(slot,0,1);
        assert(cell217(slot,W-1,H-2)==0x1fd9);
        dbl217(17,1); corner217(slot,10,5);
        /* Button click and modal continuation after dragging. */
        drag217(slot,10,5,W-32,H-13); corner217(slot,W-32,H-13);
        click217(W-27,H-7);
        click217(W-30,H-13); assert(gui_modal149()==NONE);
        assert(token(slot,"clicked217",0x2f));
    }
    /* Width >80 and owner-relative positions >80 must be valid in source. */
    display_change213(6); replace217(ed,wide217); key(0x3c,0,0);
    int slot=gui_focus; assert(gui_modal149()==slot);
    corner217(slot,0,1); assert(cell217(slot,131,58)==0x1fd9);
    assert((cell217(slot,101,44)>>8)==0x70);
    /* Release on the protected status line must not activate a clipped button. */
    drag217(slot,0,1,0,17); corner217(slot,0,17);
    tick144+=60; point217(101,58,1); assert(gui_capture==slot);
    point217(101,59,0); assert(gui_capture==NONE);
    drag217(slot,0,17,0,1); corner217(slot,0,1);
    click217(101,44);
    /* A live mode change updates the child and clipping without restarting. */
    dbl217(10,1); corner217(slot,0,1);
    display_change213(0); corner217(slot,0,1);
    assert(cell217(slot,79,23)==0x1fd9);
    display_change213(6); corner217(slot,0,1);
    assert(cell217(slot,131,58)==0x1fd9);
    dbl217(10,1); corner217(slot,0,1);
    assert((cell217(slot,101,44)>>8)==0x70);
    click217(2,1); assert(gui_modal149()==NONE && token(slot,"clicked217",0x2f));
    unsigned occurrences=0;
    for(int y=1;y<H-1;y++) for(int x=0;x+10<=W;x++) {
        const char *label="clicked217"; int n=0;
        while(label[n] && (cell217(slot,x+n,y)&255)==(unsigned char)label[n]) n++;
        if(!label[n]) occurrences++;
    }
    assert(occurrences==1);
    free(clipboard);
    puts("Stage217: F2 FORM movement/clipping, return from all edges, max/restore, wide controls and live mode change OK (all seven modes)");
    return 0;
}
