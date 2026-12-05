# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest, shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Editor65(unittest.TestCase):
 @unittest.skipUnless(shutil.which('clang'),'clang required')
 def test_loaded_editor_focus_and_gadgets(self):
  source=r'''#define main original_main
#include "dialog57_host.c"
#undef main
static void click65(int x,int y){mouse(x*8-s.mx,y*16-s.my,1,0);mouse(0,0,0,0);}
int main(void){
 textui_init();action(A_NEW);int first=s.active;key(0,'A',0);
 action(A_ASCII);assert(TGadgetActive()==1);
 action(A_OPEN);of_switch(1);of.sel[0]=0;of_pick(0);of.sel[1]=0;of_pick(1);of_accept();
 assert(!of.open&&s.count==2&&s.active!=first&&s.editor_front&&!TGadgetActive());
 int second=s.active;assert(ed->len==5&&!memcmp(ed->doc,"Hello",5));
 render();assert((s.frame[(ed->y+1)*W+ed->x+1]&255)=='H');
 click65(30,8);assert(s.active==second&&!TGadgetActive());
 click65(8,5);assert(TGadgetActive()==1&&!s.editor_front);
 click65(55,20);assert(!TGadgetActive()&&s.active==second&&s.editor_front);
 key(0x41,0,0);assert(s.active==first&&ed->len==1&&ed->doc[0]=='A');
 assert(TGadgetCount()==1&&s.count==2);return 0;
 }'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source)
   subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE','-I',str(ROOT/'tests'),str(p/'t.c'),str(ROOT/'src/userland/tvision/tvision.c'),str(ROOT/'src/userland/shell32/fsproxy.c'),'-o',str(p/'t')],check=True)
   subprocess.run([str(p/'t')],check=True)
