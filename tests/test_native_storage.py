# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import pathlib, tempfile, unittest
from tests.test_native import NativeTests, File
from tools.make_hdd import create

class StorageTests(NativeTests):
    def test_create_grow(self):
        f=File(); name=b'NEW     BIN'
        self.assertEqual(self.lib.fat_create(C.byref(self.fs),name,C.byref(f)),0)
        self.assertNotEqual(self.lib.fat_create(C.byref(self.fs),name,C.byref(File())),0)
        self.assertEqual(self.lib.fat_grow(C.byref(f),70001),0)
        f=self.open(name);self.assertEqual(f.size,70001)
        d=C.c_uint32();b=C.create_string_buffer(8)
        self.assertEqual(self.lib.fat_seek(C.byref(f),69993),0)
        self.assertEqual(self.lib.fat_read(C.byref(f),b,8,C.byref(d)),0)
        self.assertEqual(b.raw,b'\0'*8)
        self.assertEqual(self.lib.fat_seek(C.byref(f),69993),0)
        self.assertEqual(self.lib.fat_write(C.byref(f),b'12345678',8,C.byref(d)),0)
        f=self.open(name);self.lib.fat_seek(C.byref(f),69993)
        self.assertEqual(self.lib.fat_read(C.byref(f),b,8,C.byref(d)),0)
        self.assertEqual(b.raw,b'12345678')
        for l in range(32,582):
            self.assertEqual(self.disk.get(l,bytes(512)),self.disk.get(l+550,bytes(512)))
    def test_image(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)/'disk.img';create(p)
            self.assertEqual(p.stat().st_size,512*1024*1024)
            with self.assertRaises(FileExistsError):create(p)
            from tests.test_native import IO,FS
            with p.open('r+b') as f:
                @IO
                def rd(_,l,b):
                    f.seek(l*512);C.memmove(b,f.read(512),512);return 0
                @IO
                def wr(_,l,b):
                    f.seek(l*512);f.write(C.string_at(b,512));return 0
                fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(fs),None,rd,wr,1048576),0)
                obj=File();self.assertEqual(self.lib.fat_create(C.byref(fs),b'TEST    DAT',C.byref(obj)),0)
                self.assertEqual(self.lib.fat_grow(C.byref(obj),8192),0)
