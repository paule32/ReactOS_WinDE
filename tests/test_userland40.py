# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as c, pathlib, subprocess, tempfile, unittest, struct
from make_user20 import make_module
ROOT=pathlib.Path(__file__).resolve().parents[1]
class PE(c.Structure):
    _fields_=[('base',c.c_uint32),('size',c.c_uint32),('headers',c.c_uint32),('entry',c.c_uint32),('flags',c.c_uint32),('count',c.c_uint32),('rest',c.c_uint32*(32+96*5))]
class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); path=pathlib.Path(cls.tmp.name)/'pe.so'
        subprocess.run(['cc','-shared','-fPIC','-Wall','-Wextra','-Werror',str(ROOT/'src/kernel/userland/pe_image.c'),'-o',str(path)],check=True)
        cls.lib=c.CDLL(str(path));cls.lib.ul_pe_parse.argtypes=[c.c_void_p,c.c_uint32,c.POINTER(PE)];cls.lib.ul_pe_map.argtypes=[c.c_void_p,c.c_uint32,c.POINTER(PE),c.c_void_p,c.c_uint32,c.c_uint32]
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def parse(self,b):
        p=PE();return self.lib.ul_pe_parse(bytes(b),len(b),c.byref(p)),p
    def test_map(self):
        b=make_module('hello');ok,p=self.parse(b);self.assertTrue(ok);m=c.create_string_buffer(p.size);self.assertTrue(self.lib.ul_pe_map(b,len(b),c.byref(p),m,p.size,p.base));self.assertEqual(m.raw[4096:5120],b[512:1536]);self.assertFalse(self.lib.ul_pe_map(b,len(b),c.byref(p),m,p.size,p.base+65536))
    def test_truncated(self):
        b=make_module('hello')
        for n in (0,63,128,511,1535):self.assertFalse(self.parse(b[:n])[0])
    def test_wrong_machine(self):
        b=bytearray(make_module('hello'));b[132:134]=b'\x64\x86';self.assertFalse(self.parse(b)[0])
    def test_relocation(self):
        b=bytearray(make_module('ntdll'));struct.pack_into('<II',b,0x98+96+5*8,0x1380,12);struct.pack_into('<IIHH',b,0x580,0x1000,12,0x3004,0);struct.pack_into('<I',b,516,0x60010020);ok,p=self.parse(b);self.assertTrue(ok);m=c.create_string_buffer(p.size);self.assertTrue(self.lib.ul_pe_map(bytes(b),len(b),c.byref(p),m,p.size,p.base+65536));self.assertEqual(struct.unpack_from('<I',m.raw,4100)[0],0x60020020)
if __name__=='__main__':unittest.main()
