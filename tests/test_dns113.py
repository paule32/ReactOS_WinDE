"""DNS106-113 regression tests with real C resolver/WS2 and injected Ethernet.
These are protocol/ABI tests, not a live QEMU or Windows DNS proxy test.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import struct as S
import unittest
from tests import test_network30 as old
from tests import test_network92 as t92

START,POLL,CANCEL,CONTROL=13,14,15,24
OK,ERROR,AGAIN,TIMEOUT,OFFLINE=0,-1,-2,-3,-4
NXDOMAIN,SERVFAIL,REFUSED,NODATA,INVALID,ARP_TIMEOUT,TRANSPORT=-5,-6,-7,-8,-9,-10,-11
REPLY,CACHED,TCP,FORCE_TCP,BYPASS=1,2,4,8,16
U=C.c_uint32
SECOND=0x08080808
ANSWER=0xcb007109

def name(s):
    return b''.join(bytes([len(part)])+part.encode('ascii') for part in s.rstrip('.').split('.'))+b'\0'

def rr(owner,typ,ttl,data):
    return owner+S.pack('!HHIH',typ,1,ttl,len(data))+data

def response(q,records=(),flags=0x8180,authority=(),additional=()):
    return q[:2]+S.pack('!HHHHH',flags,1,len(records),len(authority),len(additional))+q[12:]+b''.join((*records,*authority,*additional))

def positive(q,ip=ANSWER,ttl=60):
    return response(q,[rr(b'\xc0\x0c',1,ttl,S.pack('!I',ip))])

class DNS113(unittest.TestCase):
    # Reuse the Stage-92 harness, not its inherited test cases.
    setUpClass=classmethod(t92.Network92.setUpClass.__func__)
    tearDownClass=classmethod(t92.Network92.tearDownClass.__func__)
    tick=old.Network30.tick;inject=old.Network30.inject;dhcp=old.Network30.dhcp;bound=old.Network30.bound
    app=t92.Network92.app;output=t92.Network92.output
    def setUp(self):
        t92.Network92.setUp(self)
        self.L.RedeDnsCancel()
        self.control(2)
        self.bound()
        self.control(3,ip=0,dns=0)
        self.control(2)
    def request(self,op,expected=0,**fields):
        r=t92.Request();r.version=1;r.op=op
        for k,v in fields.items():setattr(r,k,v)
        self.assertEqual(self.L.net_request70(self.s,C.byref(r)),0)
        self.assertEqual(r.result,expected)
        self.assertEqual(bytes(r.reserved),b'\x92\x6d')
        return r
    def control(self,handle=0,expected=0,**fields):return self.request(CONTROL,expected,handle=handle,**fields)
    def diag(self):
        r=self.control();fields='primary secondary server udp_tx udp_rx ignored tcp_queries cache_hits arp_waits attempts last_rc rcode txid wire_rx wire_drop wire_checksum wire_oversize'.split()
        self.assertEqual(r.length,4*len(fields));return dict(zip(fields,S.unpack('<'+'I'*len(fields),bytes(r.data[:r.length]))))
    def poll(self):
        ip,server,ttl,flags=U(),U(),U(),U();rc=self.L.RedeDnsPollEx(C.byref(ip),C.byref(server),C.byref(ttl),C.byref(flags));return rc,ip.value,server.value,ttl.value,flags.value
    def dns_begin(self,host='www.google.de',server=0,flags=0):
        self.assertEqual(self.L.RedeDnsStartEx(host.encode(),server,flags),OK)
    def udp_query(self,server=old.DNS):
        self.assertEqual(self.poll()[0],AGAIN)
        f=self.frames[-1]
        if f[12:14]==b'\x08\x06':
            target=S.unpack_from('!I',f,38)[0]
            self.assertEqual(self.inject(old.arp(2,src=target)),0)
            self.assertEqual(self.poll()[0],AGAIN);f=self.frames[-1]
        self.assertEqual(f[23],17);self.assertEqual(S.unpack_from('!I',f,30)[0],server)
        sp,dp,n,checksum=S.unpack_from('!HHHH',f,34);self.assertEqual(dp,53)
        self.assertGreaterEqual(sp,49152);self.assertNotEqual(checksum,0)
        self.assertEqual(old.csum(S.pack('!IIBBH',old.IP,server,0,17,n)+f[34:34+n]),0)
        return f[42:34+n],sp
    def answer(self,q,sp,data=None,server=old.DNS):
        self.assertEqual(self.inject(old.udp(data if data is not None else positive(q),53,sp,src=server)),0)
        return self.poll()
    def test_udp_checksum_name_and_cname_chain(self):
        self.dns_begin('WWW.Google.DE.')
        q,sp=self.udp_query();self.assertEqual(q[12:],name('www.google.de')+b'\0\1\0\1')
        # Unrelated A before the actual alias target, actual A before CNAME.
        canonical='server.google.de'
        records=[rr(name('wrong.example'),1,900,S.pack('!I',0x01010101)),rr(name(canonical),1,120,S.pack('!I',ANSWER)),rr(b'\xc0\x0c',5,30,name(canonical))]
        self.assertEqual(self.answer(q,sp,response(q,records)),(OK,ANSWER,old.DNS,30,REPLY))
        self.assertEqual(self.diag()['udp_rx'],1)
    def test_compressed_cname_target_and_owner(self):
        self.dns_begin('www.google.de');q,sp=self.udp_query()
        # CNAME target alias.google.de uses a pointer to google.de in question.
        target=b'\x05alias\xc0\x10';offset=len(q)+2+10
        records=[rr(b'\xc0\x0c',5,90,target),rr(S.pack('!H',0xc000|offset),1,150,S.pack('!I',ANSWER))]
        self.assertEqual(self.answer(q,sp,response(q,records)),(OK,ANSWER,old.DNS,90,REPLY))
    def test_cname_only_followup_and_ttl(self):
        self.dns_begin('one.example');q,sp=self.udp_query()
        self.assertEqual(self.answer(q,sp,response(q,[rr(b'\xc0\x0c',5,7,name('two.example'))]))[0],AGAIN)
        q2,sp2=self.udp_query();self.assertEqual(q2[12:],name('two.example')+b'\0\1\0\1');self.assertNotEqual((q[:2],sp),(q2[:2],sp2))
        self.assertEqual(self.answer(q2,sp2,positive(q2,ttl=60)),(OK,ANSWER,old.DNS,7,REPLY))
    def test_cname_cycle_across_messages(self):
        self.dns_begin('one.example');q,sp=self.udp_query()
        self.assertEqual(self.answer(q,sp,response(q,[rr(b'\xc0\x0c',5,60,name('two.example'))]))[0],AGAIN)
        q,sp=self.udp_query();self.assertEqual(self.answer(q,sp,response(q,[rr(b'\xc0\x0c',5,60,name('one.example'))]))[0],INVALID)
    def test_reject_wrong_server_port_id_question_and_malformed_tail(self):
        self.dns_begin('www.google.de');q,sp=self.udp_query();good=positive(q)
        for f in [old.udp(good,53,sp,src=SECOND),old.udp(good,54,sp,src=old.DNS),old.udp(bytes([good[0]^1])+good[1:],53,sp,src=old.DNS),old.udp(good.replace(b'google',b'gooogle',1),53,sp,src=old.DNS),old.udp(good+b'\0',53,sp,src=old.DNS),old.udp(good[:-1],53,sp,src=old.DNS)]:
            self.assertEqual(self.inject(f),0);self.assertEqual(self.poll()[0],AGAIN)
        bad=bytearray(old.udp(good,53,sp,src=old.DNS));bad[40]^=1
        self.assertEqual(self.inject(bytes(bad)),-1)
        self.assertEqual(self.inject(old.udp(b'X'*513,53,sp,src=old.DNS)),-1)
        self.assertEqual(self.poll()[0],AGAIN)
        d=self.diag();self.assertEqual(d['ignored'],6);self.assertEqual((d['wire_checksum'],d['wire_oversize'],d['wire_drop']),(1,1,2))
        self.assertEqual(self.answer(q,sp),(OK,ANSWER,old.DNS,60,REPLY))
    def test_nxdomain_refused_nodata_and_unrelated_a(self):
        for flags,records,expected in [(0x8183,[],NXDOMAIN),(0x8185,[],REFUSED),(0x8180,[],NODATA),(0x8180,[rr(name('evil.example'),1,60,S.pack('!I',ANSWER))],NODATA)]:
            self.dns_begin('not.example');q,sp=self.udp_query();self.assertEqual(self.answer(q,sp,response(q,records,flags))[0],expected)
    def test_primary_secondary_failover_and_explicit_server(self):
        self.control(3,ip=old.DNS,dns=SECOND);d=self.diag();self.assertEqual((d['primary'],d['secondary']),(old.DNS,SECOND))
        self.dns_begin();q,sp=self.udp_query();self.assertEqual(self.answer(q,sp,response(q,flags=0x8182))[0],AGAIN)
        q,sp=self.udp_query(SECOND);self.assertEqual(self.answer(q,sp,server=SECOND),(OK,ANSWER,SECOND,60,REPLY))
        self.dns_begin(server=old.DNS);q,sp=self.udp_query(old.DNS);self.assertEqual(self.answer(q,sp,positive(q,0x01010101),old.DNS),(OK,0x01010101,old.DNS,60,REPLY))
        self.dns_begin();self.assertEqual(self.poll(),(OK,ANSWER,SECOND,60,REPLY|CACHED))
    def test_dhcp_option6_secondary(self):
        self.request(20,handle=2);self.tick(103)
        self.assertEqual(self.inject(self.dhcp(2)),0)
        f=self.dhcp(5);n=S.unpack_from('!H',f,38)[0];payload=f[42:34+n];payload=payload.replace(b'\x06\x04'+S.pack('!I',old.DNS),b'\x06\x08'+S.pack('!II',old.DNS,SECOND))
        self.assertEqual(self.inject(old.udp(payload,67,68,dst=0xffffffff)),0)
        d=self.diag();self.assertEqual((d['primary'],d['secondary']),(old.DNS,SECOND))
    def test_cache_survives_application_reset_expires_and_flushes(self):
        self.dns_begin('Cache.Example');q,sp=self.udp_query();self.assertEqual(self.answer(q,sp,positive(q,ttl=2))[0],OK)
        self.request(16);before=len(self.frames);self.dns_begin('CACHE.example.');self.assertEqual(self.poll(),(OK,ANSWER,old.DNS,2,REPLY|CACHED));self.assertEqual(len(self.frames),before)
        p=self.control(1,port=0);self.assertEqual(bytes(p.data[:p.length]),b'cache.example');self.assertEqual(p.ttl,2)
        self.tick(302);self.control(1,AGAIN,port=0)
        self.dns_begin('cache.example');q,sp=self.udp_query();self.assertEqual(self.answer(q,sp)[0],OK)
        self.control(2);self.control(1,AGAIN,port=0)
    def test_zero_ttl_not_cached_and_invalid_name(self):
        self.dns_begin();q,sp=self.udp_query();self.assertEqual(self.answer(q,sp,positive(q,ttl=0))[0],OK);self.control(1,AGAIN,port=0)
        for invalid in ('','a..b','a..','a'*64+'.de'):
            self.assertLess(self.L.RedeDnsStart(invalid.encode()),0)
    def test_udp_retry_then_tcp_and_timeout(self):
        self.dns_begin();q,sp=self.udp_query();self.tick(402);self.assertEqual(self.poll()[0],AGAIN);q2,sp2=self.udp_query();self.assertNotEqual((q[:2],sp),(q2[:2],sp2))
        self.tick(702);self.assertEqual(self.poll()[0],AGAIN);self.assertEqual(self.frames[-1][23],6);self.assertEqual(self.diag()['tcp_queries'],1)
        self.tick(1202);self.assertEqual(self.poll()[0],TRANSPORT);self.assertEqual(self.poll()[0],ERROR)
    def tcp_reply(self,server,query=None):
        f=self.frames[-1];self.assertEqual(f[23],6);self.assertEqual(f[47],2)
        local,remote,seq=S.unpack_from('!HHI',f,34);self.assertEqual(remote,53)
        remote_seq=0x20304050
        self.assertEqual(self.inject(old.tcp(53,local,remote_seq,seq+1,0x12,src=server)),0)
        self.assertEqual(self.poll()[0],AGAIN);f=self.frames[-1]
        off=34+(f[46]>>4)*4;n=S.unpack_from('!H',f,16)[0]-20-(f[46]>>4)*4
        body=f[off:off+n];self.assertEqual(S.unpack_from('!H',body)[0],len(body)-2);q=body[2:]
        if query is not None:self.assertEqual(q,query)
        resp=positive(q,ttl=42);data=S.pack('!H',len(resp))+resp;ack=seq+1+len(body);remote_seq+=1
        # Split the two-byte TCP length prefix over segments.
        for i,chunk in enumerate([data[:1],data[1:12],data[12:]]):
            self.assertEqual(self.inject(old.tcp(53,local,remote_seq,ack,0x18,chunk,src=server)),0);remote_seq+=len(chunk)
            result=self.poll()
            if i<2:self.assertEqual(result[0],AGAIN)
        self.assertEqual(result,(OK,ANSWER,server,42,REPLY|TCP))
    def test_truncated_udp_fallback_real_tcp_segments(self):
        self.dns_begin();q,sp=self.udp_query();self.assertEqual(self.answer(q,sp,response(q,flags=0x8380))[0],AGAIN)
        self.tcp_reply(old.DNS,q)
    def test_forced_tcp_and_arp_timeout(self):
        self.dns_begin(server=SECOND,flags=FORCE_TCP);self.assertEqual(self.poll()[0],AGAIN);self.tcp_reply(SECOND)
        self.dns_begin('unreachable.example',server=0x0a000263);self.assertEqual(self.poll()[0],AGAIN);self.tick(402);self.assertEqual(self.poll()[0],AGAIN);self.assertEqual(self.poll()[0],AGAIN);self.tick(702);self.assertEqual(self.poll()[0],ARP_TIMEOUT)
    def test_nslookup_debug_and_ipconfig_cache_commands(self):
        a,head=self.app('www.google.de /debug','nslookup_app113');self.assertIn('DNS server: 10.0.2.3',head);self.assertEqual(a.status,t92.RUNNING)
        a.op=t92.STEP;self.assertEqual(self.L.nslookup_app113(C.byref(a)),0)
        self.assertEqual(self.frames[-1][12:14],b'\x08\x06');self.inject(old.arp(2,src=old.DNS));self.L.nslookup_app113(C.byref(a));f=self.frames[-1];sp,_,n=S.unpack_from('!HHH',f,34);q=f[42:34+n]
        self.assertEqual(self.inject(old.udp(positive(q),53,sp,src=old.DNS)),0);self.L.nslookup_app113(C.byref(a));t=self.output(a);self.assertEqual(a.status,t92.DONE)
        self.assertIn('IPv4 address: 203.0.113.9',t);self.assertIn('UDP queries/replies: 1/1',t);self.assertIn('UDP wire RX/dropped: 1/0',t)
        a,t=self.app('/displaydns','ipconfig_app92');self.assertIn('www.google.de',t);self.assertEqual(a.status,t92.RUNNING);a.op=t92.STEP;self.L.ipconfig_app92(C.byref(a));self.assertEqual(a.status,t92.DONE)
        a,t=self.app('/flushdns','ipconfig_app92');self.assertIn('DNS cache flushed',t)
        a,t=self.app('/displaydns','ipconfig_app92');self.assertIn('DNS cache is empty',t)
        a,t=self.app('/dns 8.8.8.8 1.1.1.1','ipconfig_app92');self.assertIn('Primary DNS: 8.8.8.8',t);self.assertIn('Secondary DNS: 1.1.1.1',t)
        a,t=self.app('/dns dhcp','ipconfig_app92');self.assertIn('Primary DNS: 10.0.2.3',t)
    def test_ping_by_hostname_uses_real_dns_then_icmp(self):
        a,head=self.app('-n 1 www.google.de');self.assertIn('Resolving host',head);self.assertEqual(a.status,t92.RUNNING)
        a.op=t92.STEP;self.assertEqual(self.L.ping_app92(C.byref(a)),0)
        self.assertEqual(self.frames[-1][12:14],b'\x08\x06');self.inject(old.arp(2,src=old.DNS));self.L.ping_app92(C.byref(a));f=self.frames[-1]
        sp,_,n=S.unpack_from('!HHH',f,34);q=f[42:34+n]
        self.assertEqual(self.inject(old.udp(positive(q),53,sp,src=old.DNS)),0)
        self.L.ping_app92(C.byref(a));text=self.output(a);self.assertIn('Pinging 203.0.113.9',text)
        f=self.frames[-1];self.assertEqual(f[23],1);self.assertEqual(S.unpack_from('!I',f,30)[0],ANSWER)
        self.tick(103);self.assertEqual(self.inject(old.Network30.reply_frame(self,f,ANSWER)),0)
        self.L.ping_app92(C.byref(a));text+=self.output(a);self.assertEqual(a.status,t92.DONE)
        self.assertIn('Reply from 203.0.113.9',text);self.assertIn('Sent = 1, Received = 1, Lost = 0',text)
    def test_ping_dns_nxdomain_does_not_send_icmp(self):
        a,head=self.app('-n 1 missing.example');self.assertEqual(a.status,t92.RUNNING)
        a.op=t92.STEP;self.L.ping_app92(C.byref(a));self.inject(old.arp(2,src=old.DNS));self.L.ping_app92(C.byref(a))
        f=self.frames[-1];sp,_,n=S.unpack_from('!HHH',f,34);q=f[42:34+n];before=len(self.frames)
        self.assertEqual(self.inject(old.udp(response(q,flags=0x8183),53,sp,src=old.DNS)),0)
        self.L.ping_app92(C.byref(a));self.assertEqual(a.status,t92.FAILED);self.assertIn('NXDOMAIN',self.output(a));self.assertEqual(len(self.frames),before)
    def test_ws_no_copyback_never_dns_success(self):
        self.L.set_mode(1);self.assertEqual(self.L.RedeDnsStart(b'www.google.de'),ERROR);self.assertEqual(self.poll()[0],ERROR)

if __name__=='__main__':unittest.main()
