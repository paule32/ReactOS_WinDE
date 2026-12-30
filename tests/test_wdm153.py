"""Stage 153: execute WDM/USER32 policy and the actual console wheel routing."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from test_ui_font30 import run_x86
from tools.pack_pe120 import PE, u32

ROOT=Path(__file__).resolve().parents[1]
WM=ROOT/'src/kernel/wm'
class Wire(C.Structure):
    _fields_=[(k,C.c_uint32 if k in ('version','op','flags','id') else C.c_int32) for k in 'version op x y w h a b c d flags id result rx ry rw rh work_width work_height'.split()]

@unittest.skipUnless(shutil.which('cc'),'C compiler needed')
class DesktopPolicy(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=Path(cls.tmp.name)
        (p/'gate.c').write_text('#include <stdint.h>\nuint32_t RedeDesktopVersion(void){return 2;}\n')
        subprocess.run(['cc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',str(p/'gate.c'),*(str(ROOT/x) for x in ('src/userland/wdm/policy.c','src/userland/wdm/host.c','src/userland/user32/user32.c')),'-o',str(p/'wdm.so')],check=True)
        cls.lib=C.CDLL(str(p/'wdm.so'));cls.entry=cls.lib.desktop_entry;cls.entry.argtypes=[C.POINTER(Wire)];cls.entry.restype=C.c_uint32
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def request(self,op,valid=True,**kw):
        q=Wire(version=2,op=op,x=100,y=60,w=300,h=260,work_width=800,work_height=566)
        for k,v in kw.items():setattr(q,k,v)
        before=bytes(q)[:48]+bytes(q)[68:];self.assertEqual(self.entry(C.byref(q)),0 if valid else 1);self.assertEqual(bytes(q)[:48]+bytes(q)[68:],before);return q
    def test_wire_and_wheel(self):
        self.assertEqual(C.sizeof(Wire),76);self.request(0)
        for n in (-128,-2,0,1,127):self.assertEqual(self.request(1,a=n).result,n*3)
        self.request(1,False,a=128);self.request(1,False,version=1)
    def test_frame(self):
        for x,y,z,result in [(244,7,0,1),(262,7,0,2),(280,7,0,3),(0,0,0,21),(298,250,0,26),(10,100,0,0),(0,0,1,0)]:
            self.assertEqual(self.request(2,x=x,y=y,flags=z).result,result)
    def test_toggle(self):
        q=self.request(3);self.assertEqual((q.rx,q.ry,q.rw,q.rh),(0,0,800,566))
        q=self.request(3,x=0,y=0,w=800,h=566,flags=1,a=100,b=60,c=300,d=260);self.assertEqual((q.rx,q.ry,q.rw,q.rh),(100,60,300,260))
    def test_native_work_area(self):
        geometry=dict(work_width=1920,work_height=1046)
        q=self.request(3,**geometry)
        self.assertEqual((q.rx,q.ry,q.rw,q.rh),(0,0,1920,1046))
        q=self.request(4,x=1100,y=700,a=1800,b=1200,**geometry)
        self.assertEqual((q.rx,q.ry),(1800,1025))
        q=self.request(5,x=1000,y=500,a=1600,b=800,flags=10,id=3,**geometry)
        self.assertEqual((q.rw,q.rh),(920,546))
        self.request(3,False,work_width=1921,work_height=1046)

    def test_move(self):
        self.assertEqual(self.request(4,a=107,b=60).result,0)
        self.assertEqual(self.request(4,a=108,b=60).result,1)
        self.assertEqual(self.request(4,a=103,b=60,flags=3).result,1)
        self.assertEqual(self.request(4,a=103,b=60,flags=2).result,0)
        q=self.request(4,a=900,b=-50);self.assertEqual((q.rx,q.ry),(779,0))
    def test_resize(self):
        q=self.request(5,w=400,h=300,a=200,b=200,flags=5,id=1);self.assertEqual((q.rx,q.ry,q.rw,q.rh),(200,100,300,260))
        self.assertEqual(q.rx+q.rw,500);self.assertEqual(q.ry+q.rh,360)
        q=self.request(5,a=800,b=600,flags=10,id=3);self.assertEqual((q.rw,q.rh),(700,506))
        self.request(5,id=4,flags=1);self.request(5,id=128,flags=1);self.request(5,False,id=129,flags=1);self.request(5,False,id=1,flags=3)
    def test_cycle(self):
        for a,id,expect in [(14,1,2),(10,1,3),(10,3,1),(4,2,2),(0,0,0),(1<<12,3,12),((1<<12)|2,12,1)]:self.assertEqual(self.request(6,a=a,id=id).result,expect)

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 bridge required')
class WheelRoute(unittest.TestCase):
    def test_actual_routing(self):
        from test_desktop155 import stage30
        code=stage30((WM/'consolewheel153.asm').read_text())
        # The 32-bit event/window pointer is stored below 4 GiB by the harness.
        data='''
wm_button: .long 0
console_right: .long 0
wm_drag: .long 0
wm_resize_id: .long 0
console_scroll_capture: .byte 0
console_select_capture: .byte 0
sh_menu: .byte 0
wm_system_menu: .long 0
app_menu_owner: .long 0
console_menu: .byte 0
comp_ready: .byte 1
CON6_MAGIC: .long 0x364e4f43
gfx_cursor_x: .long 150
gfx_cursor_y: .long 150
hit: .long 3
hidden: .long 0
scrolled: .long 0
calls: .long 0
win: .long 100,60,300,260
event: .long 2,0,0,0x100
.equ WM_X,0
.equ WM_Y,4
.equ WM_W,8
.equ WM_H,12
.equ CON_CLIENT_TOP,43
comp_work_h352: .long 566
'''
        harness='''
.global _start
_start:
 mov edi,OFFSET FLAT:event
 mov eax,123
 call console_wheel153
 jnc fail
 cmp eax,123
 jne fail
 cmp edi,OFFSET FLAT:event
 jne fail
 cmp DWORD PTR [scrolled],3
 jne fail
 mov DWORD PTR [event+12],0xfe00
 call console_wheel153
 jnc fail
 cmp DWORD PTR [scrolled],-6
 jne fail
 mov DWORD PTR [hit],2
 call console_wheel153
 jc fail
 mov DWORD PTR [hit],3
 mov DWORD PTR [hidden],1
 call console_wheel153
 jc fail
 mov DWORD PTR [hidden],0
 mov DWORD PTR [gfx_cursor_y],80
 call console_wheel153
 jc fail
 mov DWORD PTR [gfx_cursor_y],150
 mov BYTE PTR [sh_menu],1
 call console_wheel153
 jc fail
 mov BYTE PTR [sh_menu],0
 mov DWORD PTR [event+12],0x101
 call console_wheel153
 jc fail
 cmp DWORD PTR [calls],2
 jne fail
 xor edi,edi
 jmp quit
fail: mov edi,1
quit: mov eax,60
 syscall
wm_hit: mov eax,DWORD PTR [hit]
 ret
sh_visible: mov edi,OFFSET FLAT:win
 cmp DWORD PTR [hidden],1
 je invis
 clc
 ret
invis: stc
 ret
console_scroll: mov DWORD PTR [scrolled],eax
 inc DWORD PTR [calls]
 ret
'''
        code='\n'.join(x for x in data.splitlines() if x.startswith('.equ '))+'\n'+code
        data='\n'.join(x for x in data.splitlines() if not x.startswith('.equ '))+'\n'
        # The GAS bridge rewrites dot labels, so use NASM equ syntax.
        code=re.sub(r'^\.equ (\w+),(.+)$',r'\1 equ \2',code,flags=re.M)
        self.assertEqual(run_x86(code,data,harness),0)

class PEChain(unittest.TestCase):
    def test_import_chain_and_manifest(self):
        from tools.build_shell54 import DESKTOP_NAMES,NET_NAMES,NET_APPS
        from tools.net_manifest70 import files
        self.assertTrue(set(DESKTOP_NAMES)<=set(NET_NAMES));self.assertFalse(set(DESKTOP_NAMES)&set(NET_APPS))
        p=ROOT/'dist/shell54'
        if not all((p/x).exists() for x in DESKTOP_NAMES):self.skipTest('Run tools/build_shell54.py first')
        self.assertTrue(set(DESKTOP_NAMES)<=set(files(p)))
        for a,b in [('WDMHOST.EXE','USER32.DLL'),('USER32.DLL','WDM.DLL'),('WDM.DLL','KERNEL32.DLL')]:
            pe=PE((p/a).read_bytes());image=pe.mapped();r,z=pe.dirs[1];names=[]
            for i in range(r,r+z,20):
                n=u32(image,i+12)
                if not n:break
                names.append(bytes(image[n:]).split(b'\0',1)[0].decode().upper())
            self.assertIn(b,names)

    @unittest.skipUnless(shutil.which('cc'),'C compiler needed')
    def test_actual_loader(self):
        p=ROOT/'dist/shell54'
        if not (p/'WDMHOST.EXE').is_file():self.skipTest('Run tools/build_shell54.py first')
        k=ROOT/'src/kernel/userland'
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'loader'
            subprocess.run(['cc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(k),str(ROOT/'src/tests/wdm153_host.c'),*(str(x) for x in sorted(k.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe),str(p)],check=True)

if __name__=='__main__':unittest.main()
