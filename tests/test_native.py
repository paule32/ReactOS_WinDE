import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, subprocess, tempfile, unittest, struct, shutil
ROOT=pathlib.Path(__file__).parents[1]
IO=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_void_p)
READ=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_void_p,C.c_uint32)
class FS(C.Structure):
    _fields_=[('ctx',C.c_void_p),('read',IO),('write',IO)]+[(x,C.c_uint32) for x in ('total','fat','data','clusters','root','spf')]+[('spc',C.c_uint8),('nf',C.c_uint8)]
class File(C.Structure):
    _fields_=[('fs',C.POINTER(FS))]+[(x,C.c_uint32) for x in ('first','size','pos','dir_lba','dir_off','cursor_cluster','cursor_index')]
@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class NativeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=pathlib.Path(cls.tmp.name)/'native.so'
        subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',*[str(x) for x in (ROOT/'src/native').glob('*.c')],'-o',str(p)],check=True)
        cls.lib=C.CDLL(str(p)); cls.lib.fat_mount.argtypes=[C.POINTER(FS),C.c_void_p,IO,IO,C.c_uint32]; cls.lib.ttf_open.argtypes=[C.c_void_p,C.c_void_p,READ,C.c_uint32]
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def setUp(self):
        self.read_lbas=[];self.disk={}; b=bytearray(512);struct.pack_into('<H',b,11,512);b[13]=1;struct.pack_into('<H',b,14,32);b[16]=2;struct.pack_into('<III',b,32,70000,550,0);struct.pack_into('<I',b,44,2);b[510:]=b'\x55\xaa';self.disk[0]=b
        def chain(a,z):
            for i in range(a,z+1):
                for base in (32,582):
                    sec=self.disk.setdefault(base+i//128,bytearray(512));struct.pack_into('<I',sec,i%128*4,i+1 if i<z else 0xfffffff)
        chain(2,2);chain(3,202);chain(203,218);chain(219,234)
        b=bytearray(512)
        for i,(name,c,n) in enumerate([(b'BIG     BIN',3,102400),(b'HIVEA   DAT',203,8192),(b'HIVEB   DAT',219,8192)]):
            b[i*32:i*32+11]=name;struct.pack_into('<H',b,i*32+26,c);struct.pack_into('<I',b,i*32+28,n)
        self.disk[1132]=b
        @IO
        def read(_,l,p): self.read_lbas.append(l);C.memmove(p,bytes(self.disk.get(l,bytes(512))),512);return 0
        @IO
        def write(_,l,p): self.disk[l]=bytearray(C.string_at(p,512));return 0
        self.r,self.w=read,write;self.fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(self.fs),None,read,write,70000),0)
    def open(self,n):
        f=File();self.assertEqual(self.lib.fat_open(C.byref(self.fs),n,C.byref(f)),0);return f
    def test_large_stream(self):
        f=self.open(b'BIG     BIN'); data=bytes(range(256))*400; d=C.c_uint32();self.assertEqual(self.lib.fat_write(C.byref(f),data,len(data),C.byref(d)),0);self.assertEqual(d.value,len(data));self.assertEqual(self.lib.fat_seek(C.byref(f),70001),0);b=C.create_string_buffer(1000);self.assertEqual(self.lib.fat_read(C.byref(f),b,1000,C.byref(d)),0);self.assertEqual(b.raw,data[70001:71001])
    def test_project290_chain_cache_and_extents(self):
        f=self.open(b'BIG     BIN'); d=C.c_uint32(); data=C.create_string_buffer(f.size)
        self.read_lbas.clear();self.assertEqual(self.lib.fat_read(C.byref(f),data,f.size,C.byref(d)),0)
        self.assertEqual(d.value,f.size)
        metadata=[l for l in self.read_lbas if 32<=l<582]
        self.assertEqual(len(metadata),2) # 199 links in two FAT sectors
        visit=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_uint32)
        self.lib.fat_visit253.argtypes=[C.POINTER(File),visit,C.c_void_p]
        extents=[]
        @visit
        def cb(_,l,n): extents.append((l,n));return 0
        self.assertEqual(self.lib.fat_visit253(C.byref(f),cb,None),0)
        self.assertEqual(extents,[(1133,128),(1261,72)])
        # Fragment the chain at cluster 4, stop after exactly four sectors.
        for base in (32,582):
            struct.pack_into('<I',self.disk[base],4*4,50)
            struct.pack_into('<I',self.disk[base],51*4,0xfffffff)
        f.size=4*512-13;extents.clear()
        self.assertEqual(self.lib.fat_visit253(C.byref(f),cb,None),0)
        self.assertEqual(extents,[(1133,2),(1180,2)])
        # Truncated chain fails rather than reading a non-file extent.
        f.size=5*512;extents.clear()
        self.assertNotEqual(self.lib.fat_visit253(C.byref(f),cb,None),0)
        self.assertEqual(extents,[(1133,2),(1180,2)])
    def test_hive_recovery(self):
        a,b=self.open(b'HIVEA   DAT'),self.open(b'HIVEB   DAT');out=C.create_string_buffer(4736);seq=C.c_uint32();
        for i in (1,2): self.assertEqual(self.lib.hive_save(C.byref(a),C.byref(b),bytes([i])*4736,4736,i),0)
        self.assertEqual(self.lib.hive_load(C.byref(a),C.byref(b),out,4736,C.byref(seq)),0);self.assertEqual((seq.value,out.raw[0]),(2,2));self.disk[1132+203-2][0]=0;self.assertEqual(self.lib.hive_load(C.byref(a),C.byref(b),out,4736,C.byref(seq)),0);self.assertEqual((seq.value,out.raw[0]),(1,1))
    def test_real_ttf(self):
        paths=list(pathlib.Path('/usr/share/fonts').rglob('*.ttf'))
        if not paths:self.skipTest('no system TTF')
        data=paths[0].read_bytes()
        @READ
        def read(_,p,d,n):
            if p+n>len(data):return -1
            C.memmove(d,data[p:p+n],n);return 0
        f=C.create_string_buffer(256);self.assertEqual(self.lib.ttf_open(f,None,read,len(data)),0);g=C.c_uint32();self.assertEqual(self.lib.ttf_glyph(f,65,C.byref(g)),0);self.assertGreater(g.value,0);p=C.c_uint32();n=C.c_uint32();self.assertEqual(self.lib.ttf_outline(f,g,C.byref(p),C.byref(n)),0);self.assertGreater(n.value,0);self.assertEqual(self.lib.ttf_open(f,None,read,12),-1)
