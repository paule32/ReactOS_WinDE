"""Small MS-RDPBCGR server. TLS only, one 16-bit desktop, no redirected channels."""
import asyncio
from struct import pack, unpack_from

WIDTH, HEIGHT = 800, 600
CLIENT, SERVER, GLOBAL = 1001, 1002, 1003
SHARE = 0x10000 | SERVER
X224 = b'\x02\xf0\x80'


class ProtocolError(ValueError):
    pass


def check(ok, message="Malformed RDP packet"):
    if not ok:
        raise ProtocolError(message)


def le(*words):
    return pack('<' + 'H' * len(words), *words)


def word(data, pos=0):
    check(0 <= pos <= len(data)-2)
    return unpack_from('<H', data, pos)[0]


def per(n):
    check(0 <= n < 32768)
    return bytes([n]) if n < 128 else pack('>H', n | 32768)


def per_payload(data, pos):
    check(pos < len(data))
    n = data[pos]
    pos += 1
    if n & 128:
        check(pos < len(data))
        n = ((n & 127) << 8) | data[pos]
        pos += 1
    check(n == len(data) - pos, 'Invalid PER length')
    return data[pos:]


def ber(tag, body):
    n = len(body)
    length = bytes([n]) if n < 128 else bytes([0x81, n]) if n < 256 else pack('>BH', 0x82, n)
    return tag + length + body


def tlv(data, pos, tag):
    check(data.startswith(tag, pos), 'Expected MCS field')
    pos += len(tag)
    check(pos < len(data))
    n = data[pos]
    pos += 1
    if n & 128:
        size = n & 127
        check(1 <= size <= 3 and pos + size <= len(data))
        n = int.from_bytes(data[pos:pos+size], 'big')
        pos += size
    check(pos+n <= len(data))
    return data[pos:pos+n], pos+n


def channel_count(packet):
    body, end = tlv(packet, 0, b'\x7f\x65')
    check(end == len(packet))
    pos = 0
    for tag in (4, 4, 1, 48, 48, 48, 4):
        gcc, pos = tlv(body, pos, bytes([tag]))
    check(pos == len(body) and gcc.startswith(bytes.fromhex('000500147c0001')))
    key = gcc.find(b'Duca', 7, 32)
    check(key >= 7, 'Missing GCC conference')
    blocks = per_payload(gcc, key+4)
    seen = set()
    count = pos = 0
    while pos < len(blocks):
        tag, size = word(blocks, pos), word(blocks, pos+2)
        check(size >= 4 and pos+size <= len(blocks) and tag not in seen)
        seen.add(tag)
        if tag == 0xc003:
            check(size >= 8)
            count = unpack_from('<I', blocks, pos+4)[0]
            check(count <= 31 and size == 8+12*count, 'Invalid channel list')
        elif tag == 0xc001:
            check(size >= 132, 'Invalid client core data')
            if size >= 216:
                check(unpack_from('<I', blocks, pos+212)[0] == 1, 'TLS selection mismatch')
        pos += size
    check(0xc001 in seen)
    return count


def block(tag, payload):
    return le(tag, 4+len(payload)) + payload


def connect_response(requested, count):
    ids = list(range(GLOBAL+1, GLOBAL+1+count))
    net = le(GLOBAL, count, *ids) + bytes(2*(count % 2))
    blocks = (block(0x0c01, pack('<II', 0x80004, requested)) +
              block(0x0c03, net) + block(0x0c02, bytes(8)))
    # T.124 ConferenceCreateResponse, fixed connectPDU length per MS-RDPBCGR.
    gcc = bytes.fromhex('000500147c0001 2a14760a01010001c000') + b'McDn' + per(len(blocks)) + blocks
    params = (34, 3, 0, 1, 0, 1, 65528, 2)
    domain = b''.join(ber(b'\x02', x.to_bytes((x.bit_length()+8)//8, 'big')) for x in params)
    return ber(b'\x7f\x66', bytes.fromhex('0a0100020100') + ber(b'0', domain) + ber(b'\x04', gcc))


def tpkt(payload):
    return pack('>HH', 0x0300, 4+len(payload)) + payload


def indication(payload):
    return tpkt(X224 + pack('>BHHB', 0x68, SERVER-1001, GLOBAL, 0x70) + per(len(payload)) + payload)


def share(kind, payload):
    return indication(le(6+len(payload), 0x10 | kind, SERVER) + payload)


def data_pdu(kind, body):
    return share(7, pack('<IBBHBBH', SHARE, 0, 1, len(body)+18, kind, 0, 0) + body)


def demand():
    general = le(1, 3, 0x200, 0, 0, 4, 0, 0, 0) + b'\x01\x01'
    bitmap = le(16, 1, 1, 1, WIDTH, HEIGHT, 0, 1, 1, 0, 1, 0)
    # No drawing orders, no bitmap cache. Only slow-path bitmap updates.
    orders = bytes(20) + le(1, 20, 0, 1, 0, 0x22) + bytes(32) + le(0, 0) + bytes(16)
    inputs = le(0x29, 0) + bytes(80)  # scancode, fast-path input v1 and v2
    caps = [(1, general), (2, bitmap), (3, orders), (9, le(SERVER, 0)),
            (10, le(6, 0)),
            (8, le(1, 20, 20)), (13, inputs), (14, le(1, 0)), (20, bytes(4))]
    combined = le(len(caps), 0) + b''.join(block(k, v) for k, v in caps)
    name = b'RDP\0'
    return share(1, pack('<IHH', SHARE, len(name), len(combined)) + name + combined + bytes(4))


def bitmap_updates(pixels, box):
    """Top-down RGB565 rectangle -> bounded bottom-up, 4-pixel aligned strips."""
    x, y, right, bottom = box
    x &= ~3
    right = (right+3) & ~3
    check(0 <= x < right <= WIDTH and 0 <= y < bottom <= HEIGHT)
    stride = 2*(right-x)
    rows = 16000 // stride
    for top in range(y, bottom, rows):
        end = min(top+rows, bottom)
        data = b''.join(pixels[(i*WIDTH+x)*2:(i*WIDTH+right)*2] for i in range(end-1, top-1, -1))
        yield data_pdu(2, le(1, 1, x, top, right-1, end-1, right-x, end-top, 16, 0, len(data)) + data)


def fast_events(header, buf):
    n = (header >> 2) & 15
    if not n:
        check(buf)
        n, buf = buf[0], buf[1:]
    pos = 0
    events = []
    for _ in range(n):
        check(pos < len(buf))
        kind, flags = buf[pos] >> 5, buf[pos] & 31
        pos += 1
        if kind == 0:
            check(pos < len(buf))
            if not flags & 4:
                events.append(('key', buf[pos], bool(flags & 2), not flags & 1))
            pos += 1
        elif kind in (1, 2):
            check(pos+6 <= len(buf))
            if kind == 1:
                events.append(('pointer', *unpack_from('<HHH', buf, pos)))
            pos += 6
        elif kind == 4:
            pos += 2  # Unicode input not advertised
        else:
            check(kind == 3, 'Unexpected fast-path event')
    check(pos == len(buf))
    return events


def slow_events(buf):
    n = word(buf)
    check(len(buf) == 4+n*12)
    events = []
    for p in range(4, len(buf), 12):
        kind, flags, a, b = unpack_from('<HHHH', buf, p+4)
        if kind == 4 and not flags & 0x200:
            events.append(('key', a, bool(flags & 256), not flags & 0x8000))
        elif kind == 0x8001:
            events.append(('pointer', flags, a, b))
    return events


class RDP:
    def __init__(self, reader, writer):
        self.read = reader.readexactly
        self.writer = writer
        self.suppressed = False

    async def frame(self, fast=False):
        a, b = await self.read(2)
        if a == 3 and b == 0:
            n = int.from_bytes(await self.read(2), 'big')
            check(7 <= n <= 65535)
            return await self.read(n-4)
        check(fast and not a & 0xc3, 'Expected TPKT')
        n, head = b, 2
        if b & 128:
            n, head = (b & 127)*256 + (await self.read(1))[0], 3
        check(n > head)
        return fast_events(a, await self.read(n-head))

    async def mcs(self, fast=False):
        buf = await self.frame(fast)
        if isinstance(buf, list):
            return buf
        check(buf.startswith(X224))
        if buf[3:4] == b'\x21':
            raise EOFError
        return buf[3:]

    async def receive(self, fast=False):
        while True:
            buf = await self.mcs(fast)
            if isinstance(buf, list):
                return buf
            check(len(buf) >= 7 and buf[0] == 0x64 and buf[1:3] == bytes(2), 'Expected SendDataRequest')
            channel = int.from_bytes(buf[3:5], 'big')
            payload = per_payload(buf, 6)
            if channel == GLOBAL:
                return payload
            check(GLOBAL < channel <= GLOBAL+self.channels, 'Unknown MCS channel')
            # No device, clipboard, audio or dynamic virtual channel processing.

    async def negotiate(self, context):
        req = await self.frame()
        check(len(req) >= 7 and req[0] == len(req)-1 and req[1] == 0xe0, 'Expected X.224 request')
        extra = req[7:]
        if extra.startswith(b'Cookie:') or b'\r\n' in extra[:len(extra)-8]:
            extra = extra.partition(b'\r\n')[2]
        check(not extra or (len(extra) in (8, 44) and extra[0] == 1 and word(extra, 2) == 8))
        requested = unpack_from('<I', extra, 4)[0] if extra else 0
        # SSL_REQUIRED_BY_SERVER on a legacy request. No Standard RDP fallback.
        response = b'\x0e\xd0' + req[4:6] + b'\x12\x34\x00'
        response += pack('<BBHI', 2 if requested & 1 else 3, 0, 8, 1)
        self.writer.write(tpkt(response))
        await self.writer.drain()
        check(requested & 1, 'Client does not offer TLS')
        await self.writer.start_tls(context, ssl_handshake_timeout=10)
        self.channels = channel_count(await self.mcs())
        self.writer.write(tpkt(X224 + connect_response(requested, self.channels)))
        check((await self.mcs()).startswith(b'\x04'), 'Expected ErectDomain')
        check(await self.mcs() == b'\x28', 'Expected AttachUser')
        self.writer.write(tpkt(X224 + b'\x2e\x00\x00\x00'))
        pending = {CLIENT, GLOBAL, *range(GLOBAL+1, GLOBAL+1+self.channels)}
        while pending:
            join = await self.mcs()
            check(len(join) == 5 and join[:3] == b'\x38\0\0', 'Expected ChannelJoin')
            cid = int.from_bytes(join[3:], 'big')
            check(cid in pending, 'Invalid channel join')
            pending.remove(cid)
            self.writer.write(tpkt(X224 + b'\x3e\0' + join[1:] + join[3:]))
        # Discard Client Info immediately. Windows credentials are never used.
        check(word(await self.receive()) & 0x40, 'Expected Client Info')
        valid = le(0x80, 0) + pack('<BBHIIHH', 0xff, 3, 16, 7, 2, 4, 0)
        self.writer.write(indication(valid) + demand())
        confirm = await self.receive()
        check(len(confirm) >= 16 and word(confirm, 2) & 15 == 3 and
              unpack_from('<I', confirm, 6)[0] == SHARE, 'Expected Confirm Active')
        self.writer.write(data_pdu(31, le(1, CLIENT)) + data_pdu(20, le(4, 0, 0, 0)))
        await self.writer.drain()

    async def incoming(self):
        granted = active = False
        while True:
            data = await self.receive(True)
            if isinstance(data, list):
                if active:
                    yield data
                continue
            while data:
                n = word(data)
                check(18 <= n <= len(data) and word(data, 2) & 15 == 7)
                check(not data[15] & 0x20, 'Compression unsupported')
                kind, body, data = data[14], data[18:n], data[n:]
                if kind == 20 and word(body) == 1:
                    self.writer.write(data_pdu(20, pack('<HHI', 2, CLIENT, SERVER)))
                    granted = True
                elif kind == 39 and word(body, 4) & 2:
                    check(granted, 'Missing control request')
                    self.writer.write(data_pdu(40, le(0, 0, 3, 4)))
                    active = True
                    yield 'refresh'
                elif kind == 28 and active:
                    yield slow_events(body)
                elif kind == 33 and active:
                    yield 'refresh'
                elif kind == 35 and active:
                    check(len(body) >= 4)
                    self.suppressed = not body[0]
                    if not self.suppressed:
                        yield 'refresh'
                elif kind == 36:
                    self.writer.write(data_pdu(37, b''))
                await self.writer.drain()
