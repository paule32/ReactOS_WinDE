# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
from make_fat import volume
ROOT=pathlib.Path(__file__).resolve().parents[1]
class RuntimeTests(unittest.TestCase):
 def test_execution_io_modules_ipc(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td); (t/'disk').write_bytes(volume(32))
   (t/'test.c').write_text(r'''#include "module.h"
#include "ipc.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static ul32 pages[128][1024],used[128],kd[1024];
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<128;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<128*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;return malloc(n);}
static void mf(void*c,void*p){(void)c;free(p);}
static int rd(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fread(b,1,512,c)!=512;}
static int wr(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fwrite(b,1,512,c)!=512;}
static int enter(void*c,ul32 s,ul32 e,ul32 stack,ul32*out){ul_process*p=c;assert(p->space==s&&p->entry==e&&p->stack==stack&&p->state==UL_RUNNING);*out=42;return 1;}
int main(int argc,char**argv){assert(argc==3);FILE*d=fopen(argv[1],"r+b"),*dll=fopen(argv[2],"rb");assert(d&&dll);fat32 fs;fatfile f;u32 got;ul8 image[16384],bytes[4]={1,2,3,4},out[4];size_t n=fread(image,1,sizeof image,dll);fclose(dll);assert(n>0&&n<sizeof image);assert(!fseek(d,0,SEEK_END)&&!fat_mount(&fs,d,rd,wr,ftell(d)/512));assert(!fat_create(&fs,"TVISION DLL",&f)&&!fat_write_extend(&f,image,n,&got)&&got==n);assert(!fat_create(&fs,"DATA    TXT",&f)&&!fat_write_extend(&f,bytes,4,&got));
 ul_platform43 p={0,kd,pa,pf,ph,ma,mf};ul_backend be;ul_processes ps;ul32 sp;assert(ul_platform_backend(&p,&be)&&ul_process_init(&ps,&be)&&be.create(be.ctx,&sp));assert(be.map(be.ctx,sp,UL_USER_LOW,0,8192,0xc0000000));assert(be.map(be.ctx,sp,UL_USER_LOW+8192,0,4096,0x60000000));assert(be.map(be.ctx,sp,UL_STACK_TOP-4096,0,4096,0xc0000000));ps.slots[0]=(ul_process){1,sp,UL_READY,UL_USER_LOW+8192,UL_STACK_TOP,0,UL_USER_LOW,12288};ps.next_pid=2;ps.slots[1].pid=2;ps.slots[1].state=UL_READY;
 assert(ul_copy46(&p,sp,UL_USER_LOW+4094,bytes,4,1));assert(ul_copy46(&p,sp,UL_USER_LOW+4094,out,4,0)&&!memcmp(bytes,out,4));assert(!ul_copy46(&p,sp,UL_USER_LOW+8190,bytes,4,1));assert(ul_file47(&p,sp,&fs,"DATA    TXT",0,UL_USER_LOW,4,0,&got)&&got==4);bytes[0]=99;assert(ul_copy46(&p,sp,UL_USER_LOW,bytes,4,1)&&ul_file47(&p,sp,&fs,"DATA    TXT",0,UL_USER_LOW,4,1,&got));assert(!fat_open(&fs,"DATA    TXT",&f)&&!fat_read(&f,out,4,&got)&&!memcmp(bytes,out,4));assert(!ul_file47(&p,sp,&fs,"DATA    TXT",2,UL_USER_LOW,4,1,&got));
 ul_dynamic47 *m=malloc(sizeof *m);assert(m&&ul_dynamic_init47(m,&ps,&p,1));ul32 base=ul_load47(m,&fs,"TVISION.DLL","TVISION DLL",0),addr=0;assert(base&&ul_get47(m,"tvision.dll")==base&&ul_export47(m,base,"tv_put",0,&addr)&&ul_user_range(&p,sp,addr,1,0));assert(ul_load47(m,&fs,"TVISION.DLL","TVISION DLL",0)==base);assert(ul_free47(m,base)&&ul_get47(m,"TVISION.DLL")==base);assert(ul_free47(m,base)&&!ul_get47(m,"TVISION.DLL")&&!ul_user_range(&p,sp,base,1,0));assert(!ul_free47(m,base));ul_dynamic_destroy47(m);free(m);
 ul_ui48 ui;ul_event48 ev;ul_ui_init48(&ui);ul32 id=ul_window_create48(&ui,&ps,1,100,100,10,10);assert(id&&ui.windows[0].x==78&&ui.windows[0].y==23);assert(!ul_window_move48(&ui,2,id,0,0,4,4));assert(ul_window_move48(&ui,1,id,1,2,20,10));assert(ul_post48(&ui,&ps,1,2,7,8,9)&&!ul_recv48(&ui,1,&ev)&&ul_recv48(&ui,2,&ev)&&ev.sender==1&&ev.kind==7);for(unsigned i=0;i<32;i++)assert(ul_post48(&ui,&ps,2,1,i,0,0));assert(!ul_post48(&ui,&ps,2,1,33,0,0));ul_ui_release48(&ui,1);assert(!ui.count&&!ui.windows[0].owner);assert(ul_run46(&ps,&p,1,enter,&ps.slots[0])&&ps.slots[0].exit_code==42&&ul_process_reap(&ps,1));for(unsigned i=1;i<128;i++)assert(!used[i]);fclose(d);return 0;}''')
   d=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),*(str(p) for p in sorted(d.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),str(t/'disk'),str(ROOT/'dist/userapps/TVISION.DLL')],check=True)
