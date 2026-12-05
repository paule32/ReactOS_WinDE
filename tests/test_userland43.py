# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 def test_page_tables_and_cleanup(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td); (t/'test.c').write_text(r'''#include "platform.h"
#include <assert.h>
#include <stdlib.h>
static ul32 pages[32][1024],used[32],kd[1024];
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<32;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<32*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;return malloc(n);}
static void mf(void*c,void*p){(void)c;free(p);}
int main(void){ul_platform43 p={0,kd,pa,pf,ph,ma,mf};ul_backend b;ul32 a,z,*d,*e;ul8 data[4096]={42};kd[0]=0x123007;assert(ul_platform_backend(&p,&b));assert(b.create(b.ctx,&a)&&b.create(b.ctx,&z));assert(b.map(b.ctx,a,UL_USER_LOW,data,4096,0x60000000));assert(b.map(b.ctx,z,UL_USER_LOW,0,4096,0xc0000000));d=ph(0,a);e=ph(0,z);assert(d[0]==0x123003);d=ph(0,d[256]&~4095u);e=ph(0,e[256]&~4095u);assert((d[0]&7)==5&&(e[0]&7)==7);assert((d[0]&~4095u)!=(e[0]&~4095u));assert(*(ul8*)ph(0,d[0]&~4095u)==42);assert(!b.map(b.ctx,a,UL_USER_LOW,data,4096,0x60000000));assert(ul_user_range(&p,a,UL_USER_LOW,4096,0));assert(!ul_user_range(&p,a,UL_USER_LOW,1,1));assert(ul_user_range(&p,z,UL_USER_LOW,4096,1));assert(!ul_user_range(&p,z,UL_USER_LOW+4095,2,0));assert(!b.map(b.ctx,a,0x1000,data,4096,0x60000000));b.destroy(b.ctx,a);b.destroy(b.ctx,z);for(unsigned i=1;i<32;i++)assert(!used[i]);return 0;}''')
   d=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),*(str(d/n) for n in ('pe_image.c','process.c','platform.c')),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test')],check=True)
 def test_fat_spawn(self):
  from make_fat import volume
  from make_user20 import make_module
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td); (t/'disk').write_bytes(volume(32)); b=bytearray(make_module('hello'));b[0x98+104:0x98+112]=bytes(8);b[0x98+192:0x98+200]=bytes(8);(t/'exe').write_bytes(b)
   (t/'test.c').write_text(r'''#include "platform.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static int rd(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fread(b,1,512,c)!=512;}
static int wr(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fwrite(b,1,512,c)!=512;}
static ul32 pages[64][1024],used[64],kd[1024];
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<64;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<64*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;return malloc(n);}
static void mf(void*c,void*p){(void)c;free(p);}
int main(int argc,char**argv){fat32 fs;fatfile f;u32 got;ul8 exe[1536];ul_platform43 p={0,kd,pa,pf,ph,ma,mf};ul_backend be;ul_processes t;ul_process*s;FILE*d,*x;assert(argc==3);d=fopen(argv[1],"r+b");x=fopen(argv[2],"rb");assert(d&&x&&fread(exe,1,sizeof exe,x)==sizeof exe);fclose(x);assert(!fseek(d,0,SEEK_END));assert(!fat_mount(&fs,d,rd,wr,(u32)(ftell(d)/512)));assert(!fat_create(&fs,"APP     EXE",&f));assert(!fat_write_extend(&f,exe,sizeof exe,&got)&&got==sizeof exe);assert(ul_platform_backend(&p,&be)&&ul_process_init(&t,&be));assert(!ul_fat_spawn(&t,&fs,"MISSING EXE",0));s=ul_fat_spawn(&t,&fs,"APP     EXE",0);assert(s&&ul_user_range(&p,s->space,s->entry,1,0)&&ul_user_range(&p,s->space,s->stack-4,4,1));assert(ul_process_exit(&t,s->pid,0)&&ul_process_reap(&t,s->pid));for(unsigned i=1;i<64;i++)assert(!used[i]);fclose(d);return 0;}''')
   d=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),*(str(d/n) for n in ('pe_image.c','process.c','platform.c')),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),str(t/'disk'),str(t/'exe')],check=True)
