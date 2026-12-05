# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 def test_controls(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td);(t/'test.c').write_text(r'''#include "tvision.h"
#include <assert.h>
#include <string.h>
int main(void){tv_cell cells[80*25];tv_surface s={cells,80,25};tv_rect r={1,1,20,10};char text[12]="";tv_u32 pos=0;memset(cells,0,sizeof cells);tv_move(&r,100,100,80,25);assert(r.x==78&&r.y==23);tv_frame(&s,r,"Test",7);assert(cells[23*80+78]);for(int i=0;i<80;i++)assert(!cells[i]&&!cells[24*80+i]);assert(tv_input(text,12,&pos,'a',1)&&!strcmp(text,"A"));assert(!tv_input(text,12,&pos,228,1));assert(tv_input(text,12,&pos,256,1));assert(tv_input(text,12,&pos,'b',1)&&!strcmp(text,"BA"));assert(tv_input(text,12,&pos,258,1)&&!strcmp(text,"B"));assert(tv_scroll(0,100,10,200)==90);assert(tv_scroll(90,100,10,-200)==0);tv_button(&s,1,2,8,"OK",7);assert((cells[161]&255)=='[');tv_checkbox(&s,10,2,1,7);assert((cells[171]&255)=='X');tv_scrollbar(&s,1,3,10,1,100,10,90,7);assert((cells[11*80+1]&255)==219);return 0;}''')
   d=ROOT/'src/userland/tvision';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),str(d/'tvision.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test')],check=True)
 def test_real_dll_exports(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td);(t/'test.c').write_text(r'''#include "dll.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static ul_modules mods;
int main(int argc,char**argv){ul8 f[65536],m[65536];ul32 addr;ul_module*s;FILE*x;size_t n;assert(argc==2);x=fopen(argv[1],"rb");assert(x);n=fread(f,1,sizeof f,x);fclose(x);ul_modules_init(&mods);s=ul_module_load(&mods,"TVISION.DLL",f,(ul32)n,m,sizeof m,0);assert(s&&ul_module_export(s,"tv_input",0,&addr)&&addr>=s->base);assert(ul_module_export(s,"tv_frame",0,&addr));assert(ul_module_export(s,"tv_scrollbar",0,&addr));assert(ul_module_free(&mods,s));return 0;}''')
   d=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),str(d/'pe_image.c'),str(d/'dll.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),str(ROOT/'dist/userapps/TVISION.DLL')],check=True)
