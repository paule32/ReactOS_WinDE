# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class SharingTests(unittest.TestCase):
 def test_sharing_and_supervisor_pde(self):
  source=r'''#include "shared.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static ul32 pages[64][1024],used[64],kd[1024];
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<64;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(a/4096<64&&used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<64*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;return malloc(n);}
static void mf(void*c,void*p){(void)c;free(p);}
static ul32 get(ul32 sp,ul32 va){ul32*d=ph(0,sp),*pt=ph(0,d[va>>22]&~4095u);return pt[(va>>12)&1023];}
int main(void){ul_shared50 s;ul_platform43 raw={0,kd,pa,pf,ph,ma,mf};ul32 a,b,c;ul32 base=0x61000000;ul8 code[4096]={42},other[4096]={43};ul_pe p={0};p.flags=UL_DLL;p.count=2;p.size=12288;p.sec[0]=(ul_section){4096,4096,0,4096,0x60000000};p.sec[1]=(ul_section){8192,4096,0,4096,0xc0000000};kd[0x50000000>>22]=0x123003;kd[0x55000000>>22]=0x456003;assert(ul_shared_init50(&s,&raw));ul_backend*o=&s.backend;assert(o->create(o->ctx,&a)&&o->create(o->ctx,&b)&&o->create(o->ctx,&c));assert(((ul32*)ph(0,a))[0x55000000>>22]==0x456003);assert(!o->map(o->ctx,a,0x55000000,code,4096,0x60000000));assert(!ul_user_range(&s.platform,a,0x55000000,1,0));assert(o->map(o->ctx,a,base+4096,code,4096,0x60000000)&&o->map(o->ctx,b,base+4096,code,4096,0x60000000)&&o->map(o->ctx,c,base+4096,other,4096,0x60000000));assert(o->map(o->ctx,a,base+8192,code,4096,0xc0000000)&&o->map(o->ctx,b,base+8192,code,4096,0xc0000000));assert(!ul_share_module50(&s,a,&p,base));ul32 phys=get(a,base+4096)&~4095u;ul32 old=get(b,base+4096)&~4095u;assert(phys!=old&&ul_share_module50(&s,b,&p,base)==1);assert(!used[old/4096]&&(get(b,base+4096)&~4095u)==phys);assert(!ul_share_module50(&s,c,&p,base));assert((get(c,base+4096)&~4095u)!=phys);assert((get(a,base+8192)&~4095u)!=(get(b,base+8192)&~4095u));assert(!ul_user_range(&s.platform,b,base+4096,1,1));o->destroy(o->ctx,a);assert(used[phys/4096]);o->destroy(o->ctx,c);o->destroy(o->ctx,b);for(unsigned i=1;i<64;i++)assert(!used[i]);for(unsigned i=0;i<UL_SHARED_LIMIT;i++)assert(!s.pages[i].refs);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   t=pathlib.Path(d);(t/'test.c').write_text(source);k=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(k),str(t/'test.c'),str(k/'shared.c'),str(k/'platform.c'),str(k/'process.c'),str(k/'pe_image.c'),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test')],check=True)
class LoaderTests(unittest.TestCase):
 def test_auto_load_and_dll_lifetime(self):
  from make_fat import volume
  source=r'''#include "invoke.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static ul32 pages[256][1024],used[256],kd[1024],live;
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<256;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(a/4096<256&&used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<256*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;void*p=malloc(n);if(p)live++;return p;}
static void mf(void*c,void*p){(void)c;assert(live);live--;free(p);}
static int rd(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fread(b,1,512,c)!=512;}
static int wr(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fwrite(b,1,512,c)!=512;}
static void put(fat32*fs,const char*name,const char*path,int loop){fatfile f;ul8 b[65536];u32 got;FILE*x=fopen(path,"rb");assert(x);size_t n=fread(b,1,sizeof b,x);fclose(x);assert(n&&n<sizeof b);if(loop){unsigned found=0;for(size_t i=0;i+9<=n;i++)if(!memcmp(b+i,"LEAF.DLL",9)){memcpy(b+i,"LOOP.DLL",9);found++;}assert(found);}assert(!fat_create(fs,name,&f));assert(!fat_write_extend(&f,b,(u32)n,&got)&&got==n);}
static ul32 mapped(ul32 space,ul32 va){ul32*d=ph(0,space),*pt=ph(0,d[va>>22]&~4095u);return pt[(va>>12)&1023];}
static ul_loader50 a,b,c;static ul_shared50 shared;static ul_processes ps;static ul_invoker50 ia,ib,ic;
static ul32 logv[64],count,fail_parent;
static int enter(void*opaque,ul32 space,ul32 entry,ul32 sp,ul32*out){ul_context46*cpu=opaque;ul_gate49*g=cpu->opaque;ul_service49*s=g->service;ul32 stack[4];ul_trap46 trap={0};assert(cpu->dispatch==ul_trap_dispatch49&&s->platform==&shared.platform);assert(ul_copy46(s->platform,space,sp,stack,sp<UL_DLL_STACK_TOP?sizeof stack:4,0)&&stack[0]==UL_CALL_GATE50);assert(!ul_user_range(s->platform,space,stack[0],1,1));assert(count<64);trap.cs=0x1b;trap.eip=entry;trap.eax=UL49_PID;assert(!cpu->dispatch(g,&trap)&&trap.eax==s->pid);
 if(sp<UL_DLL_STACK_TOP){ul32 base=stack[1],reason=stack[2];assert(!stack[3]&&(base==0x61000000||base==0x61100000||base==0x61200000)&&entry>=base&&entry<base+0x2000);logv[count++]=base|reason;trap.ebx=(base==0x61100000&&reason==1&&fail_parent)?0:1;}
 else {ul32 va=UL_STACK_TOP-128,mod;char name[]="EXTRA.DLL",sym[]="extra",path[]="DATA    TXT",txt[4];assert(ul_copy46(s->platform,space,va,name,sizeof name,1));trap.eax=UL49_LOAD;trap.ebx=va;trap.ecx=trap.edx=0;assert(!cpu->dispatch(g,&trap)&&(mod=trap.eax)==0x61200000);assert(ul_copy46(s->platform,space,va,sym,sizeof sym,1));trap.eax=UL49_EXPORT;trap.ebx=mod;trap.ecx=va;trap.edx=0;assert(!cpu->dispatch(g,&trap)&&trap.eax>=mod+4096&&trap.eax<mod+8192);trap.eax=UL49_FREE;trap.ebx=mod;assert(!cpu->dispatch(g,&trap)&&trap.eax==0);assert(!ul_get_auto50(s->loader,"EXTRA.DLL"));assert(ul_copy46(s->platform,space,va,path,sizeof path,1));trap.eax=UL49_READ;trap.ebx=va;trap.ecx=0;trap.edx=va+64;trap.esi=4;assert(!cpu->dispatch(g,&trap)&&trap.eax==4&&ul_copy46(s->platform,space,va+64,txt,4,0)&&!memcmp(txt,"REDE",4));trap.eax=UL49_READ;trap.edx=0x100000;assert(!cpu->dispatch(g,&trap)&&trap.eax==0xffffffffu);trap.ebx=42;}
 trap.eip=UL_CALL_GATE50+9;trap.eax=UL49_RETURN;assert(cpu->dispatch(g,&trap)==1);*out=cpu->result;return 1;}
static void reset(ul_invoker50*i,ul_loader50*l,fat32*fs){*i=(ul_invoker50){0};i->service.platform=&shared.platform;i->service.processes=&ps;i->service.loader=l;i->service.fs=fs;i->enter=enter;}
static void clean(void){assert(!live);for(unsigned i=1;i<256;i++)assert(!used[i]);for(unsigned i=0;i<UL_MODULE_LIMIT;i++)assert(!a.modules.slots[i].refs&&!b.modules.slots[i].refs&&!c.modules.slots[i].refs);for(unsigned i=0;i<UL_SHARED_LIMIT;i++)assert(!shared.pages[i].refs);}
int main(int argc,char**argv){assert(argc==7);FILE*d=fopen(argv[1],"r+b");fat32 fs;assert(d&&!fseek(d,0,SEEK_END)&&!fat_mount(&fs,d,rd,wr,ftell(d)/512));put(&fs,"LEAF    DLL",argv[2],0);put(&fs,"PARENT  DLL",argv[3],0);put(&fs,"EXTRA   DLL",argv[4],0);put(&fs,"PROBE   EXE",argv[5],0);put(&fs,"DATA    TXT",argv[6],0);put(&fs,"LOOP    DLL",argv[3],1);
 ul_platform43 p={0,kd,pa,pf,ph,ma,mf};assert(ul_shared_init50(&shared,&p)&&ul_process_init(&ps,&shared.backend));reset(&ia,&a,&fs);reset(&ib,&b,&fs);reset(&ic,&c,&fs);
 ul_process*x=ul_spawn_auto50(&a,&ps,&shared.platform,&shared,&fs,"PROBE   EXE",0,"",ul_dll_invoke50,&ia);assert(x&&count==2&&logv[0]==0x61000001&&logv[1]==0x61100001);
 ul_process*y=ul_spawn_auto50(&b,&ps,&shared.platform,&shared,&fs,"PROBE   EXE",0,"",ul_dll_invoke50,&ib);assert(y&&count==4&&logv[2]==0x61000001&&logv[3]==0x61100001);ul32 phys=mapped(x->space,0x61001000)&~4095u;assert(phys==(mapped(y->space,0x61001000)&~4095u));assert((mapped(x->space,0x61003000)&~4095u)!=(mapped(y->space,0x61003000)&~4095u));
 assert(!ul_load_auto50(&a,"../LEAF.DLL")&&!ul_load_auto50(&a,"LOOP.DLL")&&!ul_load_auto50(&a,"MISSING.DLL"));assert(count==4);
 assert(ul_load_auto50(&a,"leaf.dll")==0x61000000&&ul_free_auto50(&a,0x61000000)&&ul_get_auto50(&a,"LEAF.DLL"));
 ul32 code;assert(ul_exec50(&ia,x->pid,&code)&&code==42&&count==6&&logv[4]==0x61200001&&logv[5]==0x61200000);assert(ul_loader_destroy50(&a)&&count==8&&logv[6]==0x61100000&&logv[7]==0x61000000);assert(ul_process_reap(&ps,x->pid)&&used[phys/4096]);assert(ul_exec50(&ib,y->pid,&code)&&code==42);assert(ul_loader_destroy50(&b)&&ul_process_reap(&ps,y->pid));clean();
 fail_parent=1;count=0;assert(!ul_spawn_auto50(&c,&ps,&shared.platform,&shared,&fs,"PROBE   EXE",0,"",ul_dll_invoke50,&ic));assert(count==3&&logv[0]==0x61000001&&logv[1]==0x61100001&&logv[2]==0x61000000);clean();fail_parent=0;count=0;assert(!fat_delete(&fs,"LEAF    DLL"));assert(!ul_spawn_auto50(&c,&ps,&shared.platform,&shared,&fs,"PROBE   EXE",0,"",ul_dll_invoke50,&ic)&&!count);clean();fclose(d);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   t=pathlib.Path(d);(t/'test.c').write_text(source);(t/'disk').write_bytes(volume(32));k=ROOT/'src/kernel/userland';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(k),str(t/'test.c'),*(str(p) for p in sorted(k.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),str(t/'disk'),*(str(ROOT/'dist/userland-probe'/n) for n in ('LEAF.DLL','PARENT.DLL','EXTRA.DLL','PROBE.EXE','DATA.TXT'))],check=True)
