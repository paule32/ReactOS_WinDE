"""Stage 92: exercise actual Ring-3 application/DLL and kernel protocol C code.
Transport is an in-memory Ethernet link, not an emulated RTL8139 PCI device.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import pathlib
import struct as S
import subprocess
import tempfile
import unittest
import os
from tests import test_network30 as old
ROOT = pathlib.Path(__file__).resolve().parents[1]
P, U, I = C.c_void_p, C.c_uint32, C.c_int
OK, ERROR, AGAIN, TIMEOUT, OFFLINE = 0, -1, -2, -3, -4
SENT, REPLY, LOCAL = 1, 2, 4
START, STEP, STOP, RUNNING, DONE, FAILED = 1, 2, 4, 1, 4, 5

class App(C.Structure):
    _fields_ = [('version', U), ('op', U), ('status', U), ('length', U),
                ('program', C.c_char*16), ('input', C.c_char*256),
                ('prompt', C.c_char*32), ('output', C.c_ubyte*512)]

class Request(C.Structure):
    _fields_ = [('version', U), ('op', U), ('result', I)] + [(n, U) for n in
        'ip mask gateway dns now peer port local handle length rtt ttl state'.split()] + [
        ('mac', C.c_ubyte*6), ('reserved', C.c_ubyte*2), ('data', C.c_ubyte*512)]

class Network92(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        p = pathlib.Path(cls.tmp.name)
        shim = p/'shim.c'
        shim.write_text('''#include "src/native/network/net.h"
#include "src/userland/ws2_32/ws2_32.h"
#include "src/userland/shell32/app.h"
static net_state s, other105;
static net_capture105 cap105;
net_state* other_state105(void){return &other105;}
static unsigned module_calls[3];
static void module_tick(net_state*n,u32 now){module_calls[0]++;net_tick(n,now);}
static int module_input(net_state*n,const u8*f,u32 len){module_calls[1]++;return net_input(n,f,len);}
static int module_request(net_state*n,rede_net70*r){module_calls[2]++;return net_request70(n,r);}
static net_service91 module={sizeof(net_service91),NET92_SERVICE_ABI,net_init,module_tick,module_input,module_request,sizeof(net_state),NET92_SERVICE_VERSION};
int bind_test(int kind){if(!kind)return net_bind92(0,&s);module.state_size=kind==2?1:sizeof(net_state);return net_bind92(&module,&s);}
unsigned calls_test(unsigned i){return module_calls[i];}
static int online=1, mode, tx_fail, adapter=2;
static u32 target;
static net_tx_fn real_tx;
static int tx(void*c,const u8*f,u32 n){return tx_fail?-1:real_tx(c,f,n);}
net_state* state(void){return &s;}
net_state* native_net_state(void){return online?&s:0;}
void set_online(int enabled){online=enabled;}
void set_mode(int m){mode=m;}
void set_adapter(int a){adapter=a;}
void set_tx_fail(int fail){tx_fail=fail;}
void init92(const u8*mac,net_tx_fn cb,net_event_fn ev,u32 now){real_tx=cb;net_init(&s,mac,tx,ev,0,now);s.capture105=&cap105;cap105.enabled=0;cap105.count=0;}
u32 info(int n){switch(n){case 0:return s.state;case 1:return s.ip;case 2:return s.gateway;case 3:return s.dns;case 4:return s.dropped;case 5:return s.mask;default:return s.xid;}}
uint32_t RedeNetCall(rede_net70*r){
 if(mode==1)return 0; /* transport says success, no copy-back */
 if(mode==6)return 0xffffffffu; /* syscall failure */
 if(r->op==N70_PING_START)target=r->peer;
 if(r->op==N70_PING_POLL&&mode>=2){r->result=0;r->reserved[0]=N92_ACK0;r->reserved[1]=N92_ACK1;r->peer=target;r->state=N92_SENT|N92_REPLY;r->ttl=64;
   if(mode==2)r->state=0; if(mode==3)r->peer^=1; if(mode==4)r->ttl=0; if(mode==5)r->reserved[1]=0; if(mode==7)r->state|=N92_LOCAL; if(mode==8)return 0xffffffffu;return 0;}
 int rc=net_request70(native_net_state(),r);if(!rc&&r->op==N70_INFO){if(!online)r->handle=adapter;rede_net_diag92 d={N92_DIAG_VERSION,online?0x039200u:N92_PCI_NONE,0xc001,0,1};r->length=sizeof d;for(unsigned i=0;i<sizeof d;i++)r->data[i]=((const u8*)&d)[i];}return rc?0xffffffffu:0;
}
#define app_entry ping_app92
#include "src/userland/netapps/ping.c"
#undef app_entry
#define app_entry ipconfig_app92
#include "src/userland/netapps/ipconfig.c"
#undef app_entry
#define app_entry nslookup_app113
#include "src/userland/netapps/nslookup.c"
#undef app_entry
''')
        src=ROOT/'src/native/network'
        so=p/('network92.dll' if os.name=='nt' else 'network92.so')
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-I',str(ROOT),str(shim),str(src/'network.c'),str(src/'dns.c'),str(src/'net.c'),str(src/'net_dispatch.c'),str(ROOT/'src/drivers/network/pci.c'),str(ROOT/'src/userland/ws2_32/ws2_32.c'),'-o',str(so)],check=True)
        cls.lib=C.CDLL(str(so));L=cls.lib
        specs={'state':(P,[]),'bind_test':(I,[I]),'calls_test':(U,[U]),'net_tick92':(None,[P,U]),'net_input92':(I,[P,P,U]),'net_request92':(I,[P,C.POINTER(Request)]),'net_module_active92':(I,[]),'rtl8139_find_pci92':(I,[P,C.POINTER(U),C.POINTER(U)]),'info':(U,[I]),'init92':(None,[P,old.TX,old.EV,U]),'net_tick':(None,[P,U]),'net_input':(I,[P,P,U]),'set_online':(None,[I]),'set_mode':(None,[I]),'set_tx_fail':(None,[I]),'set_adapter':(None,[I]),'net_request70':(I,[P,C.POINTER(Request)]),'RedeNetInfo':(I,[C.POINTER(Request)]),'RedePingStart':(I,[U]),'RedePingPollEx':(I,[C.POINTER(U),C.POINTER(U),C.POINTER(U)]),'RedePingCancel':(I,[]),'ping_app92':(I,[C.POINTER(App)]),'ipconfig_app92':(I,[C.POINTER(App)]),'nslookup_app113':(I,[C.POINTER(App)]),'RedeDnsStart':(I,[C.c_char_p]),'RedeDnsStartEx':(I,[C.c_char_p,U,U]),'RedeDnsPollEx':(I,[C.POINTER(U),C.POINTER(U),C.POINTER(U),C.POINTER(U)]),'RedeDnsCancel':(I,[])}
        for name,(result,args) in specs.items():
            f=getattr(L,name);f.restype=result;f.argtypes=args
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def setUp(self):
        self.frames=[];self.events=[];self.L=self.lib;self.s=self.L.state()
        self.tx=old.TX(lambda _,p,n:self.frames.append(C.string_at(p,n)) or 0)
        self.ev=old.EV(lambda _,e,n:self.events.append((e,n)))
        self.L.bind_test(0);self.L.set_mode(0);self.L.set_online(1);self.L.set_tx_fail(0);self.L.set_adapter(2);self.L.RedePingCancel()
        self.L.init92(old.MAC,self.tx,self.ev,100)
    tick=old.Network30.tick;inject=old.Network30.inject;dhcp=old.Network30.dhcp;bound=old.Network30.bound;reply_frame=old.Network30.reply_frame
    def poll(self):
        rtt,ttl,flags=U(),U(),U();rc=self.L.RedePingPollEx(C.byref(rtt),C.byref(ttl),C.byref(flags));return rc,rtt.value,ttl.value,flags.value
    def app(self,command,fn='ping_app92'):
        a=App();a.version=1;a.op=START;a.input=command.encode();self.assertEqual(getattr(self.L,fn)(C.byref(a)),0);return a,self.output(a)
    def step(self,a):
        a.op=STEP;self.assertEqual(self.L.ping_app92(C.byref(a)),0);return self.output(a)
    def output(self,a):return bytes(a.output[:a.length]).decode()
    def test_external_offline_and_invalid(self):
        self.L.set_online(0)
        for target in ['192.168.10.1','192.168.1.1','192.168.2.2','192.0.2.123','8.8.8.8']:
            with self.subTest(target=target):
                a,t=self.app(target);self.assertEqual(a.status,FAILED);self.assertIn('Network adapter not ready',t);self.assertIn('Sent = 0, Received = 0, Lost = n/a (no packets sent)',t);self.assertNotIn('Reply from',t)
        a,t=self.app('999.999.999.999');self.assertEqual(a.status,FAILED);self.assertIn('Invalid IPv4 address',t)
        self.assertEqual(self.frames,[])
    def test_loopback_without_adapter(self):
        self.L.set_online(0);a,t=self.app('127.0.0.1')
        while a.status==RUNNING:t+=self.step(a)
        self.assertEqual(a.status,DONE);self.assertEqual(t.count('Reply from 127.0.0.1'),4);self.assertEqual(t.count('(local)'),4);self.assertIn('Sent = 4, Received = 4, Lost = 0',t);self.assertEqual(self.frames,[])
    def test_transport_no_copyback_and_trap_failure(self):
        for mode in (1,6):
            self.L.set_mode(mode);a,t=self.app('192.168.1.1');self.assertEqual(a.status,FAILED);self.assertNotIn('Reply from',t);self.assertIn('no packets sent',t)
    def test_malformed_success_rejected_by_dll_and_app(self):
        self.bound()
        for mode in (2,3,4,5,7,8):
            self.L.set_mode(0);self.L.RedePingCancel();a,t=self.app('-n 1 192.168.2.2');self.assertEqual(a.status,RUNNING)
            self.L.set_mode(mode);t+=self.step(a);self.assertEqual(a.status,FAILED);self.assertNotIn('Reply from',t);self.assertIn('Received = 0',t)
    def test_external_timeout_and_wrong_peer(self):
        self.bound();a,t=self.app('-n 1 192.168.1.1');self.assertEqual(a.status,RUNNING);f=self.frames[-1]
        self.assertEqual(S.unpack_from('!I',f,30)[0],0xc0a80101);self.assertEqual(f[:6],old.GATE);self.assertEqual(self.inject(self.reply_frame(f,0xc0a80202)),-1)
        self.assertEqual(self.inject(self.reply_frame(f,0xc0a80101,True)),-1)
        self.tick(202);t+=self.step(a);self.assertEqual(a.status,FAILED);self.assertIn('Sent = 1, Received = 0, Lost = 1',t);self.assertNotIn('Reply from',t)
        self.assertEqual(self.inject(self.reply_frame(f,0xc0a80101)),-1)
        n=Request();self.assertEqual(self.L.RedeNetInfo(C.byref(n)),OK);self.assertEqual((n.port,n.local),(1,0));self.assertGreater(n.peer,0)
    def test_valid_external_reply_and_duplicate(self):
        self.bound();a,t=self.app('-n 1 192.168.2.2');f=self.frames[-1];self.tick(103)
        self.assertEqual(self.inject(self.reply_frame(f,0xc0a80202)),0);self.assertEqual(self.inject(self.reply_frame(f,0xc0a80202)),-1);t+=self.step(a);self.assertEqual(a.status,DONE);self.assertIn('Reply from 192.168.2.2',t);self.assertIn('Sent = 1, Received = 1, Lost = 0',t);self.assertNotIn('(local)',t)
        n=Request();self.assertEqual(self.L.RedeNetInfo(C.byref(n)),OK);self.assertEqual((n.port,n.local),(1,1))
    def test_late_reply_before_poll_is_rejected(self):
        self.bound();self.assertEqual(self.L.RedePingStart(0xc0a80101),OK);self.assertEqual(self.poll()[0],AGAIN);f=self.frames[-1];self.tick(202);self.assertEqual(self.inject(self.reply_frame(f,0xc0a80101)),-1);self.assertEqual(self.poll(),(TIMEOUT,0,0,SENT))
    def test_send_failure_is_not_packet_loss(self):
        self.bound();self.L.set_tx_fail(1);a,t=self.app('-n 1 192.168.2.2');self.assertEqual(a.status,FAILED);self.assertIn('Not sent = 1',t);self.assertIn('no packets sent',t);self.assertNotIn('Reply from',t)
        n=Request();self.assertEqual(self.L.RedeNetInfo(C.byref(n)),OK);self.assertEqual((n.port,n.local),(0,0))
    def test_arp_timeout_is_not_sent(self):
        self.bound();a,t=self.app('-n 1 10.0.2.68');self.assertEqual(a.status,RUNNING);self.tick(402);t+=self.step(a);self.assertEqual(a.status,FAILED);self.assertIn('ARP timeout',t);self.assertIn('Not sent = 1',t);self.assertIn('no packets sent',t)
    def test_ipconfig_loopback_and_adapter_diagnostics(self):
        self.L.set_online(0)
        for status,msg in [(2,'PCI device 10EC:8139 not found'),(3,'DMA memory unavailable'),(4,'Hardware initialization failed'),(5,'Device failure during polling'),(6,'PCI I/O BAR invalid')]:
            self.L.set_adapter(status);a,t=self.app('/all','ipconfig_app92');self.assertIn('127.0.0.1',t);self.assertIn(msg,t)
        self.L.set_online(1);a,t=self.app('/all','ipconfig_app92');self.assertIn('DHCP configuration pending',t)
        self.bound();a,t=self.app('/all','ipconfig_app92');self.assertEqual(a.status,DONE)
        for expected in ('10.0.2.15','10.0.2.2','10.0.2.3','52-54-00-12-34-56','Ethernet RX/TX queued/dropped','ICMP diagnostic TX/RX','Stack: network.kmod','I/O BAR: 0x0000C001','PCI bus/device/function: 3/18/2'):self.assertIn(expected,t)
    def test_no_active_ping_never_success(self):
        self.assertEqual(self.poll()[0],ERROR);r=Request();r.version=1;r.op=3;self.assertEqual(self.L.net_request70(self.s,C.byref(r)),OK);self.assertEqual(r.result,ERROR);self.assertEqual(r.state,0)
    def test_own_ip_is_explicitly_local(self):
        self.bound();before=len(self.frames);self.assertEqual(self.L.RedePingStart(old.IP),OK);self.assertEqual(self.poll(),(OK,0,64,SENT|REPLY|LOCAL));self.assertEqual(len(self.frames),before)

    def test_link_loss_between_attempts_terminates(self):
        self.bound();a,t=self.app('-n 2 192.168.2.2');f=self.frames[-1];self.tick(103)
        self.assertEqual(self.inject(self.reply_frame(f,0xc0a80202)),0);t+=self.step(a);self.assertEqual(a.status,RUNNING)
        self.L.set_online(0);t+=self.step(a);self.assertEqual(a.status,FAILED);self.assertIn('Network configuration lost',t);self.assertEqual(t.count('Reply from'),1);self.assertIn('Sent = 1, Received = 1, Lost = 0',t)
    def test_module_switch_preserves_dhcp_and_dispatches(self):
        self.bound();n=Request();n.version=1;n.op=1
        self.assertEqual(self.L.bind_test(2),-1);self.assertEqual(self.L.net_module_active92(),0)
        self.assertEqual(self.L.bind_test(1),0);self.assertEqual(self.L.net_module_active92(),1)
        before=[self.L.calls_test(i) for i in range(3)]
        self.L.net_tick92(self.s,103);f=old.arp(2);self.assertEqual(self.L.net_input92(self.s,f,len(f)),0)
        self.assertEqual(self.L.net_request92(self.s,C.byref(n)),0);self.assertEqual((n.ip,n.gateway,n.dns),(old.IP,old.GW,old.DNS));self.assertEqual([self.L.calls_test(i)-before[i] for i in range(3)],[1,1,1])
        self.assertEqual(self.L.bind_test(0),0);self.assertEqual(self.L.net_module_active92(),0);before=[self.L.calls_test(i) for i in range(3)]
        n=Request();n.version=1;n.op=1;self.assertEqual(self.L.net_request92(self.s,C.byref(n)),0);self.assertEqual(n.ip,old.IP);self.assertEqual([self.L.calls_test(i) for i in range(3)],before)
    def test_pci_multibus_multifunction_and_bar_errors(self):
        CB=C.CFUNCTYPE(U,U);addr=U();bar=U();base=(7<<16)|(11<<11);fn=base|(3<<8)
        dev={base:0x12348086,base+12:0x800000,fn:0x813910ec,fn+16:0xc001}
        callback=CB(lambda a:dev.get(a,0xffffffff));f=self.L.rtl8139_find_pci92
        self.assertEqual(f(callback,C.byref(addr),C.byref(bar)),0);self.assertEqual((addr.value,bar.value),(fn,0xc001))
        dev[fn+16]=0x10000000;self.assertEqual(f(callback,C.byref(addr),C.byref(bar)),-4);self.assertEqual(addr.value,fn)
        dev.clear();self.assertEqual(f(callback,C.byref(addr),C.byref(bar)),-1);self.assertEqual(addr.value,0xffffffff)

if __name__=='__main__':unittest.main()
