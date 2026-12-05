"""Stage 93-105 protocol tests: real C stack, in-memory Ethernet, no NIC emulation."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import pathlib, struct as S, subprocess, tempfile, unittest
from tests import test_network92 as t92
from tests import test_network30 as old
ROOT=pathlib.Path(__file__).resolve().parents[1]
ARP,ROUTE,CONFIG,STATS,CAPTURE=18,19,20,21,22
class Network105(t92.Network92):
    def request(self,op,expected=0,**fields):
        q=t92.Request();q.version=1;q.op=op
        for k,v in fields.items():setattr(q,k,v)
        self.assertEqual(self.L.net_request70(self.s,C.byref(q)),0)
        self.assertEqual(q.result,expected)
        self.assertEqual(bytes(q.reserved),b'\x92\x6d')
        return q
    def test_105_ttl_and_extended_timeout_on_wire(self):
        self.bound();a,t=self.app('-n 1 192.168.1.1 /ttl:5 /w:2500 /debug')
        f=self.frames[-1];self.assertEqual(f[22],5);self.assertEqual(old.csum(f[14:34]),0)
        self.tick(252);self.assertEqual(self.step(a),'');self.assertEqual(a.status,t92.RUNNING)
        self.assertEqual(self.inject(self.reply_frame(f,0xc0a80101)),0);t+=self.step(a)
        self.assertEqual(a.status,t92.DONE);self.assertIn('seq=',t);self.assertIn('source=192.168.1.1',t)
        a,t=self.app('/ttl:256 192.168.1.1');self.assertEqual(a.status,t92.FAILED)
    def test_105_trace_validates_quoted_echo(self):
        self.bound();self.request(2,peer=0xc0a80101,ttl=1,rtt=100,state=16);self.request(3,expected=-2)
        f=self.frames[-1];self.assertEqual(f[22],1)
        def expired(quote):
            b=S.pack('!BBHI',11,0,0,0)+quote
            return old.ipv4(b[:2]+S.pack('!H',old.csum(b))+b[4:],1)
        wrong=bytearray(f[14:42]);wrong[-1]^=1
        self.assertEqual(self.inject(expired(wrong)),-1)
        self.assertEqual(self.inject(expired(f[14:42])),0)
        q=self.request(3);self.assertEqual(q.state,9);self.assertEqual(q.ip,old.GW);self.assertEqual(q.peer,0xc0a80101)
        self.assertEqual(self.inject(expired(f[14:42])),-1)
    def test_105_arp_cache_expiry_and_clear(self):
        self.bound();q=self.request(ARP);self.assertEqual(q.length,16)
        self.assertEqual(S.unpack_from('<I',bytes(q.data))[0],old.GW)
        self.request(ARP,handle=1);self.assertEqual(self.request(ARP).length,0)
        self.assertEqual(self.inject(old.arp(2)),0);self.assertEqual(self.request(ARP).length,16)
        self.tick(6200);self.assertEqual(self.request(ARP).length,0)
    def test_105_route_longest_prefix_and_delete(self):
        self.bound();m1=bytes.fromhex('525400000098');m2=bytes.fromhex('525400000099')
        g1=0x0a000262;g2=0x0a000263
        f1=old.arp(2,src=g1,smac=m1);f2=old.arp(2,src=g2,smac=m2)
        self.assertEqual(self.inject(f1[:6]+m1+f1[12:]),0);self.assertEqual(self.inject(f2[:6]+m2+f2[12:]),0)
        self.request(ROUTE,handle=1,ip=0xc0a80000,mask=0xffff0000,gateway=g2)
        self.request(ROUTE,handle=1,ip=0xc0a80100,mask=0xffffff00,gateway=g1)
        self.assertEqual(self.request(ROUTE).length,24)
        self.request(2,peer=0xc0a80101);self.request(3,expected=-2);self.assertEqual(self.frames[-1][:6],m1);self.request(4)
        self.request(ROUTE,handle=2,ip=0xc0a80100,mask=0xffffff00)
        self.request(2,peer=0xc0a80101);self.request(3,expected=-2);self.assertEqual(self.frames[-1][:6],m2);self.request(4)
        self.request(ROUTE,expected=-1,handle=1,ip=0xc0a80100,mask=0xffffff00,gateway=0xc0a80101)
        self.request(ROUTE,expected=-1,handle=1,ip=0xc0a80101,mask=0xffffff00,gateway=g1)
    def test_105_static_release_renew(self):
        self.bound();self.request(CONFIG,handle=1,ip=0x0a00040a,mask=0xffffff00,gateway=0x0a000401,dns=0x08080808)
        q=self.request(1);self.assertEqual((q.ip,q.gateway,q.dns),(0x0a00040a,0x0a000401,0x08080808))
        self.assertTrue(self.request(STATS).state&32)
        self.tick(400000);self.assertEqual(self.request(1).state,3)
        self.request(CONFIG,expected=-1,handle=1,ip=0x0a00040a,mask=0xff00ff00,gateway=0x0a000401)
        self.assertEqual(self.request(1).ip,0x0a00040a)
        q=self.request(CONFIG,handle=0);self.assertEqual(q.state,0);self.assertTrue(self.request(STATS).state&64)
        before=len(self.frames);self.tick(400500);self.assertEqual(len(self.frames),before)
        self.request(CONFIG,handle=2);self.tick(400501);self.assertEqual(self.frames[-1][282:285],b'\x35\x01\x01')
    def test_105_dhcp_release_packet(self):
        self.bound();q=self.request(CONFIG,handle=0);self.assertEqual(q.state,1);self.assertEqual(self.frames[-1][282:285],b'\x35\x01\x07');self.assertEqual(self.request(1).state,0)
    def test_105_capture_full_frames_and_bounds(self):
        self.bound();self.request(CAPTURE,handle=1)
        f=old.MAC+old.GATE+b'\x88\xb5'+bytes(i%256 for i in range(1500))
        for _ in range(10):self.inject(f)
        q=self.request(CAPTURE);self.assertEqual((q.state,q.local),(8,1))
        self.request(CAPTURE,expected=-1,handle=3,peer=0,port=0)
        self.request(CAPTURE,handle=2);out=b''
        for pos in (0,512,1024):
            q=self.request(CAPTURE,handle=3,peer=0,port=pos);self.assertEqual(q.local,len(f));out+=bytes(q.data[:q.length])
        self.assertEqual(out,f);self.request(CAPTURE,expected=-1,handle=3,peer=8,port=0)
    def test_105_multiple_pci_candidates(self):
        fn=self.L.rtl8139_find_next105;fn.argtypes=[C.c_void_p,C.c_uint32,C.POINTER(C.c_uint32),C.POINTER(C.c_uint32)];fn.restype=C.c_int
        a1=3<<11;a2=(1<<16)|(5<<11)
        regs={a1:0x813910ec,a1+0x10:0xc001,a1+12:0,a2:0x813910ec,a2+0x10:0xd001,a2+12:0}
        cb=C.CFUNCTYPE(C.c_uint32,C.c_uint32)(lambda a:regs.get(a,0xffffffff));p=C.c_uint32();b=C.c_uint32()
        self.assertEqual(fn(cb,0xffffffff,C.byref(p),C.byref(b)),0);self.assertEqual((p.value,b.value),(a1,0xc001))
        self.assertEqual(fn(cb,p.value,C.byref(p),C.byref(b)),0);self.assertEqual((p.value,b.value),(a2,0xd001))
        self.assertEqual(fn(cb,p.value,C.byref(p),C.byref(b)),-1)
    def test_105_independent_interface_state(self):
        self.bound();self.L.other_state105.restype=C.c_void_p;other=self.L.other_state105()
        self.L.net_init.argtypes=[C.c_void_p,C.c_void_p,old.TX,old.EV,C.c_void_p,C.c_uint32];self.L.net_init.restype=None
        self.L.net_init(other,bytes.fromhex('525400123457'),self.tx,self.ev,None,100)
        q=t92.Request();q.version=1;q.op=CONFIG;q.handle=1;q.ip=0x0a00030f;q.mask=0xffffff00;q.gateway=0x0a000302;q.dns=0x0a000303
        self.assertEqual(self.L.net_request70(other,C.byref(q)),0);self.assertEqual(q.result,0)
        q.op=1;q.length=0;self.assertEqual(self.L.net_request70(other,C.byref(q)),0);self.assertEqual(q.ip,0x0a00030f)
        self.assertEqual(self.request(1).ip,old.IP)

class Driver105(unittest.TestCase):
    def test_sys_pe_type_registration_and_manifest(self):
        from tools.build_driver105 import build
        from tools.build_subsystems91 import build_all
        from tools.kmod_manifest91 import header,verify_kernel,MARKER
        import hashlib
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d);out=build(p/'rtl8139.sys');raw=out.read_bytes()
            inc=ROOT/'src/kernel/kmod';shim=p/'t.c';shim.write_text('''#include "module_runtime.h"
static void *a(void*c,size_t n){(void)c;(void)n;return 0;}static void f(void*c,void*p,size_t n){(void)c;(void)p;(void)n;}static int pr(void*c,void*p,size_t n,unsigned x){(void)c;(void)p;(void)n;(void)x;return 0;}int reg105(const void*p,size_t n){static kmod_runtime91 r;r.memory=(kmod_memory91){0,a,f,pr};return kmod_image_register91(&r,p,n);}
''')
            so=p/'pe.so';subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror','-I',str(inc),str(shim),*[str(inc/x) for x in ('module_runtime.c','module_manager.c','pe32.c')],'-o',str(so)],check=True)
            api=C.CDLL(str(so));api.pe_inspect.argtypes=[C.c_void_p,C.c_size_t,C.c_void_p];api.pe_map.argtypes=[C.c_void_p,C.c_size_t,C.c_void_p,C.c_size_t,C.c_uint32];api.reg105.argtypes=[C.c_void_p,C.c_size_t]
            info=(C.c_uint32*10)();self.assertEqual(api.pe_inspect(raw,len(raw),info),0);self.assertEqual(info[8],3);self.assertEqual(api.reg105(raw,len(raw)),0)
            image=C.create_string_buffer(info[1]);self.assertEqual(api.pe_map(raw,len(raw),image,len(image),0x20000000),0)
            modules=build_all(p);kernel=MARKER+b'/MODULES/rtl8139.sys'+b''.join(hashlib.sha256(m.read_bytes()).digest() for m in [*modules,out]);self.assertIn('/MODULES/rtl8139.sys',header(p));self.assertEqual(len(verify_kernel(p,kernel)),8)
            out.unlink();self.assertRaises(ValueError,verify_kernel,p,kernel)
if __name__=='__main__':unittest.main()
