# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import errno, pathlib, platform, shutil, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and shutil.which('gcc') and shutil.which('ld'),'Linux x86 with GCC/LD required')
 def test_execute_actual_pe32(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td); dist=ROOT/'dist/userapps';d=ROOT/'src/kernel/userland';apps=ROOT/'src/userland/apps';tv=ROOT/'src/userland/tvision'
   with (t/'pe_fixtures45.h').open('w') as f:
    for name in ('tvision','editor','dbfdes','dbfedit'):
     p=dist/(name.upper()+('.DLL' if name=='tvision' else '.EXE'));f.write('static const unsigned char pe_'+name+'[]={'+','.join(str(v) for v in p.read_bytes())+'};\n')
   objs=[]
   for i,src in enumerate([ROOT/'tests/userland45_pe_host.c',d/'pe_image.c',d/'dll.c',ROOT/'src/native/runtime.c']):
    obj=t/f'{i}.o';subprocess.run(['gcc','-m32','-march=i386','-ffreestanding','-DREDE_FREESTANDING','-fno-pic','-fno-pie','-fno-builtin','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror','-I',str(t),'-I',str(d),'-I',str(apps),'-I',str(tv),'-c',str(src),'-o',str(obj)],check=True);objs.append(str(obj))
   subprocess.run(['ld','-m','elf_i386','-e','_start','-o',str(t/'test'),*objs],check=True)
   try: result=subprocess.run([str(t/'test')])
   except OSError as e:
    if e.errno==errno.ENOEXEC: self.skipTest('Host kernel cannot execute ELF32')
    raise
   self.assertEqual(result.returncode,0,f'PE harness check line {result.returncode-1} (mod 250)')
 def test_application_logic(self):
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td);apps=ROOT/'src/userland/apps';tv=ROOT/'src/userland/tvision'
   # Use the same source logic and assertions as the machine-code harness.
   src=(ROOT/'tests/userland45_pe_host.c').read_text();body=src[src.index(' setup();data[0]'):src.index(' terminate(0);')];setup=src[src.index('static int event('):src.index('void _start(')]
   (t/'test.c').write_text('#include "app.h"\n#include <assert.h>\n#define CHECK(x) assert(x)\ntypedef unsigned int ul32;typedef unsigned char ul8;typedef int (*entry_fn)(app45*);\nextern int editor_entry(app45*),dbfdes_entry(app45*),dbfedit_entry(app45*);\nstatic app45 a;static tv_cell cells[80*25];static unsigned char data[65536];\n'+setup+'int main(void){entry_fn ed=editor_entry,des=dbfdes_entry,db=dbfedit_entry;ul32 hdr,rec;\n'+body+'\nreturn 0;}')
   objs=[]
   for name in ('editor','dbfdes','dbfedit'):
    obj=t/(name+'.o');subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(tv),'-Dapp_entry='+name+'_entry','-c',str(apps/(name+'.c')),'-o',str(obj)],check=True);objs.append(str(obj))
   subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(tv),'-I',str(apps),str(t/'test.c'),str(tv/'tvision.c'),*objs,'-o',str(t/'test')],check=True);subprocess.run([str(t/'test')],check=True)
 def test_fat_linked_mapping(self):
  from make_fat import volume
  with tempfile.TemporaryDirectory() as td:
   t=pathlib.Path(td);(t/'disk').write_bytes(volume(32));d=ROOT/'src/kernel/userland';dist=ROOT/'dist/userapps'
   (t/'test.c').write_text(r'''#include "launch.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static int rd(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fread(b,1,512,c)!=512;}
static int wr(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fwrite(b,1,512,c)!=512;}
static ul32 pages[96][1024],used[96],kd[1024],live;
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<96;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<96*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;void*p=malloc(n);if(p)live++;return p;}
static void mf(void*c,void*p){(void)c;assert(live);live--;free(p);}
static void put(fat32*fs,const char*name,const char*path){fatfile f;ul8 b[65536];u32 got;FILE*x=fopen(path,"rb");assert(x);size_t n=fread(b,1,sizeof b,x);fclose(x);assert(n&&n<sizeof b);assert(!fat_create(fs,name,&f));assert(!fat_write_extend(&f,b,(u32)n,&got)&&got==n);}
static ul32 mapped(ul32 space,ul32 va){ul32*d=ph(0,space),*pt=ph(0,d[va>>22]&~4095u);return pt[(va>>12)&1023];}
int main(int argc,char**argv){fat32 fs;ul_platform43 p={0,kd,pa,pf,ph,ma,mf};ul_backend be;ul_processes t;ul_process*s;ul_dependency45 dep={"TVISION.DLL","TVISION DLL",0};FILE*d;assert(argc==6);d=fopen(argv[1],"r+b");assert(d&&!fseek(d,0,SEEK_END));assert(!fat_mount(&fs,d,rd,wr,(u32)(ftell(d)/512)));put(&fs,"TVISION DLL",argv[2]);put(&fs,"EDITOR  EXE",argv[3]);put(&fs,"DBFDES  EXE",argv[4]);put(&fs,"DBFEDIT EXE",argv[5]);assert(ul_platform_backend(&p,&be)&&ul_process_init(&t,&be));assert(!ul_fat_spawn_linked(&t,&fs,"EDITOR  EXE",0,0,0));assert(!live);const char*names[]={"EDITOR  EXE","DBFDES  EXE","DBFEDIT EXE"};for(unsigned k=0;k<3;k++){ul_pe pe;ul8*f;ul32 n,iat,addr,pte,*pg;assert(ul_fat_image(&fs,names[k],&be,&f,&n)&&ul_pe_parse(f,n,&pe));be.release(be.ctx,f);s=ul_fat_spawn_linked(&t,&fs,names[k],0,&dep,1);assert(s&&ul_user_range(&p,s->space,s->entry,1,0)&&ul_user_range(&p,s->space,0x61001000,1,0));iat=pe.dir[12][0];assert(iat);pte=mapped(s->space,s->base+iat);assert((pte&7)==5);pg=ph(0,pte&~4095u);addr=ul_get32((ul8*)pg+(iat&4095));assert(addr>=0x61001000&&addr<0x61002000);assert(ul_process_exit(&t,s->pid,0)&&ul_process_reap(&t,s->pid));assert(!live);for(unsigned i=1;i<96;i++)assert(!used[i]);}fclose(d);return 0;}''')
   subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(d),str(t/'test.c'),*(str(d/n) for n in ('pe_image.c','process.c','dll.c','platform.c','launch.c')),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True);subprocess.run([str(t/'test'),str(t/'disk'),*(str(dist/n) for n in ('TVISION.DLL','EDITOR.EXE','DBFDES.EXE','DBFEDIT.EXE'))],check=True)
