#define main stage144_main
#include "dbasec144_host.c"
#undef main
#include "../userland/dbasec/preproc218.h"
static void replace218(int ed,const char *src){gui_raise(ed);gui_edit_action141(ed,GUI_ED_ALL);assert(RedeClipboardSet(src,strlen(src)));gui_edit_action141(ed,GUI_ED_PASTE);}
static void click218(int x,int y){tick144+=60;gui_mouse_sequence++;assert(gui_mouse(x,y,1,1,0,0));gui_mouse(x,y,0,0,0,0);}
static void drag218(int x,int y,int xx,int yy){tick144+=60;assert(gui_mouse(x,y,1,1,0,0));assert(gui_capture==gui_focus);assert(gui_mouse(xx,yy,0,1,0,0));gui_mouse(xx,yy,0,0,0,0);}
static tv_rect log218(int slot){for(int y=1;y<H-1;y++)for(int x=0;x<W;x++)if(gui_views[slot].cells[y*W+x]==0x2fda)return (tv_rect){x,y,0,0};assert(0);return (tv_rect){0};}
static void run218(int ed,const char *src){replace218(ed,src);key(0x3c,0,0);}
int main(void){
    mock_init122();textui_init();
    assert(mock_file122("FOO     INC","#ifndef FOO32\n#define FOO32\n#include \"foo.inc\"\n? __LINE__\n#endif\n"));
    assert(mock_file122("CHILD   PRG","? 'child output'\nExitProcess(2)\n? 'never'\n"));
    assert(mock_file122("BROKEN  INC","? 1\n? missing_variable\n"));
    assert(gui_launch(GUI_EDIT,'C',0,""));int ed=gui_focus;
    for(unsigned mode=0;mode<DISPLAY213_COUNT;mode++){
        display_change213(mode);run218(ed,"? 42\n");int slot=gui_focus;tv_rect b=log218(slot);
        drag218(b.x,b.y,W-1,H-1);assert(gui_views[slot].cells[(H-2)*W+W-2]==0x2fda);
        drag218(W-2,H-2,5,3);assert(log218(slot).x==5&&log218(slot).y==3);
    }
    run218(ed,"#info INFO218\n#warn WARN218\n#break\n#include \"foo.inc\"\n#break\n? RunScript(\"child.prg\")\n? GetLastError()\nExitProcess(9)\n? 'never'\n");int slot=gui_focus;
    assert(gui_modal149()==slot&&token(slot,"Preprocessor break",0x70));
    int bx=(W-52)/2,by=(H-9)/2;
    click218(bx+35,by+6);assert(s.help_open&&!s.help_modeless123);key(0,27,0);assert(!s.help_open&&gui_modal149()==slot);
    key(0x1c,13,0);assert(gui_modal149()==slot&&token(slot,"Preprocessor break",0x70));
    key(0x1c,13,0);assert(gui_modal149()==NONE);
    /* Enlarge log to inspect all diagnostic/output rows. */
    tv_rect b=log218(slot);click218(b.x+5,b.y);tick144+=10;gui_mouse_sequence++;gui_mouse(b.x+5,b.y,1,1,0,0);gui_mouse(b.x+5,b.y,0,0,0,0);
    /* Scroll through output, retain exact diagnostics and child result. */
    assert(token(slot,"INFO218",0x2f));assert(token(slot,"WARN218",0x4f));assert(token(slot,"child output",0x2f));assert(token(slot,"Exit code: 9",0x2f));assert(!token(slot,"never",-1));
    run218(ed,"#break\n? 'never218'\n");assert(gui_modal149()==slot);key(0,27,0);assert(gui_modal149()==NONE);assert(!token(slot,"never218",-1));
    run218(ed,"#include \"broken.inc\"\n? 'never218'\n");assert(token(slot,"Runtime error at line 2",0x4f));assert(token(slot,"BROKEN",-1)||token(slot,"broken.inc",-1));
    assert(mock_file122("WITH248 PRG","LOCAL a,b\n? a+b\nPROCEDURE wrong()\n? 'never248'\nRETURN\n"));
    replace218(ed,"Do foo WiTh 42 // DO WITH\n** DO\n&& WITH\n/* multi\nDO */\n? 'DO WITH'\n");
    assert(token(ed,"Do",0) && token(ed,"WiTh",0) && token(ed,"// DO WITH",0x17));
    assert(token(ed,"** DO",0x17) && token(ed,"&& WITH",0x17) && token(ed,"DO */",0x17));
    assert(token(ed,"'DO WITH'",0x1e));
    run218(ed,"DO with248 WITH 'green', get()\nFUNCTION get()\nRETURN '248'\n");
    assert(token(slot,"green248",0x2f) && !token(slot,"never248",-1));
    puts("Stage218 GUI integration OK");return 0;
}
