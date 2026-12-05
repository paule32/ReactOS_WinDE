# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest, shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Gadgets63(unittest.TestCase):
 def test_independent_states_and_z_order(self):
  source=r'''#include "tvision.c"
#include <assert.h>
static tv_cell frame[2000];
int main(void){
 TGadgetOpen(1,0);TGadgetKey(0,'Q');
 TGadgetOpen(2,0);TGadgetKey(0,'7');
 TGadgetOpen(3,((2024-1980)<<9)|(2<<5)|29);TGadgetKey(0x4d,0);
 TGadgetOpen(4,0);int b=g62.blank;move62(b%4?b-1:b+1,1);
 assert(TGadgetCount()==4&&TGadgetActive()==4);
 assert(slots63[1].ascii=='Q'&&slots63[2].value==7000&&slots63[3].month==3&&slots63[4].moves==1);
 TGadgetOpen(2,0);assert(TGadgetCount()==4&&g62.value==7000);
 TGadgetDraw(frame);assert((frame[7*80+6]&255)=='[');
 assert(TGadgetMouse(10,5,1,1));assert(TGadgetActive()==1);TGadgetMouse(10,5,0,0);
 TGadgetDraw(frame);assert((frame[7*80+5]&255)==179);
 TGadgetOpen(2,0);assert(TGadgetMouse(8,3,1,1));assert(TGadgetActive()==2);TGadgetMouse(8,3,0,0);
 /* x=8 is close button; reopening creates only the closed accessory. */
 assert(TGadgetCount()==3);TGadgetOpen(1,0);assert(TGadgetCount()==4);
 TGadgetMouse(12,3,1,1);TGadgetMouse(79,24,0,1);TGadgetMouse(79,24,0,0);assert(slots63[1].x<=78&&slots63[1].y==23);
 TGadgetOpen(2,0);assert(TGadgetMouse(8,13,1,1));assert(TGadgetMouse(0,0,0,0));assert(g62.value==7000);
 assert(!TGadgetMouse(0,0,1,1)&&!TGadgetActive()&&TGadgetCount()==4);assert(!TGadgetKey(0,'9'));
 TGadgetOpen(3,0);assert(g62.month==3);TGadgetKey(0,27);assert(TGadgetCount()==3);
 TGadgetOpen(0,0);assert(!TGadgetActive()&&!TGadgetCount());return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(ROOT/'src/userland/tvision'),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
 @unittest.skipUnless(shutil.which('clang'),'clang required')
 def test_shell_menu_and_focus(self):
  source=r'''#define main dialog57_original_main
#include "dialog57_host.c"
#undef main
static void click(int x,int y){mouse(x*8-s.mx,y*16-s.my,1,0);mouse(0,0,0,0);}
int main(void){textui_init();
 for(int i=0;i<4;i++){click(1,0);assert(s.menu==6);click(4,2+i);assert(TGadgetCount()==i+1&&TGadgetActive()==i+1);}
 key(0x44,0,0);assert(s.focus==F_MENU);key(0,'=',0);assert(s.menu==6);key(0,13,0);assert(TGadgetCount()==4&&TGadgetActive()==1);
 render();assert((s.frame[3*80+6]&255)=='[');
 click(5,0);assert(s.menu==0);render();assert((s.frame[2*80+5]&255)=='N');click(6,2);assert(ed->open&&TGadgetCount()==4&&!TGadgetActive());
 click(79,23);assert(!TGadgetActive());key(0,'X',0);assert(ed->len==1&&ed->doc[0]=='X');
 action(A_CALC);key(0x42,0,0);assert(dos.open&&!TGadgetActive()&&TGadgetCount()==4);assert(!dos_mount());dos.open=0;
 action(A_CALC);key(0x43,0,0);assert(td.open&&!TGadgetActive());td.open=0;
 action(A_CALC);click(5,0);click(6,3);assert(of.open&&!of_cd&&of.count[1]==1);click(65,3);assert(of_cd&&of.count[0]==1);click(59,3);assert(!of_cd&&of.count[1]==1&&!of.msg);of.open=0;
 action(A_CALC);key(0,'9',0);key(0,27,0);assert(TGadgetCount()==3);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE','-I',str(ROOT/'tests'),str(p/'t.c'),str(ROOT/'src/userland/tvision/tvision.c'),str(ROOT/'src/userland/shell32/fsproxy.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
