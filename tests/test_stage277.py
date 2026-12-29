"""Loopback integration tests using separate RDP and reverse-RFB peers. No guest required."""
import _repo  # Set up project imports for direct test execution.
import asyncio
import contextlib
import hashlib
import io
from pathlib import Path
import ssl
from struct import pack, unpack, unpack_from
import tempfile
import unittest

from tools.remote277 import settings, qemu_command, profile
from tools.rdp277.service import Desktop, tls_context
from tools.rdp277.protocol import fast_events, slow_events, ProtocolError, channel_count


def wrap(payload):
    return pack('>HH', 768, len(payload)+4) + payload


def mcs(payload):
    return wrap(b'\x02\xf0\x80' + payload)


def send_channel(data):
    return mcs(bytes.fromhex('64000003eb70') + pack('>H', len(data) | 32768) + data)


def command(kind, data):
    return send_channel(pack('<HHHIBBHBBH', 18+len(data), 23, 1001, 0x103ea,
                             0, 1, 18+len(data), kind, 0, 0) + data)


def initial():
    # MS-RDPBCGR 4.1.3 structure, 16 bpp TLS, three static channel requests.
    core = bytearray(216)
    core[:12] = pack('<HHIHH', 0xc001, 216, 0x80004, 800, 600)
    core[212] = 1
    channels = pack('<HHI', 0xc003, 44, 3) + b''.join(
        pack('<8sI', name, 0x80000000) for name in (b'rdpdr', b'rdpsnd', b'cliprdr'))
    blocks = core + bytes.fromhex('02c00c000000000000000000') + channels + bytes.fromhex('04c00c00 0d000000 00000000')
    header = bytes.fromhex('7f65 820194 040101 040101 0101ff '
                           '3019 0201220201020201000201010201000201010202ffff020102 '
                           '3019 02010102010102010102010102010002010102020420020102 '
                           '301c 0202ffff0202fc170202ffff0201010201000201010202ffff020102 '
                           '04820133 000500147c0001812a000800100001c00044756361811c')
    return header + blocks


async def read_packet(reader):
    version, n = unpack('>HH', await reader.readexactly(4))
    assert version == 768 and n > 6
    return await reader.readexactly(n-4)


async def server_data(reader):
    p = await read_packet(reader)
    assert p[:9] == bytes.fromhex('02f08068000103eb70')
    size = 1 if p[9] < 128 else 2
    assert (int.from_bytes(p[9:9+size], 'big') & 32767) == len(p)-9-size
    return p[9+size:]


async def join(reader, writer, fingerprint, graphics=None):
    extra = b'Cookie: mstshash=Test\r\n' + bytes.fromhex('010008000b000000')
    hello = wrap(bytes([6+len(extra), 0xe0]) + bytes(5) + extra)
    writer.write(hello[:3])
    await writer.drain()
    writer.write(hello[3:])
    assert (await read_packet(reader))[-8:] == bytes.fromhex('0200080001000000')
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    context.check_hostname = False
    context.verify_mode = ssl.CERT_NONE  # pin the ephemeral test certificate below
    await writer.start_tls(context, server_hostname='localhost')
    peer = writer.get_extra_info('ssl_object')
    assert hashlib.sha256(peer.getpeercert(binary_form=True)).hexdigest().upper() == fingerprint
    writer.write(mcs(initial()))
    response = await read_packet(reader)
    assert response.startswith(bytes.fromhex('02f0807f66'))
    assert b'McDn' in response and bytes.fromhex('030c1000eb030300ec03ed03ee030000') in response
    writer.write(mcs(bytes.fromhex('0401000100')) + mcs(b'\x28'))
    assert await read_packet(reader) == bytes.fromhex('02f0802e000000')
    for ch in [1001, 1003, 1004, 1005, 1006]:
        writer.write(mcs(pack('>BHH', 56, 0, ch)))
        assert await read_packet(reader) == bytes.fromhex('02f0803e000000') + pack('>HH', ch, ch)
    writer.write(send_channel(b'\x40' + bytes(31)))
    assert (await server_data(reader))[:5] == bytes.fromhex('80000000ff')
    demand = await server_data(reader)
    n, kind, src, share, desc, length = unpack_from('<HHHIHH', demand)
    assert (n, kind, src, share) == (len(demand), 17, 1002, 0x103ea)
    assert 18 + desc + length == n
    offset = 14+desc
    count, = unpack_from('<H', demand, offset)
    offset += 4
    caps = {}
    for _ in range(count):
        tag, size = unpack_from('<HH', demand, offset)
        caps[tag] = demand[offset:offset+size]
        offset += size
    assert offset == n-4
    assert unpack_from('<HH', caps[2], 12) == (800, 600)
    assert [len(caps[i]) for i in [1, 2, 3, 8, 13]] == [24, 28, 88, 10, 88]
    if graphics is not None:
        graphics(caps)
    else:
        # The basic test reader implements only bitmap updates.
        order = bytearray(caps[3])
        order[36:68] = bytes(32)
        caps[3] = bytes(order)
    combined = pack('<HH',len(caps),0) + b''.join(caps.values())
    reply = pack('<HHHIHHH',16+desc+len(combined),19,1001,share,src,desc,len(combined))
    reply += demand[14:14+desc] + combined
    writer.write(send_channel(reply) + command(31, pack('<HH', 1, src)) +
                 command(20, pack('<HHI', 4, 0, 0)) + command(20, pack('<HHI', 1, 0, 0)) +
                 command(39, pack('<HHHH', 0, 0, 3, 50)))
    for expected in [31, 20, 20, 40]:
        assert (await server_data(reader))[14] == expected


async def display(reader, first_pixel):
    y = 0
    while y < 600:
        data = await server_data(reader)
        if data[14] == 27:
            continue
        assert data[14] == 2 and len(data) <= 16384
        update, count, left, top, right, bottom, w, h, depth, flags, size = unpack_from('<11H', data, 18)
        assert (update, count, left, right, w, depth, flags) == (1, 1, 0, 799, 800, 16, 0)
        assert top == y and bottom == top+h-1 and len(data)-40 == size == 1600*h
        if not y:
            assert data[-1600:-1598] == first_pixel
        y += h
    assert y == 600


def enter_pin(writer, digits):
    keys = [2+(int(ch)-1)%10 for ch in digits] + [28]
    writer.write(bytes([0x24, 20]) + b''.join(bytes([0, k]) for k in keys))


async def vm_handshake(reader, writer, index):
    read = reader.readexactly
    writer.write(b'RFB 003.008\n')
    assert await read(12) == b'RFB 003.008\n'
    writer.write(b'\1\1')
    assert await read(1) == b'\1'
    writer.write(bytes(4))
    assert await read(1) == b'\1'
    writer.write(pack('>HH16xI', 800, 600, 4)+b'Test')
    assert (await read(20))[4:8] == bytes([16,16,0,1])
    assert unpack('>BxH4i', await read(20)) == (2,4,0,-223,-257,-258)
    assert (await read(10))[:2] == b'\x03\x00'
    writer.write(pack('>BBH', 0,0,3) + pack('>HHHHi', 0,0,800,600,-258) +
                 pack('>HHHHi', 1,0,800,600,-257) + pack('>HHHHi', 0,0,2,2,0) +
                 pack('<4H', index,2,3,4))
    assert (await read(10))[:2] == b'\x03\x01'


class TestProtocol(unittest.TestCase):
    def test_defensive_limits(self):
        for args in (['--desktops','0'], ['--desktops','17'], ['--desktops','3','--rdp-port','15498'],
                     ['--desktops','16','--vm-port','65521']):
            with self.assertRaises(SystemExit), contextlib.redirect_stderr(io.StringIO()):
                settings(args)
        with self.assertRaises(ProtocolError):
            fast_events(4, b'\x20')
        with self.assertRaises(ProtocolError):
            slow_events(b'\x04\x00')
        for length in (0,1,7,48,100,402,404):
            with self.assertRaises(ProtocolError):
                channel_count(initial()[:length])

    def test_launch(self):
        a = settings(['--desktops','16'])
        a.disk = Path('guest.img')
        cmd = qemu_command(a,16)
        self.assertIn('127.0.0.1:15515,reverse=on',cmd)
        self.assertIn('snapshot=on',cmd[-1])
        self.assertIn('127.0.0.1:13404',profile(a.rdp_port+15).decode('utf-16'))
        with tempfile.TemporaryDirectory() as work:
            a.disk, a.disk_dir = None, Path(work)
            self.assertIn('DE01.img',qemu_command(a,1)[-1])
            self.assertNotIn('snapshot=on',qemu_command(a,1)[-1])


class TestFleet(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.ctx, self.fingerprint = await asyncio.to_thread(tls_context)
        self.writers = []
        self.servers = []
        self.logs = []

    async def asyncTearDown(self):
        for server in self.servers:
            server.close()
        for w in self.writers:
            w.close()
        await asyncio.gather(*(w.wait_closed() for w in self.writers),return_exceptions=True)
        await asyncio.gather(*(s.wait_closed() for s in self.servers))
        await asyncio.sleep(.05)

    async def connect(self, callback):
        s = await asyncio.start_server(callback, '127.0.0.1', 0)
        self.servers.append(s)
        return await self.open(s)

    async def open(self, s):
        r,w = await asyncio.open_connection(*s.sockets[0].getsockname())
        self.writers.append(w)
        return r,w

    async def slot(self, i):
        d = Desktop(i,self.ctx,self.logs.append)
        vr,vw = await self.connect(d.accept_vm)
        await vm_handshake(vr,vw,i)
        await d.ready.wait()
        return d,vr,vw

    async def test_isolation(self):
        async with asyncio.timeout(45):
            slots = await asyncio.gather(*(self.slot(i+1) for i in range(16)))
            peers = await asyncio.gather(*(self.connect(d.accept_client) for d,_,_ in slots))
            await asyncio.gather(*(join(r,w,self.fingerprint) for r,w in peers))
            await asyncio.gather(*(display(r,b'\xc3\x10') for r,_ in peers))
            for (d,vr,vw),(_,w) in zip(slots,peers):
                enter_pin(w,d.pin)
            await asyncio.gather(*(display(r,pack('<H',i+1)) for i,(r,w) in enumerate(peers)))
            self.assertTrue(all(d.busy and d.pin is None for d,_,_ in slots))
            for i,(_,w) in enumerate(peers):
                w.write(bytes([4,4,0,30+i]))
                w.write(command(28,pack('<HHIHHHH',1,0,0,0x8001,0x9000,123+i,77)))
            for i,(d,vr,vw) in enumerate(slots):
                self.assertEqual(await vr.readexactly(12),pack('>BBHII',255,0,1,0,30+i))
                self.assertEqual(await vr.readexactly(6),pack('>BBHH',5,1,123+i,77))
                vw.write(pack('>BBHHHHHi',0,0,1,13,16,1,2,0)+pack('<2H',i+100,i+200))
            for i,(r,w) in enumerate(peers):
                update = await server_data(r)
                self.assertEqual(unpack_from('<4H',update,22),(12,16,15,17))
                self.assertEqual(unpack_from('<H',update,42)[0],i+200)
                self.assertEqual(unpack_from('<H',update,50)[0],i+100)
            for d,vr,vw in slots:
                self.assertEqual((await vr.readexactly(10))[:2],b'\x03\x01')
            for _,w in peers:
                w.close()
            for i,(d,vr,vw) in enumerate(slots):
                self.assertEqual(await vr.readexactly(12),pack('>BBHII',255,0,0,0,30+i))
                self.assertEqual(await vr.readexactly(6),pack('>BBHH',5,0,123+i,77))
                self.assertIsNotNone(d.pin)

    async def test_relative_mouse_and_reconnect(self):
        async with asyncio.timeout(15):
            d,vr,vw = await self.slot(8)
            # PS/2 is the normal pointing device for the Stage 30 GUI.
            vw.write(pack('>BBHHHHHi',0,0,1,0,0,800,600,-257))
            self.assertEqual((await vr.readexactly(10))[:2],b'\x03\x01')
            r,w = await self.connect(d.accept_client)
            endpoint = self.servers[-1]
            await join(r,w,self.fingerprint)
            await display(r,b'\xc3\x10')
            previous = d.pin
            enter_pin(w,previous)
            await display(r,pack('<H',8))
            w.write(pack('<BBBHHH',4,9,32,0x0800,50,45))
            for _ in range(8):
                self.assertEqual(await vr.readexactly(6),pack('>BBHH',5,0,32647,32647))
            self.assertEqual(await vr.readexactly(6),pack('>BBHH',5,0,32817,32812))
            w.write(pack('<BBBHHH',4,9,32,0x0388,50,45))
            for mask in (16,0):
                self.assertEqual(await vr.readexactly(6),pack('>BBHH',5,mask,32767,32767))
            w.write(bytes([4,4,2,0x4d]))
            self.assertEqual(await vr.readexactly(12),pack('>BBHII',255,0,1,0,0xcd))
            w.close()
            while d.busy:
                await asyncio.sleep(.01)
            self.assertEqual(await vr.readexactly(12),pack('>BBHII',255,0,0,0,0xcd))
            self.assertIsNotNone(d.pin)
            r,w = await self.open(endpoint)
            await join(r,w,self.fingerprint)
            await display(r,b'\xc3\x10')
            enter_pin(w,d.pin)
            await display(r,pack('<H',8))
            w.write(command(35,bytes(4))+command(35,b'\x01'+bytes(11)))
            await display(r,pack('<H',8))
            vw.close()
            self.assertEqual(await r.read(),b'')
            self.assertIsNone(d.console)
            self.assertIsNone(d.pin)

    async def test_access(self):
        async with asyncio.timeout(15):
            d,vr,vw = await self.slot(1)
            r,w = await self.connect(d.accept_client)
            w.write(wrap(bytes.fromhex('06e00000000000')))
            self.assertEqual((await read_packet(r))[-8:],bytes.fromhex('0300080001000000'))
            await r.read()
            while d.busy:
                await asyncio.sleep(.01)
            r,w = await self.open(self.servers[-1])
            await join(r,w,self.fingerprint)
            await display(r,b'\xc3\x10')
            other,_ = await self.open(self.servers[-1])
            self.assertEqual(await other.read(1),b'')
            wrong = f'{(int(d.pin)+1)%100000000:08d}'
            for _ in range(3):
                enter_pin(w,wrong)
            await r.read()
            self.assertGreater(d.retry_after,asyncio.get_running_loop().time())
            self.assertFalse(d.console.watching)
            self.assertFalse(d.console.keys)


if __name__ == '__main__':
    unittest.main()
