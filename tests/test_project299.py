"""P299 transport: real linked EXE/DLL, all sections, C mapping and import binding."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
from pathlib import Path
import random, shutil, struct, subprocess, tempfile, unittest
from tools.pack_pe120 import PE, pack_full299, pack_directory, p32, u32, FULL299, pack_full361
from tools.build_ping import make_ping
ROOT=Path(__file__).resolve().parents[1]
K=ROOT/'src/kernel/userland'

@unittest.skipUnless(all(shutil.which(x) for x in ('cc','clang','lld-link')),'PE and host C toolchain required')
class Project299(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=Path(cls.tmp.name);cls.p=p
        (p/'lib.c').write_text('''__declspec(dllexport) int Add(int x){static volatile int n=42;return x+n;}\n''')
        (p/'app.c').write_text('''__declspec(dllimport) int Add(int);\n__attribute__((section(".extra"),used)) const unsigned char extra[4096]={1,2,3};\nint entry(void){return Add(extra[0]);}\n''')
        for name in ('lib','app'):
            subprocess.run(['clang','--target=i686-pc-windows-msvc','-ffreestanding','-fno-stack-protector','-c',str(p/(name+'.c')),'-o',str(p/(name+'.obj'))],check=True)
        opts=['lld-link','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase','/opt:noref','/timestamp:0']
        subprocess.run([*opts,'/dll','/noentry','/base:0x61000000','/out:'+str(p/'TEST.DLL'),'/implib:'+str(p/'TEST.lib'),str(p/'lib.obj')],check=True)
        subprocess.run([*opts,'/entry:entry','/subsystem:console','/base:0x62000000','/out:'+str(p/'TEST.EXE'),str(p/'app.obj'),str(p/'TEST.lib')],check=True)
        cls.plain={name:(p/name).read_bytes() for name in ('TEST.EXE','TEST.DLL')}
        cls.packed={name:pack_full299(data) for name,data in cls.plain.items()}
        bridge=p/'map.c';bridge.write_text('''#include "dll.h"\n#include <stdlib.h>\nint map299(const ul8 *f,ul32 n,ul8 *m,ul32 cap,ul32 base){ul_pe p;return ul_pe_parse(f,n,&p)&&ul_pe_map(f,n,&p,m,cap,base);}
int bind299(const ul8 *f,ul32 n,const ul8 *d,ul32 z){
 ul_pe p,q;ul_modules *t=calloc(1,sizeof *t);ul8 *a=0,*b=0;ul32 addr,mask,iat;int ok=0;
 if(!t||!ul_pe_parse(f,n,&p)||!ul_pe_parse(d,z,&q))goto done;
 a=malloc(p.size);b=malloc(q.size);if(!a||!b)goto done;
 ul_modules_init(t);ul_module *s=ul_module_load(t,"TEST.DLL",d,z,b,q.size,0x60000000);
 if(!s||!ul_module_export(s,"Add",0,&addr)||!ul_pe_map(f,n,&p,a,p.size,0x63000000))goto done;
 iat=ul_get32(a+p.dir[1][0]+16);
 ok=ul_module_bind(t,&p,a,&mask)&&mask&&ul_get32(a+iat)==addr;
 done:free(a);free(b);free(t);return ok;
}\n''')
        so=p/'map.so';subprocess.run(['cc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(K),str(bridge),str(K/'pe_image.c'),str(K/'dll.c'),str(ROOT/'src/native/ping_pe.c'),str(ROOT/'src/native/fat32.c'),'-o',str(so)],check=True)
        cls.lib=C.CDLL(str(so));cls.map=cls.lib.map299;cls.map.argtypes=[C.c_void_p,C.c_uint,C.c_void_p,C.c_uint,C.c_uint];cls.map.restype=C.c_int
        cls.bind=cls.lib.bind299;cls.bind.argtypes=[C.c_void_p,C.c_uint,C.c_void_p,C.c_uint];cls.bind.restype=C.c_int
        cls.ping=cls.lib.ping_pe_map;cls.ping.argtypes=[C.c_void_p,C.c_uint,C.c_void_p,C.c_uint,C.c_void_p,C.c_uint];cls.ping.restype=C.c_int
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def c_map(self,data,p,base=None):
        out=bytearray(p.size);buf=(C.c_ubyte*len(out)).from_buffer(out)
        ok=self.map(data,len(data),buf,len(out),p.base if base is None else base)
        return ok,out
    def test_all_sections_and_relocation(self):
        for name,data in self.plain.items():
            with self.subTest(name=name):
                p=PE(data);q=PE(self.packed[name]);self.assertTrue(q.full299)
                self.assertEqual((p.entry,p.size,p.dirs,p.relocs()),(q.entry,q.size,q.dirs,q.relocs()))
                for a,b in zip(p.sections,q.sections):
                    self.assertEqual((a['name'],a['va'],a['flags'],a['vs']),(b['name'],b['va'],b['flags'],b['vs']))
                    if a['rs']:self.assertEqual(b['raw'][:4],b'KCD3')
                    self.assertEqual(q.decoded299(b),a['raw'])
                for base in (p.base,p.base+0x1000000):
                    ok,m=self.c_map(q.data,p,base);self.assertEqual(ok,1);self.assertEqual(m,p.mapped(base))
    def test_single_stream_binding_and_relocation(self):
        a,b=(pack_full361(self.plain[name]) for name in ('TEST.EXE','TEST.DLL'))
        self.assertEqual(self.bind(a,len(a),b,len(b)),1)
        for name,packed in zip(('TEST.EXE','TEST.DLL'),(a,b)):
            p=PE(self.plain[name]);q=PE(packed)
            self.assertTrue(q.full361)
            self.assertEqual(packed[q.headers:q.headers+4],b'KCD3')
            self.assertEqual(q.relocs(),p.relocs())
            self.assertEqual(self.c_map(packed,p,p.base+0x1000000),(1,p.mapped(p.base+0x1000000)))
            bad=bytearray(packed);bad[q.headers+12]^=1
            self.assertEqual(self.c_map(bytes(bad),p)[0],0)

    def test_import_binding_without_cabinet(self):
        a,b=self.packed['TEST.EXE'],self.packed['TEST.DLL']
        self.assertEqual(self.bind(a,len(a),b,len(b)),1)
    def test_incompressible_and_unusual_section(self):
        p=PE(self.plain['TEST.EXE']);s=p.byname(b'.extra');data=bytearray(p.data)
        rng=random.Random(299);data[s['rp']:s['rp']+s['rs']]=bytes(rng.randrange(256) for _ in range(s['rs']))
        q=PE(pack_full299(bytes(data)));self.assertGreater(q.byname(b'.extra')['rs'],s['rs'])
        ok,m=self.c_map(q.data,q);self.assertEqual(ok,1);self.assertEqual(m,PE(bytes(data)).mapped())
    def test_corrupt_packets_and_overlap(self):
        p=PE(self.packed['TEST.EXE']);s=p.byname(b'.reloc');off=s['rp']
        for pos,value in ((off,0),(off+4,0),(off+4,0xffffffff),(off+8,16),(off+8,0xffffffff),(off+12,u32(p.data,off+12)^1)):
            bad=bytearray(p.data);p32(bad,pos,value);self.assertEqual(self.c_map(bytes(bad),p)[0],0)
        bad=bytearray(p.data);first,second=p.sections[:2];p32(bad,p.st+40+20,first['rp']);p32(bad,p.st+40+16,first['rs']);self.assertEqual(self.c_map(bytes(bad),p)[0],0)
        self.assertEqual(self.c_map(p.data[:-1],p)[0],0)
        with self.assertRaises(ValueError):pack_full299(p.data)
    def test_directory_and_bootstrap(self):
        p=self.p/'dir';p.mkdir();(p/'CABINET.DLL').write_bytes(self.plain['TEST.DLL']);(p/'SAMPLE.EXE').write_bytes(self.plain['TEST.EXE'])
        pack_directory(p,['CABINET.DLL','SAMPLE.EXE']);self.assertTrue(all(PE(x.read_bytes()).full361 for x in p.iterdir()))
        # Failure must not partially replace an earlier valid input.
        (p/'CABINET.DLL').write_bytes(self.plain['TEST.DLL']);(p/'SAMPLE.EXE').write_bytes(b'MZ')
        with self.assertRaises(ValueError):pack_directory(p,['CABINET.DLL','SAMPLE.EXE'])
        self.assertEqual((p/'CABINET.DLL').read_bytes(),self.plain['TEST.DLL'])
    def test_native_recovery_ping(self):
        data=make_ping(b'\x90'*750+b'\xc3');packed=pack_full299(data);out=C.create_string_buffer(8192)
        self.assertEqual(self.ping(packed,len(packed),packed,len(packed),out,8192),0)
        self.assertEqual(out.raw,PE(data).mapped())
        bad=bytearray(packed);bad[512+12]^=1;bad=bytes(bad)
        self.assertNotEqual(self.ping(bad,len(bad),bad,len(bad),out,8192),0)
        self.assertNotEqual(self.ping(bad,len(bad),packed,len(packed),out,8192),0)

@unittest.skipUnless(shutil.which('cc'),'host C compiler required')
class SingleStream361(unittest.TestCase):
    def test_map_sections_before_relocation(self):
        data=bytearray(make_ping(b'\x90'*750+b'\xc3'))
        p=PE(data)
        p32(data,p.opt+56,16384)
        struct.pack_into('<H',data,p.pe+6,3)
        p32(data,p.opt+96+5*8,12288)
        p32(data,p.opt+100+5*8,12)
        for i,name,rva,flags in ((1,b'.data',8192,0xc0000040),(2,b'.reloc',12288,0x42000040)):
            off=len(data)
            struct.pack_into('<8s6I2HI',data,p.st+i*40,name,512,rva,512,off,0,0,0,0,flags)
            data.extend(bytes(512))
        p32(data,1536,0x54622020)
        struct.pack_into('<IIHH',data,2048,8192,12,0x3000,0)
        plain=PE(bytes(data))
        packed=pack_full361(plain.data);p=PE(packed)
        self.assertTrue(p.full361)
        self.assertEqual(p.data[p.headers:p.headers+4],b'KCD3')
        self.assertEqual(p.mapped(plain.base+4096),plain.mapped(plain.base+4096))
        self.assertEqual(p.relocs(),[8192])
        self.assertLess(len(packed),len(pack_full299(plain.data)))
        with tempfile.TemporaryDirectory() as d:
            root=Path(d); bridge=root/'map.c'; so=root/'map.so'
            bridge.write_text("""#include "pe_image.h"
int map361(const ul8 *f,ul32 n,ul8 *m,ul32 cap,ul32 base)
{
    ul_pe p;
    return ul_pe_parse(f,n,&p)&&ul_pe_map(f,n,&p,m,cap,base);
}
""")
            subprocess.run(['cc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',
                            '-I',str(K),str(bridge),str(K/'pe_image.c'),
                            str(ROOT/'src/native/ping_pe.c'),str(ROOT/'src/native/fat32.c'),
                            '-o',str(so)],check=True)
            lib=C.CDLL(str(so));map_image=lib.map361
            map_image.argtypes=[C.c_void_p,C.c_uint,C.c_void_p,C.c_uint,C.c_uint]
            out=C.create_string_buffer(plain.size)
            for form in (packed, pack_full299(plain.data), plain.data):
                self.assertEqual(map_image(form,len(form),out,len(out),plain.base+4096),1)
                self.assertEqual(out.raw,plain.mapped(plain.base+4096))
            for offset in (p.headers, p.headers+4, p.headers+8, p.headers+12):
                invalid=bytearray(packed);invalid[offset]^=1
                self.assertEqual(map_image(bytes(invalid),len(invalid),out,len(out),plain.base),0)
            ping=lib.ping_pe_map
            ping.argtypes=[C.c_void_p,C.c_uint,C.c_void_p,C.c_uint,C.c_void_p,C.c_uint]
            recovery=make_ping(b'\x90'*750+b'\xc3')
            one=pack_full361(recovery);image=C.create_string_buffer(8192)
            self.assertEqual(ping(one,len(one),one,len(one),image,len(image)),0)
            self.assertEqual(image.raw,PE(recovery).mapped())


if __name__=='__main__':unittest.main()
