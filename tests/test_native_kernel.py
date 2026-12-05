# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import pathlib, tempfile, subprocess, shutil, struct, unittest
from tests.test_native import READ, IO, FS, File
from tools.make_hdd import create
from tools.import_file import import_root
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class KernelNativeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=pathlib.Path(cls.tmp.name)/'native.so'
        subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',*[str(x) for x in (ROOT/'src/native').glob('*.c')],'-o',str(p)],check=True)
        cls.lib=C.CDLL(str(p));cls.lib.ttf_open.argtypes=[C.c_void_p,C.c_void_p,READ,C.c_uint32];cls.lib.fat_mount.argtypes=[C.POINTER(FS),C.c_void_p,IO,IO,C.c_uint32];cls.lib.native_attach.argtypes=[C.c_void_p,IO,IO,C.c_uint32,C.c_void_p,C.POINTER(C.c_uint32)]
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def test_explorer_navigation(self):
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
                self.assertEqual(self.lib.fat_mkdir(C.byref(fs),b'DOCS       '),0)
                f=File();self.assertEqual(self.lib.fat_create(C.byref(fs),b'DOCS       /HELLO   TXT',C.byref(f)),0)
                data=b'Hello World!'+bytes(70000);n=C.c_uint32()
                self.assertEqual(self.lib.fat_write_extend(C.byref(f),data,len(data),C.byref(n)),0)
                registry=C.create_string_buffer(4736);next_id=C.c_uint32(2)
                self.assertEqual(self.lib.native_attach(None,rd,wr,1048576,registry,C.byref(next_id)),0)
                count=self.lib.native_exp_list(0);self.assertGreaterEqual(count,3)
                out=C.create_string_buffer(64);idx=None
                for i in range(count):
                    self.assertEqual(self.lib.native_exp_row(i,out),0)
                    if b'DOCS' in out.value:idx=i
                self.assertIsNotNone(idx);self.assertEqual(self.lib.native_exp_select(idx),1)
                self.assertEqual(self.lib.native_exp_row(0,out),0);self.assertIn(b'70012',out.value)
                self.assertEqual(self.lib.native_exp_select(0),11)
                self.assertEqual(self.lib.native_exp_preview(2,out),0);self.assertIn(b'48 65 6C',out.value);self.assertIn(b'Hello World!',out.value)
                self.assertGreaterEqual(self.lib.native_exp_list(3),3)
                self.assertEqual(self.lib.native_exp_row(10,out),-1)
                self.assertEqual(self.lib.native_exp_select(99),-1)

    def test_system_font_atlas(self):
        # Host-only metric-compatible font fixtures, never shipped with the OS.
        regular=pathlib.Path('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf')
        bold=regular.with_name('LiberationSans-Bold.ttf')
        if not regular.is_file() or not bold.is_file():self.skipTest('Liberation Sans fixture missing')
        self.lib.native_ui_prepare.argtypes=[C.c_void_p]
        stride=257;style=95*stride;n=3*style
        with tempfile.TemporaryDirectory() as d:
            img=pathlib.Path(d)/'disk.img';create(img)
            atlas=(C.c_uint8*(n+2))();atlas[0]=0xa5;atlas[-1]=0x5a
            keys=C.create_string_buffer(4736);next_id=C.c_uint32(2)
            def check(expected):
                with img.open('r+b') as fp:
                    @IO
                    def rd(_,l,p):
                        fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                    @IO
                    def wr(_,l,p):
                        fp.seek(l*512);fp.write(C.string_at(p,512));return 0
                    self.assertGreaterEqual(self.lib.native_attach(None,rd,wr,1048576,keys,C.byref(next_id)),0)
                    self.assertEqual(self.lib.native_ui_prepare(C.byref(atlas,1)),expected)
                    self.assertEqual((atlas[0],atlas[-1]),(0xa5,0x5a))
                    if expected<0:return None
                    data=bytes(atlas)[1:-1]
                    for k in range(3):
                        for c in range(32,127):
                            off=k*style+(c-32)*stride
                            self.assertGreater(data[off],0,(k,chr(c)))
                            glyph=data[off+1:off+stride]
                            self.assertEqual(any(glyph),c!=32,(k,chr(c)))
                    # No collisions with the separate font viewer state.
                    self.assertEqual(self.lib.native_font_open(),0)
                    def preview():
                        p=(C.c_uint16*(380*260))(*([65535]*(380*260)))
                        self.assertEqual(self.lib.native_font_draw(p,380,260),0)
                        return bytes(p)
                    before=preview();self.assertEqual(self.lib.native_ui_prepare(C.byref(atlas,1)),expected)
                    self.assertEqual(preview(),before)
                    return data
            check(-1)
            import_root(img,regular,'ARIAL.TTF');import_root(img,regular,'FONT.TTF')
            synthetic=check(1)
            import_root(img,bold,'ARIALBD.TTF');actual=check(2)
            self.assertNotEqual(actual[:2*style],synthetic[:2*style]);self.assertEqual(actual[2*style:],synthetic[2*style:])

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
        from native_layout119 import CODE_BYTES, LOAD_BASE, CODE_END, image_info
        b=(ROOT/'dist/native/rede-native.bin').read_bytes();self.assertEqual(len(b),CODE_BYTES);self.assertEqual(b[:8],b'RDN4\x01\0\0\0')
        image_info(b)
        for p in struct.unpack_from('<14I',b,8):self.assertTrue(LOAD_BASE<=p<CODE_END)
        self.assertEqual(struct.unpack_from('<I',b,0x5c)[0],0x31444948)
        for off in (0x4c,0x50,0x54,0x58,0x60,0x64):
            self.assertTrue(LOAD_BASE<=struct.unpack_from('<I',b,off)[0]<CODE_END)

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

    def test_font_switch_and_failed_selection_keeps_preview(self):
        paths=sorted(pathlib.Path('/usr/share/fonts').rglob('*.ttf'))
        if len(paths)<2:self.skipTest('two system fonts required')
        with tempfile.TemporaryDirectory() as d:
            image=pathlib.Path(d)/'disk.img';create(image)
            bad=pathlib.Path(d)/'bad.ttf';bad.write_bytes(b'Not a TrueType file')
            # Keep the header and tables valid, but make every nonempty
            # glyph a non-renderable composite. No font files are shipped.
            invalid_outline=bytearray(paths[0].read_bytes())
            table_count=struct.unpack_from('>H',invalid_outline,4)[0]
            tables={}
            for i in range(table_count):
                tag,_,off,length=struct.unpack_from('>4sIII',invalid_outline,12+i*16)
                tables[tag]=(off,length)
            head=tables[b'head'][0];loca=tables[b'loca'][0];glyf=tables[b'glyf'][0]
            count=struct.unpack_from('>H',invalid_outline,tables[b'maxp'][0]+4)[0]
            long_loca=struct.unpack_from('>H',invalid_outline,head+50)[0]
            offsets=struct.unpack_from('>'+('I' if long_loca else 'H')*(count+1),invalid_outline,loca)
            if not long_loca:offsets=tuple(x*2 for x in offsets)
            for start,end in zip(offsets,offsets[1:]):
                if end-start>=10:struct.pack_into('>h',invalid_outline,glyf+start,-1)
            unrasterizable=pathlib.Path(d)/'outline.ttf';unrasterizable.write_bytes(invalid_outline)
            import_root(image,paths[0],'FIRST.TTF')
            import_root(image,paths[1],'SECOND.TTF')
            import_root(image,bad,'BROKEN.TTF')
            import_root(image,unrasterizable,'OUTLINE.TTF')
            with image.open('r+b') as fp:
                @IO
                def rd(_,l,p):
                    fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                @IO
                def wr(_,l,p):
                    fp.seek(l*512);fp.write(C.string_at(p,512));return 0
                reg=C.create_string_buffer(4736);n=C.c_uint32(2)
                self.assertEqual(self.lib.native_attach(None,rd,wr,1048576,reg,C.byref(n)),0)
                self.lib.native_select_preview.argtypes=[C.c_uint32,C.c_void_p,C.c_uint32,C.c_uint32]
                def names():
                    self.assertEqual(self.lib.native_list(0,0),4)
                    name=C.create_string_buffer(13)
                    result=[]
                    for i in range(4):
                        self.assertEqual(self.lib.native_list_name(i,name),0)
                        result.append(name.value)
                    return result
                def surface():
                    return (C.c_uint16*(380*260))(*([65535]*(380*260)))
                def draw():
                    surf=surface()
                    self.assertEqual(self.lib.native_font_draw(surf,380,260),0)
                    self.assertTrue(any(x<65535 for x in surf))
                    return bytes(surf)
                def select(i,status=0):
                    surf=surface()
                    self.assertEqual(self.lib.native_select_preview(i,surf,380,260),status)
                    if status==0:self.assertTrue(any(x<65535 for x in surf))
                    return bytes(surf)
                expected=[b'FIRST.TTF',b'SECOND.TTF',b'BROKEN.TTF',b'OUTLINE.TTF']
                self.assertEqual(names(),expected)
                a=select(0);self.assertEqual(draw(),a)
                self.assertEqual(names(),expected)
                b=select(1);self.assertEqual(draw(),b)
                self.assertNotEqual(a,b)
                self.assertEqual(names(),expected)
                select(2,-1);self.assertEqual(draw(),b)
                self.assertEqual(names(),expected)
                select(3,-3);self.assertEqual(draw(),b)
                self.assertEqual(names(),expected)
                self.assertEqual(select(0),a)
                select(99,-1);self.assertEqual(draw(),a)
                self.assertEqual(names(),expected)

    def test_scanline_matches_reference(self):
        paths=sorted(pathlib.Path('/usr/share/fonts').rglob('*.ttf'))
        if not paths:self.skipTest('no system font')
        data=paths[0].read_bytes()
        @READ
        def rd(_,pos,out,n):
            if pos+n>len(data):return -1
            C.memmove(out,data[pos:pos+n],n);return 0
        class Edge(C.Structure):
            _fields_=[(n,C.c_int) for n in ('x','y','xx','yy')]
        class Work(C.Structure):
            _fields_=[('x',C.c_int*512),('y',C.c_int*512),('flags',C.c_uint8*512),('ends',C.c_uint16*64),('edges',C.c_uint32),('lastx',C.c_int),('lasty',C.c_int),('edge',Edge*4096)]
        font=C.create_string_buffer(256);self.assertEqual(self.lib.ttf_open(font,None,rd,len(data)),0)
        for char in 'AOg':
            g=C.c_uint32();self.assertEqual(self.lib.ttf_glyph(font,ord(char),C.byref(g)),0)
            work=Work();alpha=(C.c_uint8*(24*24))()
            self.assertEqual(self.lib.ttf_raster_simple(font,g,20,alpha,24,24,C.byref(work)),0)
            edges=[(e.x*2,e.y*2,e.xx*2,e.yy*2) for e in work.edge[:work.edges]]
            expected=[]
            for y in range(24):
                for x in range(24):
                    cover=0
                    for sy in range(4):
                        for sx in range(4):
                            xx=x*8+sx*2+1;yy=y*8+sy*2+1;wind=0
                            for ax,ay,bx,by in edges:
                                cross=(bx-ax)*(yy-ay)-(xx-ax)*(by-ay)
                                if ay<=yy<by and cross>0:wind+=1
                                if by<=yy<ay and cross<0:wind-=1
                            cover+=bool(wind)
                    expected.append((cover*255+8)//16)
            self.assertEqual(list(alpha),expected,char)
