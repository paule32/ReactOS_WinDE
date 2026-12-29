"""Exercise the actual boot font selection/weighting with a mock ISO and real TTF staging."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest, os, io, contextlib
from unittest.mock import patch
from tools.desktop_assets156 import stage_iso_assets
ROOT=Path(__file__).resolve().parents[1]

class EditorFont163(unittest.TestCase):
    def test_select_and_weight(self):
        if not shutil.which('gcc'): self.skipTest('gcc missing')
        s=(ROOT/'src/kernel/userland/boot/desktop153.inc').read_text()
        routines=s[s.index('static void desktop_mono_weight163'):s.index('static void desktop_mono158(')]
        harness=r'''
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t ul8; typedef uint32_t ul32;
typedef struct {int iso;void *env;} shell_state54;
typedef struct {ul32 flags,size;} iso_node55;
static unsigned scenario,selected,allocs;
static char logbuf[4096];
static void message(const char*s){strcat(logbuf,s);}
static int iso_lookup55(int*fs,const char*name,iso_node55*f){
 (void)fs;f->flags=0;f->size=1;
 if(strstr(name,"CONSOLAS.TTF")&&scenario==0){selected=4;return 1;}
 if(strstr(name,"consolab.ttf")&&(scenario==0||scenario==2)){selected=1;return 1;}
 if(strstr(name,"courbd.ttf")&&scenario==2){selected=2;return 1;}
 if(strstr(name,"consola.ttf")&&scenario==1){selected=3;return 1;}
 return 0;
}
static void*allocate(void*e,ul32 n){(void)e;allocs++;return malloc(n);}
static void release(void*e,void*p){(void)e;allocs--;free(p);}
static int iso_read55(int*fs,iso_node55*f,ul32 off,ul8*p,ul32 n){(void)fs;(void)f;(void)off;assert(n==1);*p=selected;return 1;}
static int raster(ul8*a,const ul8*d,ul32 n){assert(n==1);if(scenario==2&&*d==1)return -1;memset(a,0,95*257);a[1+2*16+3]=180;a[1+2*16+8]=220;return 1;}
'''
        main=r'''
int main(void){
 shell_state54 s={0}; ul8 mem[95*257+3],*a=mem+1;
 for(scenario=0;scenario<4;scenario++){
  memset(mem,0,sizeof mem);mem[0]=0xa5;mem[sizeof mem-1]=0x5a;logbuf[0]=0;
  desktop_mono_load163(&s,a,raster);assert(!allocs);assert(mem[0]==0xa5&&mem[sizeof mem-1]==0x5a);
  assert(a[95*257]==(scenario!=3));
  if(scenario==0){assert(strstr(logbuf,"EDITOR FONT FILE: /WIN32/FONTS/CONSOLAS.TTF\n"));assert(strstr(logbuf,"EDITOR FONT: CONSOLAS\n"));assert(a[1+2*16+4]==0);}
  if(scenario==1){assert(strstr(logbuf,"EDITOR FONT: CONSOLAS\n"));assert(a[1+2*16+4]==0);assert(!a[1+2*16+5]);assert(!a[1+2*16+9]);}
  if(scenario==2){assert(strstr(logbuf,"READ OR RASTER FAILED"));assert(strstr(logbuf,"EDITOR FONT: COURIER NEW BOLD"));}
  if(scenario==3)assert(strstr(logbuf,"BITMAP FALLBACK"));
 }
 return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p=Path(d); (p/'h.c').write_text(harness+routines+main)
            subprocess.run(['gcc','-Wall','-Wextra','-Werror',str(p/'h.c'),'-o',str(p/'h')],check=True)
            subprocess.run([str(p/'h')],check=True)

    def test_regular_consolas_canonical_iso_name(self):
        with tempfile.TemporaryDirectory() as d, patch.dict(os.environ,{'REDE_FONT_DIR':'','REDE_START_ICON_DIR':''}):
            root=Path(d)/'source'; tree=Path(d)/'iso'; (root/'data/fonts').mkdir(parents=True)
            shutil.copytree(ROOT/'assets/start155',root/'assets/start155')
            fonts=root/'data/fonts'
            (fonts/'consola.ttf').write_bytes(b'alias regular')
            with contextlib.redirect_stdout(io.StringIO()): stage_iso_assets(tree,root)
            self.assertEqual((tree/'WIN32/FONTS/CONSOLAS.TTF').read_bytes(),b'alias regular')
            (fonts/'Consolas.ttf').write_bytes(b'exact regular')
            with contextlib.redirect_stdout(io.StringIO()): stage_iso_assets(tree,root)
            self.assertEqual((tree/'WIN32/FONTS/CONSOLAS.TTF').read_bytes(),b'exact regular')

    def test_real_native_raster(self):
        import ctypes as C
        if not shutil.which('gcc'): self.skipTest('gcc missing')
        paths=[Path('/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf'),
               Path('/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf')]
        if not all(p.is_file() for p in paths): self.skipTest('host test fonts unavailable')
        with tempfile.TemporaryDirectory() as d:
            so=Path(d)/'native.so'
            subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',
                            *map(str,(ROOT/'src/native').glob('*.c')),'-o',str(so)],check=True)
            lib=C.CDLL(str(so));f=lib.native_mono_prepare163
            f.argtypes=[C.c_void_p,C.c_void_p,C.c_uint32];f.restype=C.c_int
            weights=[]
            for path in paths:
                atlas=(C.c_ubyte*(95*257+2))();atlas[0]=0xa5;atlas[-1]=0x5a
                data=path.read_bytes();self.assertEqual(f(C.byref(atlas,1),data,len(data)),1)
                self.assertEqual((atlas[0],atlas[-1]),(0xa5,0x5a))
                # Compare the real 9px-wide visible masks, not discarded columns.
                weight=0
                for c in range(32,127):
                    off=1+(c-32)*257
                    self.assertGreater(atlas[off],0)
                    alpha=sum(atlas[off+1+y*16+x] for y in range(16) for x in range(9))
                    self.assertEqual(alpha>0,c!=32)
                    weight+=alpha
                weights.append(weight)
            self.assertGreater(weights[1],weights[0])

    def test_iso_stages_bold_and_warns_when_missing(self):
        with tempfile.TemporaryDirectory() as d, patch.dict(os.environ,{'REDE_FONT_DIR':'','REDE_START_ICON_DIR':''}):
            root=Path(d)/'source'; tree=Path(d)/'iso'; (root/'data/fonts').mkdir(parents=True)
            shutil.copytree(ROOT/'assets/start155',root/'assets/start155')
            # Staging copies bytes; validation is the guest rasterizer's responsibility.
            (root/'data/fonts/Consolas-Bold.ttf').write_bytes(b'test face')
            (root/'data/fonts/courbd.ttf').write_bytes(b'other face')
            out=io.StringIO()
            with contextlib.redirect_stdout(out): self.assertEqual(stage_iso_assets(tree,root),(2,0))
            self.assertEqual((tree/'WIN32/FONTS/consolas-bold.ttf').read_bytes(),b'test face')
            self.assertIn('ISO FONT: /WIN32/FONTS/consolas-bold.ttf',out.getvalue())
            self.assertNotIn('no supported editor TTF',out.getvalue())
            for f in (root/'data/fonts').glob('*.ttf'): f.unlink()
            with contextlib.redirect_stdout(out): stage_iso_assets(tree,root)
            self.assertIn('no supported editor TTF',out.getvalue())
