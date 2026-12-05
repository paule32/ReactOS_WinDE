# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
from make_user20 import make_module
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 def test_module_binding_and_lifetime(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td)
   for name in ('ntdll','kernel32','hello'):(t/name).write_bytes(make_module(name))
   (t/'test.c').write_text('''#include "dll.h"
#include <assert.h>
#include <stdio.h>
static ul8 f[3][1536],m[3][8192];static ul_modules t;
int main(int argc,char**argv){ul_module *nt,*k;ul_pe p;ul32 addr,mask,i;assert(argc==4);for(i=0;i<3;i++){FILE*x=fopen(argv[i+1],"rb");assert(x&&fread(f[i],1,1536,x)==1536);fclose(x);}ul_modules_init(&t);assert(!ul_module_load(&t,"KERNEL32.DLL",f[1],1536,m[1],8192,0));nt=ul_module_load(&t,"NTDLL.DLL",f[0],1536,m[0],8192,0);assert(nt&&nt->refs==1);assert(ul_module_export(nt,"NtWriteFile",0,&addr)&&addr==0x60011000);assert(!ul_module_export(nt,"missing",0,&addr));assert(ul_module_export(nt,0,1,&addr));k=ul_module_load(&t,"KERNEL32.DLL",f[1],1536,m[1],8192,0);assert(k&&nt->refs==2);assert(ul_get32(m[1]+0x1280)==0x60011000);assert(ul_module_load(&t,"kernel32.dll",0,0,0,0,0)==k&&k->refs==2);assert(ul_pe_parse(f[2],1536,&p));assert(ul_pe_map(f[2],1536,&p,m[2],8192,p.base));assert(ul_module_bind(&t,&p,m[2],&mask));assert(k->refs==3&&nt->refs==3);assert(ul_get32(m[2]+0x1280)==0x60021000);ul_module_unbind(&t,mask);assert(ul_module_free(&t,k)&&k->refs==1);assert(ul_module_free(&t,k)&&!k->refs&&nt->refs==1);assert(ul_module_free(&t,nt)&&!nt->refs);return 0;}''')
   d=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),str(d/'pe_image.c'),str(d/'dll.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),*(str(t/n) for n in ('ntdll','kernel32','hello'))],check=True)
if __name__=='__main__':unittest.main()
