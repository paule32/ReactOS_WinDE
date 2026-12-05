"""Offline FAT mirror recovery and actual C driver fault injection."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from tools.make_hdd import create
from tools.import_file import import_root
from tools.repair_fat import Geometry, read_mirrors, inspect, repair, entry
from tests.test_native import IO, FS, File

ROOT=Path(__file__).resolve().parents[1]


def digest(path):
    with path.open('rb') as f:
        h=hashlib.sha256()
        for block in iter(lambda:f.read(1024*1024),b''):
            h.update(block)
        return h.hexdigest()


class OfflineRepair(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory();self.addCleanup(tmp.cleanup)
        self.dir=Path(tmp.name);self.image=self.dir/'disk.img';create(self.image,272)
        self.out=self.dir/'repaired.img';self.source=self.dir/'arial.ttf'
        self.payload=bytes(range(256))*35
        self.source.write_bytes(self.payload)
        import_root(self.image,self.source,'ARIAL.TTF')
        with self.image.open('rb') as f:
            self.g=Geometry.read(f);self.fats=read_mirrors(f,self.g)
            f.seek(self.g.cluster_offset(2));e=f.read(32)
            self.first=(struct.unpack_from('<H',e,20)[0]<<16)|struct.unpack_from('<H',e,26)[0]
        self.last=entry(self.fats[0],entry(self.fats[0],self.first))
        self.messages=[]
    def set_fat(self,n,c,value):
        with self.image.open('r+b') as f:
            f.seek(self.g.fat_offset(n)+4*c);f.write(struct.pack('<I',value))
    def recover(self,expected,source_fat=None):
        before=digest(self.image)
        self.assertEqual(repair(self.image,emit=self.messages.append,source_fat=source_fat),expected)
        self.assertFalse(self.out.exists());self.assertEqual(digest(self.image),before)
        self.assertEqual(repair(self.image,self.out,source_fat,emit=self.messages.append),expected)
        self.assertEqual(digest(self.image),before)
        with self.image.open('rb') as src, self.out.open('rb') as dst:
            self.assertEqual(read_mirrors(dst,self.g),[read_mirrors(src,self.g)[expected-1]]*2)
            # Everything outside FAT mirrors must be unchanged, including old file data.
            for offset,end in [(0,self.g.fat_offset(1)),(self.g.data*512,self.g.size)]:
                src.seek(offset);dst.seek(offset)
                for pos in range(offset,end,1024*1024):
                    n=min(1024*1024,end-pos);self.assertEqual(src.read(n),dst.read(n))
            report=inspect(dst,self.g,read_mirrors(dst,self.g)[0],1)
            self.assertTrue(report.valid,report.errors)
        import_root(self.out,self.source,'ARIALBD.TTF')
        with self.out.open('rb') as f:
            a,b=read_mirrors(f,self.g);self.assertEqual(a,b)
            report=inspect(f,self.g,a,1);self.assertTrue(report.valid);self.assertEqual(report.files,2)
            c=self.first;data=bytearray()
            while c<0xffffff8:
                f.seek(self.g.cluster_offset(c));data.extend(f.read(self.g.cb));c=entry(a,c)
            self.assertEqual(data[:len(self.payload)],self.payload)
    def test_second_copy_valid_and_import_succeeds(self):
        self.set_fat(1,self.first,0)
        with self.assertRaisesRegex(ValueError,'FAT mirrors differ'):
            import_root(self.image,self.source,'ARIALBD.TTF')
        self.recover(2)
    def test_first_copy_valid(self):
        self.set_fat(2,self.first,self.first)  # cycle
        self.recover(1)
    def test_unreferenced_allocation_preserved(self):
        self.set_fat(2,30,0xfffffff)
        self.recover(2)
        with self.out.open('rb') as f:self.assertEqual(entry(read_mirrors(f,self.g)[0],30),0xfffffff)
    def test_both_plausible_but_live_chains_differ(self):
        # FAT2 substitutes a different final cluster. Both chains have capacity.
        middle=entry(self.fats[0],self.first)
        self.set_fat(2,middle,30);self.set_fat(2,30,0xfffffff)
        self.assertIsNone(repair(self.image,emit=self.messages.append))
        with self.assertRaisesRegex(ValueError,'reachable chains differ'):
            repair(self.image,self.out,emit=self.messages.append)
        self.assertFalse(self.out.exists())
        self.recover(1,1)
    def test_both_invalid_and_explicit_invalid_refused(self):
        self.set_fat(1,self.first,0);self.set_fat(2,self.first,self.first)
        self.assertIsNone(repair(self.image,emit=self.messages.append))
        with self.assertRaisesRegex(ValueError,'neither FAT'):
            repair(self.image,self.out,emit=self.messages.append)
        with self.assertRaisesRegex(ValueError,'failed structural checks'):
            repair(self.image,self.out,1,emit=self.messages.append)
        self.assertFalse(self.out.exists())
    def test_no_overwrite(self):
        self.out.write_bytes(b'protected');before=digest(self.image)
        with self.assertRaises(FileExistsError):repair(self.image,self.out,emit=self.messages.append)
        with self.assertRaisesRegex(ValueError,'output must be a new file'):
            repair(self.image,self.image,emit=self.messages.append)
        self.assertEqual(digest(self.image),before);self.assertEqual(self.out.read_bytes(),b'protected')
    def test_nested_directory_validation(self):
        # Place a root subdirectory with a file whose chain is too short in FAT2.
        g=self.g
        with self.image.open('r+b') as f:
            def dent(name,c,size,attr):
                e=bytearray(32);e[:11]=name;e[11]=attr;struct.pack_into('<H',e,26,c);struct.pack_into('<I',e,28,size);return e
            f.seek(g.cluster_offset(2)+32);f.write(dent(b'FONTS      ',30,0,16))
            f.seek(g.cluster_offset(30));f.write(dent(b'ARIALBD TTF',31,5000,32))
        for n in (1,2):
            self.set_fat(n,30,0xfffffff);self.set_fat(n,31,32);self.set_fat(n,32,0xfffffff)
        self.set_fat(2,31,0xfffffff)
        with self.image.open('rb') as f:
            a,b=read_mirrors(f,g);r=inspect(f,g,a,1);self.assertTrue(r.valid);self.assertEqual(r.dirs,2);self.assertEqual(r.files,2)
            r=inspect(f,g,b,2);self.assertFalse(r.valid);self.assertIn('capacity',r.errors[-1])
        self.assertEqual(repair(self.image,emit=self.messages.append),1)
    def test_cross_link_refused(self):
        with self.image.open('r+b') as f:
            f.seek(self.g.cluster_offset(2));e=bytearray(f.read(32));e[:11]=b'OTHER   TTF';f.write(e)
        self.assertIsNone(repair(self.image,emit=self.messages.append))
        self.assertTrue(any('cross-link' in m for m in self.messages))


@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class DriverMirror(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=Path(cls.tmp.name)/'native.so'
        subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',
                        *map(str,(ROOT/'src/native').glob('*.c')),'-o',str(p)],check=True)
        cls.lib=C.CDLL(str(p));cls.lib.fat_mount.argtypes=[C.POINTER(FS),C.c_void_p,IO,IO,C.c_uint32]
        cls.lib.native_attach.argtypes=[C.c_void_p,IO,IO,C.c_uint32,C.c_void_p,C.POINTER(C.c_uint32)]
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def setUp(self):
        tmp=tempfile.TemporaryDirectory();self.addCleanup(tmp.cleanup)
        p=Path(tmp.name)/'disk.img';create(p,272)
        self.path=p;self.fp=p.open('r+b');self.addCleanup(self.fp.close);self.g=Geometry.read(self.fp)
        self.fail=None;self.fail_read=None;self.writes=[]
        @IO
        def rd(_,l,b):
            if l==self.fail_read:return -1
            self.fp.seek(l*512);C.memmove(b,self.fp.read(512),512);return 0
        @IO
        def wr(_,l,b):
            self.writes.append(l)
            if l==self.fail:return -1
            self.fp.seek(l*512);self.fp.write(C.string_at(b,512));return 0
        self.rd,self.wr=rd,wr;self.fs=FS()
    def mount(self):return self.lib.fat_mount(C.byref(self.fs),None,self.rd,self.wr,self.g.size//512)
    def alloc(self):return self.lib.fat_alloc_cluster(C.byref(self.fs),C.byref(C.c_uint32()))
    def corrupt(self,c=3):
        self.fp.seek(self.g.fat_offset(2)+4*c);self.fp.write(struct.pack('<I',0xfffffff))
    def test_mount_detects_mismatch_no_writes(self):
        self.corrupt();self.assertEqual(self.mount(),-2);self.assertFalse(self.fs.write)
        reg=C.create_string_buffer(4736);n=C.c_uint32(2)
        self.assertEqual(self.lib.native_attach(None,self.rd,self.wr,self.g.size//512,reg,C.byref(n)),-2)
        self.assertEqual(self.writes,[]);self.assertNotEqual(self.alloc(),0)
    def test_mount_fat_read_failure(self):
        self.fail_read=self.g.reserved+self.g.spf
        self.assertEqual(self.mount(),-2);self.assertFalse(self.fs.write);self.assertEqual(self.writes,[])
    def test_compare_before_write(self):
        self.assertEqual(self.mount(),0);self.corrupt()
        self.assertNotEqual(self.alloc(),0);self.assertFalse(self.fs.write);self.assertEqual(self.writes,[])
    def test_partial_mirror_write_latches_all_writes(self):
        self.assertEqual(self.mount(),0);self.fail=self.g.reserved+self.g.spf
        self.assertNotEqual(self.alloc(),0);self.assertFalse(self.fs.write)
        self.assertEqual(self.writes,[self.g.reserved,self.fail]);self.fail=None
        # Subsequent file creates and allocations cannot write even if device recovered.
        self.assertNotEqual(self.alloc(),0)
        self.assertNotEqual(self.lib.fat_create(C.byref(self.fs),b'NO      TXT',C.byref(File())),0)
        self.assertEqual(len(self.writes),2);self.assertEqual(self.mount(),-2)
    def test_first_write_failure_latches_writes_even_if_copies_match(self):
        self.assertEqual(self.mount(),0);self.fail=self.g.reserved
        self.assertNotEqual(self.alloc(),0);self.assertFalse(self.fs.write);self.assertEqual(self.writes,[self.fail])
        self.fail=None;self.assertNotEqual(self.alloc(),0);self.assertEqual(len(self.writes),1)
        self.assertEqual(self.mount(),0);self.assertEqual(self.alloc(),0)
        a,b=read_mirrors(self.fp,self.g);self.assertEqual(a,b)
    def test_initial_hive_allocation_mirror_failure(self):
        reg=C.create_string_buffer(4736);n=C.c_uint32(2)
        self.fail=self.g.reserved+self.g.spf
        self.assertEqual(self.lib.native_attach(None,self.rd,self.wr,self.g.size//512,reg,C.byref(n)),-2)
        self.assertEqual(self.writes[-2:],[self.g.reserved,self.fail])
        self.assertEqual(self.lib.native_sync(reg,n.value),-8)
    def test_runtime_registry_write_lock(self):
        fonts=sorted(Path('/usr/share/fonts').rglob('*.ttf'))
        if not fonts:self.skipTest('no system TTF')
        import_root(self.path,fonts[0],'FONT.TTF')
        reg=C.create_string_buffer(4736);n=C.c_uint32(2)
        self.assertEqual(self.lib.native_attach(None,self.rd,self.wr,self.g.size//512,reg,C.byref(n)),0)
        self.assertEqual(self.lib.native_font_open(),0)
        self.fail=self.g.reserved+self.g.spf
        self.assertNotEqual(self.lib.native_font_install(),0)
        self.fail=None;written=len(self.writes)
        self.assertEqual(self.lib.native_sync(reg,n.value),-9)
        self.assertEqual(len(self.writes),written)
    def test_normal_mirror_allocation(self):
        self.assertEqual(self.mount(),0);self.assertEqual(self.alloc(),0)
        a,b=read_mirrors(self.fp,self.g);self.assertEqual(a,b);self.assertGreaterEqual(entry(a,3),0xffffff8)


if __name__=='__main__':unittest.main()
