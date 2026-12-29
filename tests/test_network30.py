"""Exercise the actual freestanding protocol C code with an in-memory Ethernet link.
No host network access, emulator or root privileges needed."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib
import struct as S
import subprocess
import tempfile
import unittest
import os
from test_usb_console30 import State

ROOT=pathlib.Path(__file__).resolve().parents[1]
MAC=bytes.fromhex('525400123456')
GATE=bytes.fromhex('52550a000202')
BCAST=b'\xff'*6
IP=0x0a00020f
GW=0x0a000202
DNS=0x0a000203
MASK=0xffffff00
TX=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_void_p,C.c_uint32)
EV=C.CFUNCTYPE(None,C.c_void_p,C.c_int,C.c_uint32)
def csum(b):
    if len(b)%2: b+=b'\0'
    n=sum(S.unpack('!%dH'%(len(b)//2),b))
    while n>>16: n=(n&65535)+(n>>16)
    return (~n)&65535

def ethernet(payload,type=0x800,dst=MAC,src=GATE):
    return (dst+src+S.pack('!H',type)+payload).ljust(60,b'\0')
def ipv4(payload,proto,src=GW,dst=IP,frag=0x4000):
    h=S.pack('!BBHHHBBHII',0x45,0,len(payload)+20,1,frag,64,proto,0,src,dst)
    return ethernet(h[:10]+S.pack('!H',csum(h))+h[12:]+payload)
def udp(payload,sp,dp,src=GW,dst=IP):
    p=S.pack('!HHHH',sp,dp,len(payload)+8,0)+payload
    check=csum(S.pack('!IIBBH',src,dst,0,17,len(p))+p) or 65535
    return ipv4(p[:6]+S.pack('!H',check)+p[8:],17,src,dst)
def tcp(sp,dp,seq,ack,flags,data=b'',window=512,src=GW,dst=IP):
    p=S.pack('!HHIIBBHHH',sp,dp,seq,ack,0x50,flags,window,0,0)+data
    check=csum(S.pack('!IIBBH',src,dst,0,6,len(p))+p)
    return ipv4(p[:16]+S.pack('!H',check)+p[18:],6,src,dst)
def arp(op,src=GW,dst=IP,smac=GATE,tmac=MAC):
    return ethernet(S.pack('!HHBBH6sI6sI',1,0x800,6,4,op,smac,src,tmac,dst),0x806)

class Network30(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        p=pathlib.Path(cls.tmp.name)
        # Do not assume C structure alignment/size in ctypes.
        (p/'shim.c').write_text('#include "network.h"\n'
          'static net_state s; static int online=1;\nnet_state* state(void){return &s;}\nnet_state* native_net_state(void){return online?&s:0;}\nvoid set_online(int enabled){online=enabled;}\n'
          'u32 info(int n){switch(n){case 0:return s.state;case 1:return s.ip;case 2:return s.gateway;case 3:return s.dns;case 4:return s.dropped;case 5:return s.mask;default:return s.xid;}}\n')
        so=p/('net.dll' if os.name=='nt' else 'net.so')
        src=ROOT/'src/native/network'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-DREDE_NETWORK30=1','-I',str(src),str(p/'shim.c'),str(src/'network.c'),str(src/'dns.c'),str(src/'net.c'),str(src.parent/'console.c'),str(src.parent/'console_net.c'),str(src.parent/'fat32.c'),'-o',str(so)],check=True)
        cls.lib=C.CDLL(str(so));L=cls.lib;P=C.c_void_p;U=C.c_uint32;H=C.c_uint16;I=C.c_int
        specs={'state':(P,[]),'info':(U,[I]),'net_init':(None,[P,P,TX,EV,P,U]),'net_tick':(None,[P,U]),'net_input':(I,[P,P,U]),'net_udp_bind':(I,[P,H]),'net_udp_close':(I,[P,I]),'net_udp_send':(I,[P,I,U,H,P,U]),'net_udp_recv':(I,[P,I,P,P,P,U]),'net_ping':(I,[P,U]),'net_ping_query':(I,[P,U]),'net_ping_result':(I,[P,P,P]),'net_ping_cancel':(None,[P]),'con_init':(None,[P]),'con_key':(I,[P,U,P,P]),'con_view':(None,[P,U,U,P,P]),'con_net_tick':(I,[P,P,U]),'con_net_cancel':(None,[P,P]),'set_online':(None,[I]),'net_checksum':(H,[P,U]),'net_dns_query':(I,[P,U,H,C.c_char_p]),'net_dns_answer':(I,[P,U,H,P]),'net_tcp_connect':(I,[P,H,U,H]),'net_tcp_status':(I,[P]),'net_tcp_send':(I,[P,P,U]),'net_tcp_recv':(I,[P,P,U]),'net_tcp_close':(I,[P])}
        for name,(result,args) in specs.items():
            f=getattr(L,name);f.restype=result;f.argtypes=args
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def setUp(self):
        self.frames=[];self.events=[];self.L=self.lib;self.s=self.L.state()
        self.tx=TX(lambda _,p,n:self.frames.append(C.string_at(p,n)) or 0)
        self.ev=EV(lambda _,e,n:self.events.append((e,n)))
        self.L.set_online(1);self.L.net_init(self.s,MAC,self.tx,self.ev,None,100)
    def tick(self,n):self.L.net_tick(self.s,n)
    def inject(self,f):return self.L.net_input(self.s,f,len(f))
    def dhcp(self,typ,xid=None,options=None):
        p=bytearray(240);p[:3]=b'\x02\x01\x06';S.pack_into('!I',p,4,self.L.info(6) if xid is None else xid);S.pack_into('!I',p,16,IP);p[28:34]=MAC;p[236:240]=b'\x63\x82\x53\x63'
        p+=bytes([53,1,typ,54,4])+S.pack('!I',GW)
        for tag,v in [(1,MASK),(3,GW),(6,DNS),(51,3600),(58,1800)]:p+=bytes([tag,4])+S.pack('!I',v)
        p+=b'\xff' if options is None else options
        return udp(p,67,68,dst=0xffffffff)
    def bound(self):
        self.tick(100);f=self.frames[-1];self.assertEqual(f[:6],BCAST);self.assertEqual(f[42:45],b'\x01\x01\x06');self.assertEqual(f[282:285],b'\x35\x01\x01');self.assertEqual(csum(f[14:34]),0)
        self.assertEqual(self.inject(self.dhcp(2)),0);self.assertEqual(self.L.info(0),2);self.assertEqual(self.frames[-1][282:285],b'\x35\x01\x03')
        self.assertEqual(self.inject(self.dhcp(5)),0);self.assertEqual(self.L.info(0),3);self.assertEqual(self.L.info(1),IP);self.assertEqual(self.L.info(2),GW);self.assertEqual(self.L.info(3),DNS);self.assertEqual(self.L.info(5),MASK)
        self.tick(101);self.assertEqual(self.frames[-1][12:14],b'\x08\x06');self.assertEqual(self.inject(arp(2)),0)
        self.tick(102);self.assertEqual(self.frames[-1][34],8);self.assertIn((2,GW),self.events)
    def test_dhcp_arp_icmp(self):
        self.bound();p=bytearray(self.frames[-1][34:50]);p[0]=0;p[2:4]=b'\0\0';p[2:4]=S.pack('!H',csum(p));self.assertEqual(self.inject(ipv4(p,1)),0);self.assertIn((3,GW),self.events)
        request=bytearray(b'\x08\x00\0\0\x01\x02\x03\x04ping');request[2:4]=S.pack('!H',csum(request));self.assertEqual(self.inject(ipv4(request,1)),0);self.assertEqual(self.frames[-1][34],0);self.assertEqual(csum(self.frames[-1][34:34+len(request)]),0)
        self.assertEqual(self.inject(arp(1)),0);self.assertEqual(self.frames[-1][20:22],b'\0\x02')
        self.tick(180100);self.assertEqual(self.L.info(0),1);self.assertIn((4,IP),self.events)
    def test_dhcp_reject_and_retry(self):
        self.tick(100);self.assertEqual(self.inject(self.dhcp(2,xid=1)),-1);self.assertEqual(self.inject(self.dhcp(2,options=b'\x01\x10\x02')),-1);self.assertEqual(self.L.info(0),1)
        self.tick(400);self.assertEqual(len(self.frames),2);self.assertEqual(self.inject(self.dhcp(2)),0);self.tick(700);self.assertEqual(self.L.info(0),1);self.assertEqual(self.inject(self.dhcp(5)),-1)
    def test_udp_sockets_and_bounds(self):
        self.bound();h=self.L.net_udp_bind(self.s,7000);self.assertGreater(h,0);self.assertEqual(self.L.net_udp_bind(self.s,7000),-1);self.assertEqual(self.L.net_udp_bind(self.s,68),-1)
        body=b'abcde';self.assertEqual(self.inject(udp(body,9000,7000)),0);self.assertEqual(self.inject(udp(b'overwrite',9000,7000)),-1)
        peer=C.c_uint32();port=C.c_uint16();buf=C.create_string_buffer(512);self.assertEqual(self.L.net_udp_recv(self.s,h,C.byref(peer),C.byref(port),buf,2),-1)
        self.assertEqual(self.L.net_udp_recv(self.s,h,C.byref(peer),C.byref(port),buf,512),5);self.assertEqual(buf.raw[:5],body);self.assertEqual((peer.value,port.value),(GW,9000));self.assertEqual(self.L.net_udp_recv(self.s,h,None,None,buf,512),-2)
        self.assertEqual(self.L.net_udp_send(self.s,h,GW,9000,body,len(body)),0);f=self.frames[-1];self.assertEqual(f[42:47],body);p=f[34:47];self.assertEqual(csum(S.pack('!IIBBH',IP,GW,0,17,len(p))+p),0)
        self.assertEqual(self.L.net_udp_send(self.s,h,0x0a000244,9000,body,5),-2);self.assertEqual(self.frames[-1][12:14],b'\x08\x06');self.assertEqual(self.inject(udp(b'x'*513,9000,7000)),-1)
        bad=bytearray(udp(body,9000,7000));bad[42]^=1;self.assertEqual(self.inject(bytes(bad)),-1);self.assertEqual(self.inject(ipv4(b'\0'*8,17,frag=0x2000)),-1);self.assertEqual(self.inject(b'\0'*13),-1)
        self.assertEqual(self.L.net_udp_close(self.s,h),0);self.assertEqual(self.L.net_udp_close(self.s,h),-1)
    def test_tcp_handshake_data_and_close(self):
        self.bound();L=self.L;s=self.s;self.assertEqual(L.net_tcp_connect(s,12345,GW,80),0);syn=self.frames[-1];self.assertEqual(syn[47],2);iss=S.unpack_from('!I',syn,38)[0];ack=(iss+1)&0xffffffff
        self.assertEqual(self.inject(tcp(80,12345,500,ack+1,0x12)),-1);self.assertEqual(L.net_tcp_status(s),1)
        self.assertEqual(self.inject(tcp(80,12345,500,ack,0x12)),0);self.assertEqual(L.net_tcp_status(s),2);self.assertEqual(self.frames[-1][47],16)
        self.assertEqual(L.net_tcp_send(s,b'hello',5),5);self.assertEqual(L.net_tcp_send(s,b'x',1),-2);self.assertEqual(self.frames[-1][54:59],b'hello')
        self.tick(302);self.assertEqual(self.frames[-1][54:59],b'hello');end=(ack+5)&0xffffffff
        self.assertEqual(self.inject(tcp(80,12345,501,end,0x18,b'world')),0);self.assertEqual(S.unpack_from('!H',self.frames[-1],48)[0],0);buf=C.create_string_buffer(512);self.assertEqual(L.net_tcp_recv(s,buf,512),5);self.assertEqual(buf.raw[:5],b'world');self.assertEqual(S.unpack_from('!H',self.frames[-1],48)[0],512)
        self.assertEqual(L.net_tcp_close(s),0);self.assertEqual(L.net_tcp_status(s),3);self.assertEqual(self.inject(tcp(80,12345,506,(end+1)&0xffffffff,0x11)),0);self.assertEqual(L.net_tcp_status(s),8);self.tick(6302);self.assertEqual(L.net_tcp_status(s),0)
    def test_print_ack_small_reads_and_fin(self):
        self.bound(); L=self.L; s=self.s
        P=C.c_void_p; I=C.c_int; U=C.c_uint32; H=C.c_uint16
        for name,args in {'net_tcp_connect71':[P,H,U,H], 'net_tcp_recv71':[P,I,P,U], 'net_tcp_status71':[P,I], 'net_tcp_abort71':[P,I]}.items():
            f=getattr(L,name); f.argtypes=args; f.restype=I
        for segments in [(b'OK 42\n',), (b'OK ',b'42\n')]:
            h=L.net_tcp_connect71(s,12345,GW,9200); self.assertGreater(h,0)
            ack=(S.unpack_from('!I',self.frames[-1],38)[0]+1)&0xffffffff
            self.assertEqual(self.inject(tcp(9200,12345,500,ack,0x12)),0)
            seq=501; result=bytearray(); buf=C.create_string_buffer(1)
            for i,chunk in enumerate(segments):
                final=i==len(segments)-1
                self.assertEqual(self.inject(tcp(9200,12345,seq,ack,0x19 if final else 0x18,chunk)),0)
                seq+=len(chunk)
                self.assertEqual(S.unpack_from('!H',self.frames[-1],48)[0],0)
                for j in range(len(chunk)):
                    self.assertEqual(L.net_tcp_recv71(s,h,buf,1),1)
                    result.extend(buf.raw)
                    if j<len(chunk)-1:
                        self.assertEqual(S.unpack_from('!H',self.frames[-1],48)[0],0)
                self.assertEqual(S.unpack_from('!H',self.frames[-1],48)[0],512)
                self.assertEqual(L.net_tcp_recv71(s,h,buf,1),0 if final else -2)
            self.assertEqual(result,b'OK 42\n')
            self.assertEqual(L.net_tcp_status71(s,h),5)
            self.assertEqual(L.net_tcp_abort71(s,h),0)

    def test_inbound_tcp_queues_four_segments(self):
        self.bound()
        net, state = self.L, self.s
        pointer, integer = C.c_void_p, C.c_int
        for name, args in {
            'net_tcp_listen71': [pointer, C.c_uint16],
            'net_tcp_accept71': [pointer, integer, pointer, pointer],
            'net_tcp_recv71': [pointer, integer, pointer, C.c_uint32],
        }.items():
            entry = getattr(net, name)
            entry.restype, entry.argtypes = integer, args

        listener = net.net_tcp_listen71(state, 2122)
        self.assertGreater(listener, 0)
        self.assertEqual(self.inject(tcp(54321, 2122, 1000, 0, 2)), 0)
        syn_ack = self.frames[-1]
        ack = (S.unpack_from('!I', syn_ack, 38)[0] + 1) & 0xffffffff
        self.assertEqual(S.unpack_from('!H', syn_ack, 48)[0], 5840)
        self.assertEqual(S.unpack_from('!H', syn_ack, 56)[0], 1460)
        self.assertEqual(self.inject(tcp(54321, 2122, 1001, ack, 0x10)), 0)
        stream = net.net_tcp_accept71(state, listener, None, None)
        self.assertGreater(stream, 0)
        segments = [bytes((i, 255 - i)) * 730 for i in range(4)]
        seq = 1001
        for i, segment in enumerate(segments):
            self.assertEqual(self.inject(tcp(54321, 2122, seq, ack, 0x18, segment)), 0)
            seq += len(segment)
            self.assertEqual(S.unpack_from('!H', self.frames[-1], 48)[0], (3 - i) * 1460)
        self.assertEqual(self.inject(tcp(54321, 2122, seq, ack, 0x18, b'x')), -1)
        self.assertEqual(self.inject(tcp(54321, 2122, seq, ack, 0x11)), 0)

        buf = C.create_string_buffer(512)
        received = bytearray()
        for size in [512] * 11 + [208]:
            self.assertEqual(net.net_tcp_recv71(state, stream, buf, len(buf)), size)
            received.extend(buf.raw[:size])
        self.assertEqual(received, b''.join(segments))
        self.assertEqual(net.net_tcp_recv71(state, stream, buf, len(buf)), 0)
        self.assertEqual(S.unpack_from('!H', self.frames[-1], 48)[0], 5840)

    def test_multiple_tcp71_and_listener(self):
        self.bound();L=self.L;s=self.s;P=C.c_void_p;I=C.c_int;U=C.c_uint32;H=C.c_uint16
        for name,args in {'net_tcp_connect71':[P,H,U,H],'net_tcp_status71':[P,I],'net_tcp_listen71':[P,H],'net_tcp_accept71':[P,I,P,P],'net_tcp_send71':[P,I,P,U],'net_tcp_recv71':[P,I,P,U],'net_tcp_abort71':[P,I]}.items():
            f=getattr(L,name);f.argtypes=args;f.restype=I
        a=L.net_tcp_connect71(s,12345,GW,21);self.assertEqual(a,1);sa=S.unpack_from('!I',self.frames[-1],38)[0]+1
        b=L.net_tcp_connect71(s,12346,GW,23);self.assertEqual(b,2);sb=S.unpack_from('!I',self.frames[-1],38)[0]+1
        self.assertEqual(self.inject(tcp(23,12346,700,sb,0x12)),0)
        self.assertEqual(self.inject(tcp(21,12345,500,sa,0x12)),0)
        self.assertEqual(L.net_tcp_status71(s,a),2);self.assertEqual(L.net_tcp_status71(s,b),2)
        self.assertEqual(self.inject(tcp(21,12345,501,sa,0x18,b'abc')),0)
        self.assertEqual(self.inject(tcp(23,12346,701,sb,0x18,b'xyz')),0)
        buf=C.create_string_buffer(512);self.assertEqual(L.net_tcp_recv71(s,b,buf,512),3);self.assertEqual(buf.raw[:3],b'xyz')
        self.assertEqual(L.net_tcp_recv71(s,a,buf,512),3);self.assertEqual(buf.raw[:3],b'abc')
        h=L.net_tcp_listen71(s,2121);self.assertEqual(h,0x101)
        self.assertEqual(self.inject(tcp(5000,2121,900,0,2)),0);ss=(S.unpack_from('!I',self.frames[-1],38)[0]+1)&0xffffffff
        self.assertEqual(L.net_tcp_accept71(s,h,None,None),-2)
        self.assertEqual(self.inject(tcp(5000,2121,901,ss,0x10)),0)
        ip=U();port=H();c=L.net_tcp_accept71(s,h,C.byref(ip),C.byref(port));self.assertEqual((c,ip.value,port.value),(3,GW,5000))
        d=L.net_tcp_connect71(s,12347,GW,80);self.assertEqual(d,4);self.assertEqual(L.net_tcp_abort71(s,d),0)
        self.assertEqual(L.net_tcp_abort71(s,c),0);self.assertEqual(L.net_tcp_abort71(s,h),0)
        self.assertEqual(L.net_tcp_status71(s,a),2);self.assertEqual(L.net_tcp_status71(s,b),2)

    def test_tcp_timeout(self):
        self.bound();self.assertEqual(self.L.net_tcp_connect(self.s,12345,GW,80),0)
        for i in range(1,14):self.tick(102+i*200)
        self.assertEqual(self.L.net_tcp_status(self.s),9)
    def test_dns_helpers(self):
        b=C.create_string_buffer(512);n=self.L.net_dns_query(b,512,0x1234,b'example.test');self.assertGreater(n,12);query=b.raw[:n];self.assertEqual(query[12:],b'\x07example\x04test\x00\x00\x01\x00\x01')
        resp=S.pack('!HHHHHH',0x1234,0x8180,1,1,0,0)+query[12:]+b'\xc0\x0c'+S.pack('!HHIH',1,1,60,4)+S.pack('!I',IP);ip=C.c_uint32()
        self.assertEqual(self.L.net_dns_answer(resp,len(resp),0x1234,C.byref(ip)),0);self.assertEqual(ip.value,IP);self.assertEqual(self.L.net_dns_answer(resp,len(resp)-1,0x1234,C.byref(ip)),-1)
        loop=resp[:12]+b'\xc0\x0c'+resp[14:];self.assertEqual(self.L.net_dns_answer(loop,len(loop),0x1234,C.byref(ip)),-1);self.assertEqual(self.L.net_dns_query(b,512,1,b'a..b'),-1)

    def console(self):
        c=State();self.L.con_init(C.byref(c));return c
    def command(self,c,cmd):
        for k in cmd.encode('ascii'):self.assertEqual(self.L.con_key(C.byref(c),k,None,None),0)
        self.assertEqual(self.L.con_key(C.byref(c),13,None,None),0)
    def text(self,c):
        b=C.create_string_buffer(128*64);m=(C.c_uint32*4)();self.L.con_view(C.byref(c),100,64,b,m)
        return '\n'.join(b.raw[i*128:(i+1)*128].split(b'\0')[0].decode('ascii') for i in range(64))
    def console_tick(self,c,t):
        self.tick(t);return self.L.con_net_tick(C.byref(c),self.s,t)
    def reply_frame(self,frame,src=GW,seq_change=False):
        p=bytearray(frame[34:74]);p[0]=0;p[2:4]=b'\0\0'
        if seq_change:p[7]^=1
        p[2:4]=S.pack('!H',csum(p));return ipv4(p,1,src=src)
    def test_ipconfig_exe(self):
        c=self.console();self.command(c,'ipconfig.exe');self.assertIn('DHCP configuration pending',self.text(c))
        self.bound();self.command(c,'IPCONFIG.EXE /ALL');t=self.text(c)
        for x in ('10.0.2.15','255.255.255.0','10.0.2.2','10.0.2.3','52-54-00-12-34-56','DHCP enabled'):self.assertIn(x,t)
        self.L.set_online(0);self.command(c,'ipconfig');self.assertIn('RTL8139 not available',self.text(c))
    def test_ping_exe_multiple_targets_and_timeouts(self):
        self.bound();c=self.console();target=0x0a000244
        self.command(c,'ping.exe -n 2 10.0.2.68');self.assertNotEqual(c.job.phase,0)
        self.console_tick(c,103);self.assertEqual(self.frames[-1][12:14],b'\x08\x06')
        self.assertEqual(self.inject(arp(2,src=target)),0);self.console_tick(c,104);f=self.frames[-1]
        self.assertEqual(S.unpack_from('!I',f,30)[0],target);self.assertEqual(f[38:40],b'RF')
        self.assertEqual(self.inject(self.reply_frame(f,GW)),-1)
        self.assertEqual(self.inject(self.reply_frame(f,target,True)),-1)
        self.tick(105);self.assertEqual(self.inject(self.reply_frame(f,target)),0);self.assertEqual(self.L.con_net_tick(C.byref(c),self.s,105),1)
        self.assertIn('Reply from 10.0.2.68: bytes=32 time=10ms TTL=64',self.text(c))
        self.console_tick(c,205);f2=self.frames[-1];self.assertNotEqual(f[40:42],f2[40:42]);self.assertEqual(self.inject(self.reply_frame(f,target)),-1)
        self.console_tick(c,305);self.assertEqual(c.job.phase,0);t=self.text(c);self.assertIn('Request timed out',t);self.assertIn('Sent = 2, Received = 1, Lost = 1',t)
        self.command(c,'ping -n 1 10.0.2.2');self.console_tick(c,306);self.L.con_key(C.byref(c),3,None,None);self.assertEqual(c.job.phase,0);self.assertIn('^C',self.text(c))
        self.command(c,'ping 10.0.2.69');self.console_tick(c,307);self.console_tick(c,607);self.assertIn('ARP timeout',self.text(c));self.L.con_net_cancel(C.byref(c),self.s)
    def test_ping_dns_then_echo(self):
        self.bound();c=self.console();self.command(c,'ping.exe -n 1 example.test')
        self.console_tick(c,103);self.assertEqual(self.frames[-1][12:14],b'\x08\x06');self.inject(arp(2,src=DNS));self.console_tick(c,104)
        f=self.frames[-1];self.assertEqual(S.unpack_from('!I',f,30)[0],DNS);sp=S.unpack_from('!H',f,34)[0];q=f[42:42+S.unpack_from('!H',f,38)[0]-8]
        answer=S.pack('!HHHHHH',S.unpack_from('!H',q)[0],0x8180,1,1,0,0)+q[12:]+b'\xc0\x0c'+S.pack('!HHIH',1,1,60,4)+S.pack('!I',GW)
        # Same transaction ID but wrong echoed name must not complete the lookup.
        wrong=answer.replace(b'example',b'examplx',1);self.assertEqual(self.inject(udp(wrong,53,sp,src=DNS)),0);self.console_tick(c,105);self.assertEqual(c.job.phase,2)
        self.assertEqual(self.inject(udp(answer,53,sp,src=DNS)),0);self.console_tick(c,106);self.assertEqual(c.job.target,GW);self.assertEqual(c.job.socket,0)
        self.console_tick(c,107);f=self.frames[-1];self.assertEqual(self.inject(self.reply_frame(f)),0);self.console_tick(c,108);self.assertEqual(c.job.phase,0);self.assertIn('Sent = 1, Received = 1, Lost = 0',self.text(c))
    def test_ping_local_without_adapter(self):
        self.L.set_online(0);c=self.console();self.command(c,'ping.exe -n 1 127.0.0.1');self.L.con_net_tick(C.byref(c),None,1000);self.assertEqual(c.job.phase,0);self.assertIn('(local)',self.text(c));self.assertIn('Sent = 1, Received = 1, Lost = 0',self.text(c))
        self.command(c,'ping 10.0.2.2');self.assertIn('Network adapter not ready',self.text(c));self.assertEqual(c.job.phase,0)

if __name__=='__main__':unittest.main()
