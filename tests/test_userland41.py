# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
from make_user20 import make_module
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 def test_lifecycle_and_rollback(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td); b=bytearray(make_module('hello')); b[0x98+104:0x98+112]=bytes(8);b[0x98+192:0x98+200]=bytes(8);(t/'hello.bin').write_bytes(b)
   (t/'test.c').write_text('''#include "process.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static unsigned spaces,dead,maps,fail,live;
static void*a(void*c,ul32 n){(void)c;live++;return malloc(n);}
static void r(void*c,void*p){(void)c;live--;free(p);}
static int create(void*c,ul32*s){(void)c;*s=++spaces;return 1;}
static int map(void*c,ul32 s,ul32 va,const ul8*p,ul32 n,ul32 flags){(void)c;(void)s;(void)va;(void)p;(void)n;(void)flags;maps++;return maps!=fail;}
static void destroy(void*c,ul32 s){(void)c;(void)s;dead++;}
int main(int argc,char**argv){ul8 b[1536];ul_processes t;ul_backend be={0,a,r,create,map,destroy};ul_process *p,*q;FILE*f;assert(argc==2);f=fopen(argv[1],"rb");assert(f&&fread(b,1,sizeof b,f)==sizeof b);fclose(f);assert(ul_process_init(&t,&be));p=ul_process_create(&t,b,sizeof b,0);q=ul_process_create(&t,b,sizeof b,0);assert(p&&q&&p->pid!=q->pid&&p->space!=q->space);assert(p->entry==q->entry);assert(ul_process_start(&t,p->pid));assert(!ul_process_reap(&t,p->pid));assert(ul_process_exit(&t,p->pid,42));assert(ul_process_reap(&t,p->pid));assert(ul_process_exit(&t,q->pid,0));assert(ul_process_reap(&t,q->pid));assert(dead==2&&live==0);fail=maps+2;assert(!ul_process_create(&t,b,sizeof b,0));assert(dead==3&&live==0);return 0;}''')
   d=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),str(d/'pe_image.c'),str(d/'process.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),str(t/'hello.bin')],check=True)
if __name__=='__main__':unittest.main()
