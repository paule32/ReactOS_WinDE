"""Stage 180: disk gauge colors, clipping and full-range block arithmetic."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, shutil, subprocess, tempfile, unittest
from test_retro30 import Renderers, ROOT, W, H, BLUE, BLACK, WHITE, rgb

RED=rgb(238,71,29)

@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class DiskGauge180(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=pathlib.Path(cls.tmp.name)
        (p/'gauge.c').write_text('''#include "src/native/retro/retro.c"
unsigned fill(unsigned f,unsigned t,unsigned h){return amiga_disk_fill180(f,t,h);}
void setup(void){
 external174=1;free177=1;total177=100;request174.context_slot=-1;request174.dialog=0;request174.format_progress=0;
 for(int i=0;i<WB_WINDOWS;i++){win[i].open=0;order[i]=i;}
 win[0]=(Win){60,90,240,200,1,A177_DRAWER,0,0,-1};
 win[1]=(Win){330,90,240,200,1,A177_DRAWER,0,0,-1};
 request174.drawers[0]=(amiga_drawer177){0};
 request174.drawers[1]=(amiga_drawer177){0};
 front=1;selection=-1;selected_window=-1;
}
void gauge(int slot,int drive,unsigned f,unsigned t){
 request174.drawers[slot].drive=drive;
 request174.drawers[slot].free_blocks=f;request174.drawers[slot].total_blocks=t;
}
void repaint(void){publish();}
void redraw_gauge(int slot){Win*v=win+slot;int y=v->y+screen_offset();
 damage_l=v->x+5;damage_r=damage_l+9;damage_t=y+39;damage_b=y+v->h-39;
 draw_scene();copy_rect(damage_l,damage_t,damage_r-damage_l,damage_b-damage_t);
 damage_l=damage_t=0;damage_r=W;damage_b=H;full_clip();cursor();}
''')
        dst=p/'gauge.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(p/'gauge.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst));cls.lib.retro_wb_start.argtypes=[C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32,C.c_void_p,C.c_void_p,C.c_uint32]
        cls.lib.fill.argtypes=[C.c_uint]*3;cls.lib.fill.restype=C.c_uint
        cls.lib.gauge.argtypes=[C.c_int,C.c_int,C.c_uint,C.c_uint]
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    setUp=Renderers.setUp;start=Renderers.start;guards=Renderers.guards;pixel=Renderers.pixel
    def test_exact_ratio_and_large_disks(self):
        for total in (1,1756,65536,0x80000000,0xffffffff):
            for free in (0,1,total//2,total-1,total,total+1):
                if free>0xffffffff:continue
                for h in (0,12,122,522):
                    self.assertEqual(self.lib.fill(free,total,h),max(0,total-free)*h//total)
        self.assertEqual(self.lib.fill(0,0,122),0)
    def test_all_df_gauges_and_markers(self):
        self.start();self.lib.setup()
        for drive in range(10):
            for free in (1756,1317,878,439,0):
                self.lib.gauge(0,drive,free,1756);self.lib.gauge(1,(drive+1)%10,1756-free,1756);self.lib.repaint()
                for slot,f in ((0,free),(1,1756-free)):
                    x=(60,330)[slot]+5;top=129;h=122;fill=(1756-f)*h//1756
                    for y in range(top,top+h):
                        color=RED if y>=top+h-fill else BLUE
                        self.assertEqual(self.scene[y*W+x],color,(drive,free,slot,x,y))
                        self.assertEqual(self.fb[y*self.stride+x],color)
                    for y0 in (113,251):
                        self.assertEqual(self.pixel(x,y0),BLACK)
                        self.assertIn(WHITE,[self.pixel(xx,yy) for xx in range(x,x+9) for yy in range(y0,y0+16)])
        self.guards()
    def test_single_directory_visible(self):
        self.start();self.lib.setup();self.lib.gauge(0,0,1756,1756);self.lib.gauge(1,1,1755,1756);self.lib.repaint()
        self.assertEqual(self.pixel(65,250),BLUE)
        self.assertEqual(self.pixel(335,249),BLUE)
        self.assertEqual(self.pixel(335,250),RED)
        self.assertEqual(self.pixel(335,251),BLACK)
        self.guards()
    def test_clipped_gauge_matches_full_redraw(self):
        self.start();self.lib.setup();self.lib.gauge(0,0,1756,1756);self.lib.gauge(1,1,878,1756);self.lib.repaint()
        self.lib.gauge(0,0,439,1756);self.lib.redraw_gauge(0)
        partial=C.string_at(self.scene,W*H*2);fb=C.string_at(self.fb,self.stride*H*2)
        self.lib.repaint();self.assertEqual(partial,C.string_at(self.scene,W*H*2));self.assertEqual(fb,C.string_at(self.fb,self.stride*H*2));self.guards()
