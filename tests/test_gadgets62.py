# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Gadgets62(unittest.TestCase):
 def test_accessories(self):
  source=r'''#include "tvision.c"
#include <assert.h>
#include <string.h>
static tv_cell frame[2000];
static void keystr(const char*s){while(*s)TGadgetKey(0,*s++);}
int main(void){
 TGadgetOpen(1,0);assert(TGadgetActive()==1);TGadgetKey(0x4b,0);assert(g62.ascii==255);TGadgetMouse(7,5,1,1);assert(g62.ascii==0);TGadgetDraw(frame);assert((frame[5*80+7]&255)==0);assert((frame[12*80+38]&255)==255);TGadgetKey(0,27);assert(!TGadgetActive());
 TGadgetOpen(2,0);keystr("12.5*2=");assert(g62.value==25000);keystr("C1/8=");assert(g62.value==125);keystr("C1/0=");assert(g62.error);keystr("C");TGadgetMouse(8,13,1,1);assert(g62.pressed==4);TGadgetMouse(8,13,0,0);assert(g62.value==7000);TGadgetMouse(8,13,1,1);TGadgetMouse(0,0,0,0);assert(g62.value==7000);
 TGadgetOpen(3,((2024-1980)<<9)|(2<<5)|29);assert(days62(2024,2)==29&&days62(1900,2)==28&&days62(2000,2)==29);assert(dow62(2024,2)==4);TGadgetKey(0x4d,0);assert(g62.month==3);TGadgetKey(0,'T');assert(g62.month==2);TGadgetDraw(frame);assert((frame[(g62.y+8)*80+g62.x+2+4*3]&255)=='2');
 TGadgetOpen(4,0);int seen=0,inv=0;for(int i=0;i<16;i++){int v=g62.board[i];seen|=1<<v;if(v)for(int j=i+1;j<16;j++)if(g62.board[j]&&g62.board[j]<v)inv++;}assert(seen==65535);assert((inv+4-g62.blank/4)%2==1);int b=g62.blank;int p=b%4?b-1:b+1;move62(p,1);assert(g62.blank==p&&g62.moves==1);TGadgetMouse(g62.x+5,g62.y,1,1);TGadgetMouse(79,24,0,1);assert(g62.x<=78&&g62.y==23);memset(frame,0,sizeof frame);TGadgetDraw(frame);for(int i=0;i<80;i++)assert(!frame[i]&&!frame[1920+i]);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(ROOT/'src/userland/tvision'),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
 def test_pe_imports(self):
  exe=(ROOT/'dist/shell54/SHELL32.EXE').read_bytes();dll=(ROOT/'dist/shell54/TVISION.DLL').read_bytes()
  for name in (b'TGadgetOpen',b'TGadgetActive',b'TGadgetKey',b'TGadgetMouse',b'TGadgetDraw'):
   self.assertIn(name,exe);self.assertIn(name,dll)
