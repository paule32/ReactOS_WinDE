import ctypes as C
import pathlib, tempfile, subprocess, shutil, struct, unittest
from test_native import READ, IO, FS, File
from tools.make_hdd import create
from tools.import_file import import_root
ROOT=pathlib.Path(__file__).parent
@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class KernelNativeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=pathlib.Path(cls.tmp.name)/'native.so'
        subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',*[str(x) for x in (ROOT/'src/native').glob('*.c')],'-o',str(p)],check=True)
        cls.lib=C.CDLL(str(p));cls.lib.ttf_open.argtypes=[C.c_void_p,C.c_void_p,READ,C.c_uint32];cls.lib.fat_mount.argtypes=[C.POINTER(FS),C.c_void_p,IO,IO,C.c_uint32];cls.lib.native_attach.argtypes=[C.c_void_p,IO,IO,C.c_uint32,C.c_void_p,C.POINTER(C.c_uint32)]
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def test_raster_real_glyph(self):
        paths=sorted(pathlib.Path('/usr/share/fonts').rglob('*.ttf'))
        if not paths:self.skipTest('no system font')
        data=paths[0].read_bytes()
        @READ
        def rd(_,pos,out,n):
            if pos+n>len(data):return -1
            C.memmove(out,data[pos:pos+n],n);return 0
        f=C.create_string_buffer(256);self.assertEqual(self.lib.ttf_open(f,None,rd,len(data)),0)
        g=C.c_uint32();self.assertEqual(self.lib.ttf_glyph(f,ord('A'),C.byref(g)),0)
        work=C.create_string_buffer(80000);alpha=(C.c_uint8*4096)()
        self.assertEqual(self.lib.ttf_raster_simple(f,g,32,alpha,64,64,work),0)
        self.assertGreater(max(alpha),0);self.assertIn(0,alpha);self.assertTrue(any(0<a<255 for a in alpha))
        surf=(C.c_uint16*(320*100))(*([65535]*(320*100)))
        self.assertGreater(self.lib.font_render_line(f,b'ReactOS DE 2026',surf,320,100,10,50,24,work,alpha),0)
        self.assertTrue(any(p<65535 for p in surf));self.assertEqual(surf[0],65535)
    def test_import_large_file(self):
        with tempfile.TemporaryDirectory() as d:
            image=pathlib.Path(d)/'disk.img';source=pathlib.Path(d)/'sample.bin';data=bytes(range(256))*401;source.write_bytes(data);create(image);import_root(image,source,'FONT.TTF')
            with self.assertRaises(FileExistsError):import_root(image,source,'FONT.TTF')
            with image.open('rb') as fp:
                @IO
                def rd(_,l,p):
                    fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(fs),None,rd,IO(),1048576),0)
                f=File();self.assertEqual(self.lib.fat_open(C.byref(fs),b'FONT    TTF',C.byref(f)),0)
                self.assertEqual(f.size,len(data));self.assertEqual(self.lib.fat_seek(C.byref(f),70001),0)
                b=C.create_string_buffer(1000);n=C.c_uint32();self.assertEqual(self.lib.fat_read(C.byref(f),b,1000,C.byref(n)),0);self.assertEqual(b.raw,data[70001:71001])
    @unittest.skipUnless(shutil.which('ld') and shutil.which('objcopy'),'ELF toolchain required')
    def test_linked_module(self):
        subprocess.run(['python',str(ROOT/'tools/build_native.py')],check=True,cwd=ROOT)
        b=(ROOT/'dist/native/rede-native.bin').read_bytes();self.assertEqual(len(b),65536);self.assertEqual(b[:8],b'RDN4\x01\0\0\0')
        for p in struct.unpack_from('<5I',b,8):self.assertTrue(0x40000<=p<0x50000)

    def test_native_registry_and_font(self):
        paths=sorted(pathlib.Path('/usr/share/fonts').rglob('*.ttf'))
        if not paths:self.skipTest('no system font')
        with tempfile.TemporaryDirectory() as d:
            image=pathlib.Path(d)/'disk.img';create(image);import_root(image,paths[0],'FONT.TTF')
            with image.open('r+b') as fp:
                @IO
                def rd(_,l,p):
                    fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                @IO
                def wr(_,l,p):
                    fp.seek(l*512);fp.write(C.string_at(p,512));return 0
                registry=bytearray(4736);struct.pack_into('<I',registry,0,0xffffffff);struct.pack_into('<I',registry,40,1);registry[44:48]=b'TEST';next_id=C.c_uint32(3)
                buf=(C.c_uint8*4736).from_buffer(registry)
                self.assertEqual(self.lib.native_attach(None,rd,wr,1048576,buf,C.byref(next_id)),0)
                self.assertEqual(self.lib.native_sync(buf,next_id.value),1)
                self.assertEqual(self.lib.native_sync(buf,next_id.value),0)
                registry[44:48]=b'NEW!';self.assertEqual(self.lib.native_sync(buf,next_id.value),1)
                registry[:]=bytes(4736);next_id.value=2
                self.assertEqual(self.lib.native_attach(None,rd,wr,1048576,buf,C.byref(next_id)),1)
                self.assertEqual(next_id.value,3);self.assertEqual(registry[44:48],b'NEW!')
                self.assertEqual(self.lib.native_font_open(),0)
                surface=(C.c_uint16*(380*260))(*([65535]*(380*260)))
                self.assertEqual(self.lib.native_font_draw(surface,380,260),0)
                self.assertTrue(any(x<65535 for x in surface))
                self.assertEqual(self.lib.native_font_install(),0)
                self.assertEqual(self.lib.native_font_install(),0)
                fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(fs),None,rd,wr,1048576),0)
                f=File();self.assertEqual(self.lib.fat_open(C.byref(fs),b'SYSTEM  TTF',C.byref(f)),0)
                expected=paths[0].read_bytes();self.assertEqual(f.size,len(expected))
                n=C.c_uint32();b=C.create_string_buffer(f.size);self.assertEqual(self.lib.fat_read(C.byref(f),b,f.size,C.byref(n)),0);self.assertEqual(b.raw,expected)
    def test_directory_allocation_and_reuse(self):
        with tempfile.TemporaryDirectory() as d:
            image=pathlib.Path(d)/'disk.img';create(image)
            with image.open('r+b') as fp:
                @IO
                def rd(_,l,p):
                    fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                @IO
                def wr(_,l,p):
                    fp.seek(l*512);fp.write(C.string_at(p,512));return 0
                fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(fs),None,rd,wr,1048576),0)
                directory=b'WINDOWS    ';sub=b'WINDOWS    /FONTS      ';path=sub+b'/LARGE   TTF'
                self.assertEqual(self.lib.fat_mkdir(C.byref(fs),directory),0)
                self.assertEqual(self.lib.fat_mkdir(C.byref(fs),sub),0)
                f=File();self.assertEqual(self.lib.fat_create(C.byref(fs),path,C.byref(f)),0)
                data=bytes(range(256))*1025;n=C.c_uint32()
                self.assertEqual(self.lib.fat_write_extend(C.byref(f),data,len(data),C.byref(n)),0);self.assertEqual(n.value,len(data))
                self.assertNotEqual(self.lib.fat_rmdir(C.byref(fs),sub),0)
                first=f.first;self.assertEqual(self.lib.fat_truncate(C.byref(f),70001),0)
                self.assertEqual(self.lib.fat_grow(C.byref(f),100000),0)
                self.assertEqual(self.lib.fat_seek(C.byref(f),70001),0)
                b=C.create_string_buffer(29999);self.assertEqual(self.lib.fat_read(C.byref(f),b,len(b),C.byref(n)),0);self.assertEqual(b.raw,bytes(len(b)))
                self.assertEqual(self.lib.fat_delete(C.byref(fs),path),0)
                self.assertNotEqual(self.lib.fat_open(C.byref(fs),path,C.byref(File())),0)
                self.assertEqual(self.lib.fat_create(C.byref(fs),path,C.byref(f)),0);self.assertEqual(self.lib.fat_grow(C.byref(f),4096),0);self.assertEqual(f.first,first)
                self.assertEqual(self.lib.fat_delete(C.byref(fs),path),0);self.assertEqual(self.lib.fat_rmdir(C.byref(fs),sub),0);self.assertEqual(self.lib.fat_rmdir(C.byref(fs),directory),0)
                fp.seek(32*512);bootfat=fp.read(fs.spf*512);self.assertEqual(bootfat,fp.read(fs.spf*512))
    def test_multi_font_picker(self):
        paths=sorted(pathlib.Path('/usr/share/fonts').rglob('*.ttf'))
        if len(paths)<2:self.skipTest('two system fonts required')
        with tempfile.TemporaryDirectory() as d:
            image=pathlib.Path(d)/'disk.img';create(image)
            import_root(image,paths[0],'FIRST.TTF');import_root(image,paths[1],'SECOND.TTF')
            with image.open('r+b') as fp:
                @IO
                def rd(_,l,p):
                    fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                @IO
                def wr(_,l,p):
                    fp.seek(l*512);fp.write(C.string_at(p,512));return 0
                reg=C.create_string_buffer(4736);n=C.c_uint32(2)
                self.assertEqual(self.lib.native_attach(None,rd,wr,1048576,reg,C.byref(n)),0)
                self.assertEqual(self.lib.native_list(0,0),2)
                name=C.create_string_buffer(13)
                self.assertEqual(self.lib.native_list_name(0,name),0);self.assertEqual(name.value,b'FIRST.TTF')
                self.assertEqual(self.lib.native_select(2),-1)
                for i in range(2):
                    self.assertEqual(self.lib.native_select(i),0)
                    self.assertEqual(self.lib.native_install_selected(),0)
                    self.assertEqual(self.lib.native_install_selected(),-1)
                self.assertEqual(self.lib.native_attach(None,rd,wr,1048576,reg,C.byref(n)),0)
                self.assertEqual(self.lib.native_list(1,0),2)
                self.assertEqual(self.lib.native_select(1),0)
                surface=(C.c_uint16*(380*260))(*([65535]*(380*260)))
                self.assertEqual(self.lib.native_font_draw(surface,380,260),0)
                self.assertTrue(any(x<65535 for x in surface))
                self.assertEqual(self.lib.native_list(1,1),0)
