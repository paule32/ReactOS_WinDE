"""Private reverse RFB 3.8 connection from the ReactOS DE QEMU console."""
import asyncio
from struct import pack, unpack
from .protocol import WIDTH, HEIGHT, check

SCREEN = (0, 0, WIDTH, HEIGHT)
RAW, RESIZE, POINTER, SCANCODE = 0, -223, -257, -258
RFB = b'RFB 003.008\n'


class Console:
    def __init__(self, reader, writer):
        self.read = reader.readexactly
        self.writer = writer
        self.pixels = bytearray(WIDTH*HEIGHT*2)
        self.changed = asyncio.Event()
        self.closed = asyncio.Event()
        self.dirty = None
        self.extended = False
        self.absolute = False
        self.position = None
        self.buttons = 0
        self.keys = set()
        self.watching = False

    def resize(self, w, h):
        check(0 < w <= 2048 and 0 < h <= 1536, 'Unsupported console resolution')
        self.w, self.h = w, h
        self.ox, self.oy = (WIDTH-w)//2, (HEIGHT-h)//2
        self.pixels[:] = bytes(len(self.pixels))
        self.position = None
        self.damage(*SCREEN)

    def damage(self, x, y, right, bottom):
        if self.dirty:
            a, b, c, d = self.dirty
            x, y = min(x, a), min(y, b)
            right, bottom = max(right, c), max(bottom, d)
        self.dirty = (x, y, right, bottom)
        self.changed.set()

    async def hello(self):
        check(await self.read(12) == RFB, 'Expected QEMU RFB 3.8')
        self.writer.write(RFB)
        n = (await self.read(1))[0]
        check(1 in await self.read(n), 'Expected reverse loopback RFB')
        self.writer.write(b'\x01')
        check(await self.read(4) == bytes(4), 'RFB handshake failed')
        self.writer.write(b'\x01')
        w, h, size = unpack('>HH16xI', await self.read(24))
        check(size <= 4096)
        await self.read(size)
        self.resize(w, h)
        self.writer.write(pack('>4xBBBBHHHBBB3x', 16, 16, 0, 1, 31, 63, 31, 11, 5, 0))
        self.writer.write(pack('>BxH4i', 2, 4, RAW, RESIZE, POINTER, SCANCODE))
        self.request(False)
        await self.writer.drain()

    def request(self, incremental):
        self.writer.write(pack('>BBHHHH', 3, incremental, 0, 0, self.w, self.h))

    def paint(self, x, y, w, h, data):
        dx, dy = x+self.ox, y+self.oy
        left, top = max(0, dx), max(0, dy)
        right, bottom = min(WIDTH, dx+w), min(HEIGHT, dy+h)
        if right <= left or bottom <= top:
            return
        size = 2*(right-left)
        if size == 2*WIDTH == 2*w:
            start = (top-dy)*size
            self.pixels[top*size:bottom*size] = data[start:start+(bottom-top)*size]
        else:
            for i in range(top, bottom):
                start, dest = 2*((i-dy)*w+left-dx), 2*(i*WIDTH+left)
                self.pixels[dest:dest+size] = data[start:start+size]
        self.damage(left, top, right, bottom)

    async def run(self):
        try:
            while True:
                kind = (await self.read(1))[0]
                if kind == 2:  # bell
                    continue
                if kind == 3:  # ignore clipboard, never forward
                    size, = unpack('>3xI', await self.read(7))
                    check(size <= 1048576)
                    await self.read(size)
                    continue
                check(kind == 0, 'Unknown RFB server message')
                count, = unpack('>xH', await self.read(3))
                check(count <= 8192)
                refresh = False
                for i in range(count):
                    x, y, w, h, enc = unpack('>HHHHi', await self.read(12))
                    if enc == RESIZE:
                        self.resize(w, h)
                        refresh = True
                    elif enc == POINTER:
                        self.absolute = bool(x)
                        self.position = None
                    elif enc == SCANCODE:
                        self.extended = True
                    else:
                        check(enc == RAW and x+w <= self.w and y+h <= self.h, 'Invalid RFB rectangle')
                        self.paint(x, y, w, h, await self.read(2*w*h))
                    if i % 64 == 63:
                        await asyncio.sleep(0)
                await asyncio.sleep(0.035 if self.watching else 0.4)
                self.request(not refresh)
                await self.writer.drain()
        finally:
            self.closed.set()

    def key(self, code, extended, down):
        if not (0 < code < 128 and self.extended):
            return
        number = code | (128 if extended else 0)
        if down:
            self.keys.add(number)
        elif number in self.keys:
            self.keys.remove(number)
        else:
            return
        # QEMU extended key events carry the original set-1 physical key.
        self.writer.write(pack('>BBHII', 255, 0, down, 0, number))

    def move(self, buttons, x, y):
        self.writer.write(pack('>BBHH', 5, buttons, x, y))

    def pointer(self, flags, x, y):
        x = max(0, min(self.w-1, x-self.ox))
        y = max(0, min(self.h-1, y-self.oy))
        if self.absolute:
            px, py = x, y
        else:
            # The DE PS/2 driver uses pixel deltas. First push to the top left
            # to establish an origin, then keep jumps within one mouse packet.
            if self.position is None:
                for _ in range(8):
                    self.move(0, 0x7fff-120, 0x7fff-120)
            oldx, oldy = self.position or (0, 0)
            dx, dy = x-oldx, y-oldy
            while dx or dy:
                sx, sy = max(-120, min(120, dx)), max(-120, min(120, dy))
                self.move(self.buttons, 0x7fff+sx, 0x7fff+sy)
                dx, dy = dx-sx, dy-sy
            px = py = 0x7fff
        self.position = (x, y)
        if flags & 0x200:
            rotation = (flags & 0xff) - (256 if flags & 0x100 else 0)
            for _ in range(max(1, round(abs(rotation)/120))):
                self.move(self.buttons | (8 if rotation > 0 else 16), px, py)
                self.move(self.buttons, px, py)
            return
        for bit, mask in ((0x1000, 1), (0x2000, 4), (0x4000, 2)):
            if flags & bit:
                self.buttons = self.buttons | mask if flags & 0x8000 else self.buttons & ~mask
        if self.absolute or flags & 0x7000:
            self.move(self.buttons, px, py)

    def release(self):
        for number in tuple(self.keys):
            self.key(number & 127, bool(number & 128), False)
        if self.buttons:
            x, y = self.position if self.absolute and self.position else (0x7fff, 0x7fff)
            self.move(0, x, y)
        self.buttons = 0
        self.position = None
