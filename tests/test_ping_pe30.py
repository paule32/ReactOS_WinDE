"""Build the real PE32 artifact, exercise its FAT32 loader and command path.
Host dispatch runs the same application source compiled for the host ABI;
actual i386 guest execution requires QEMU/NASM. No external network access."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import pathlib
import shutil
import struct
import subprocess
import tempfile
import unittest
from tests.test_native import FS, IO, File
from tests.test_usb_console30 import State
from tests.test_compositor import constants
from tools.make_hdd import create
from tools.import_file import import_root
from tools.build_ping import build, BASE

ROOT=pathlib.Path(__file__).resolve().parents[1]
U=C.c_uint32;P=C.c_void_p
@unittest.skipUnless(all(shutil.which(x) for x in ('gcc','ld','objcopy')),'GNU tools required')
class PingPE30(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=pathlib.Path(cls.tmp.name)
        cls.data=build('gcc','ld','objcopy',p/'ping.exe',p/'ping_image_generated.h')
        shim=p/'shim.c';shim.write_text('#include "network.h"\nnet_state* native_net_state(void){return 0;}\n')
        native=ROOT/'src/native';src=[native/'ping_pe.c',native/'console.c',native/'console_net.c',native/'fat32.c',native/'network/network.c',native/'network/dns.c',ROOT/'src/apps/ping/ping.c',shim]
        so=p/'ping.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-DREDE_NETWORK30=1','-DREDE_PING_PE=1','-DREDE_PING_PE_HOST_TEST=1','-I',str(p),'-I',str(native/'network'),*map(str,src),'-o',str(so)],check=True)
        cls.L=C.CDLL(str(so));L=cls.L
        L.fat_mount.argtypes=[C.POINTER(FS),P,IO,IO,U]
        L.ping_pe_map.argtypes=[P,U,P,U,P,U]
        L.ping_pe_install.argtypes=[C.POINTER(FS),P,U]
        L.ping_pe_read.argtypes=[C.POINTER(FS),P,U,C.POINTER(U)]
        L.native_ping_install.argtypes=[C.POINTER(FS)]
        L.fat_open.argtypes=[C.POINTER(FS),C.c_char_p,C.POINTER(File)]
        L.fat_write.argtypes=[C.POINTER(File),P,U,C.POINTER(U)]
        L.con_init.argtypes=[C.POINTER(State)];L.con_init.restype=None
        L.con_key.argtypes=[C.POINTER(State),U,P,C.POINTER(FS)]
        L.con_net_tick.argtypes=[C.POINTER(State),P,U]
        L.con_view.argtypes=[C.POINTER(State),U,U,P,C.POINTER(U)]
        L.con_view.restype=None
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def test_pe32_image_and_memory_layout(self):
        f=self.data;self.assertEqual(f[:2],b'MZ');self.assertEqual(f[128:134],b'PE\0\0L\x01')
        self.assertEqual(struct.unpack_from('<H',f,0x98)[0],0x10b)
        self.assertEqual(struct.unpack_from('<I',f,0x98+28)[0],BASE)
        self.assertEqual(struct.unpack_from('<I',f,0x98+16)[0],4096)
        self.assertIn(b'Usage: PING.EXE',f)
        c=constants();self.assertEqual(c['COMP_PING_IMAGE'],BASE)
        self.assertLessEqual(c['COMP_CLIPBOARD']+8264,BASE)
        self.assertEqual(BASE+8192,c['COMP_MOVE_BG'])
        self.assertLessEqual(c['COMP_MOVE_BG']+800*566*2,c['COMP_BASE']+c['COMP_EXT_BYTES'])
    def test_trusted_mapper_and_corruption(self):
        f=self.data;image=C.create_string_buffer(8192)
        self.assertEqual(self.L.ping_pe_map(f,len(f),f,len(f),image,len(image)),0)
        self.assertEqual(image.raw[:512],f[:512]);self.assertEqual(image.raw[512:4096],bytes(3584))
        self.assertEqual(image.raw[4096:4096+len(f)-512],f[512:]);self.assertEqual(image.raw[4096+len(f)-512:],bytes(8192-4096-len(f)+512))
        for off in (0,0x98+28,0x98+16,512,len(f)-1):
            bad=bytearray(f);bad[off]^=1;image.raw=b'Z'*8192
            self.assertEqual(self.L.ping_pe_map(bytes(bad),len(f),f,len(f),image,8192),-1)
            self.assertEqual(image.raw,b'Z'*8192)
        # Even identical input/trusted buffers must have structurally valid PE headers.
        for off in (0,0x98+28,0x98+16,0x98+224+20):
            bad=bytearray(f);bad[off]^=1
            self.assertEqual(self.L.ping_pe_map(bytes(bad),len(f),bytes(bad),len(f),image,8192),-1)
        self.assertEqual(self.L.ping_pe_map(f,len(f)-1,f,len(f),image,8192),-1)
        self.assertEqual(self.L.ping_pe_map(f,len(f),f,len(f),image,8191),-1)
    def test_fat32_install_and_console_dispatch(self):
        with tempfile.TemporaryDirectory() as d:
            path=pathlib.Path(d)/'disk.img';create(path)
            with path.open('r+b') as disk:
                @IO
                def rd(_,l,b):
                    disk.seek(l*512);C.memmove(b,disk.read(512),512);return 0
                @IO
                def wr(_,l,b):
                    disk.seek(l*512);disk.write(C.string_at(b,512));return 0
                fs=FS();self.assertEqual(self.L.fat_mount(C.byref(fs),None,rd,wr,1048576),0)
                state=State();self.L.con_init(C.byref(state))
                def cmd(s):
                    for k in s.encode(): self.assertEqual(self.L.con_key(C.byref(state),k,None,C.byref(fs)),0)
                    self.assertEqual(self.L.con_key(C.byref(state),13,None,C.byref(fs)),0)
                def text():
                    b=C.create_string_buffer(8192);m=(U*4)();self.L.con_view(C.byref(state),100,64,b,m)
                    return '\n'.join(b.raw[i*128:(i+1)*128].split(b'\0')[0].decode('ascii') for i in range(64))
                cmd('ping.exe 127.0.0.1');self.assertIn('file missing',text());self.assertEqual(state.job.phase,0)
                self.assertEqual(self.L.native_ping_install(C.byref(fs)),1)
                self.assertEqual(self.L.native_ping_install(C.byref(fs)),0)
                buf=C.create_string_buffer(4608);n=U()
                self.assertEqual(self.L.ping_pe_read(C.byref(fs),buf,4608,C.byref(n)),0);self.assertEqual(buf.raw[:n.value],self.data)
                cmd('ping.exe /?');self.assertIn('Usage: PING.EXE',text())
                cmd('ping -n 0 127.0.0.1');self.assertEqual(state.job.phase,0)
                cmd('C:\\PING.EXE -n 2 127.0.0.1');self.assertEqual(state.job.total,2)
                self.L.con_net_tick(C.byref(state),None,100);self.L.con_net_tick(C.byref(state),None,200)
                self.assertEqual(state.job.phase,0);self.assertIn('Sent = 2, Received = 2, Lost = 0',text())
                # Modify one byte of the file: no execution and no automatic overwrite.
                f=File();self.assertEqual(self.L.fat_open(C.byref(fs),b'PING    EXE',C.byref(f)),0)
                self.assertEqual(self.L.fat_write(C.byref(f),b'X',1,C.byref(n)),0)
                self.assertEqual(self.L.native_ping_install(C.byref(fs)),0)
                cmd('ping.exe -n 1 127.0.0.1');self.assertIn('incompatible or modified program',text());self.assertEqual(state.job.phase,0)

    def test_explicit_offline_upgrade(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d);path=p/'disk.img';create(path)
            exe=p/'ping.exe';exe.write_bytes(b'old executable')
            import_root(path,exe,'PING.EXE')
            exe.write_bytes(self.data)
            with self.assertRaises(FileExistsError):import_root(path,exe,'PING.EXE')
            with self.assertRaises(ValueError):import_root(path,exe,'OTHER.EXE',True)
            import_root(path,exe,'PING.EXE',True)
            with path.open('r+b') as disk:
                @IO
                def rd(_,l,b):
                    disk.seek(l*512);C.memmove(b,disk.read(512),512);return 0
                @IO
                def wr(_,l,b):
                    disk.seek(l*512);disk.write(C.string_at(b,512));return 0
                fs=FS();self.assertEqual(self.L.fat_mount(C.byref(fs),None,rd,wr,1048576),0)
                buf=C.create_string_buffer(4608);n=U()
                self.assertEqual(self.L.ping_pe_read(C.byref(fs),buf,4608,C.byref(n)),0)
                self.assertEqual(buf.raw[:n.value],self.data)
                disk.seek(fs.fat*512);a=disk.read(fs.spf*512);b=disk.read(fs.spf*512)
                self.assertEqual(a,b);self.assertEqual(struct.unpack_from('<I',a,12)[0]&0xfffffff,0)
