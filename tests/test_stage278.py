"""Integration with the native worker or one running guest. No QEMU in the host test."""
import _repo  # Set up project imports for direct test execution.
import asyncio
import hashlib
import os
from pathlib import Path
import signal
import struct
import subprocess
import sys
import tempfile
import unittest
from test_stage277 import command, join, server_data, wrap
from tools.build_rdp278 import config, extract

ROOT = Path(__file__).resolve().parents[1]


def rle(data, limit, height=8):
    pixels = bytearray()
    i = 0
    while i < len(data):
        tag = data[i]
        i += 1
        if tag >= 240:
            op = tag & 15
            count, = struct.unpack_from('<H', data, i)
            i += 2
        else:
            op, count = divmod(tag, 32)
            if not count:
                count = data[i]+32
                i += 1
        assert op in (0, 3, 4) and count and len(pixels)+2*count <= limit
        if op == 0:
            stride = limit//height
            assert len(pixels) >= stride
            while count:
                chunk = min(count, stride//2)
                start = len(pixels)-stride
                pixels.extend(pixels[start:start+2*chunk])
                count -= chunk
            continue
        size = 2 if op == 3 else 2*count
        pixels.extend(data[i:i+size]*(count if op == 3 else 1))
        i += size
    assert len(pixels) == limit and i == len(data)
    return bytes(pixels)


async def frame(reader):
    rows = {}
    while len(rows) < 75:
        data = await server_data(reader)
        assert data[14] == 2
        kind,n,x,y,r,b,w,h,bits,flags,size = struct.unpack_from('<11H',data,18)
        assert (kind,n,h,bits,r,b) == (1,1,8,16,x+w-1,y+7)
        assert flags in (0x401,0) and size == len(data)-40 and y%8 == 0 and b<600 and r<800
        pixels = rle(data[40:],16*w) if flags else data[40:]
        assert len(pixels) == w*16
        if w == 800:
            rows[y] = pixels
    return b''.join(rows[y] for y in sorted(rows))


def keys(code):
    scans = [11 if ch=='0' else int(ch)+1 for ch in code]+[28]
    return bytes([0,3+2*len(scans),len(scans)])+b''.join(bytes([0,k]) for k in scans)


def click(x,y):
    return b''.join(struct.pack('<BBBHHH',4,9,32,flags,x,y) for flags in (0x9000,0x1000))


async def exercise(port,access,guest=False,forms=False):
    lines = access.read_text().splitlines()
    pin = lines[0].split()[-1]
    codes = [line.split()[-1] for line in lines[1:]]
    assert len(set(codes)) == len(codes) == 16
    clients = [None]*16
    async def open_peer(i):
        reader,writer = await asyncio.open_connection('127.0.0.1',port)
        clients[i] = (reader,writer)
        await join(reader,writer,pin)
        await frame(reader)
        writer.write(keys(codes[i]))
        desktop = await frame(reader)
        assert desktop.count(b'\xff\xff')>10000
        if guest:
            print('Logged in',i+1,flush=True)
        return desktop
    try:
        # Keep every session alive and exercise all of them after the last login.
        desktops = []
        for j in range(0,16,4):
            desktops.extend(await asyncio.gather(*(open_peer(i) for i in range(j,j+4))))
        assert len(set(desktops)) == 16
        assert len({d[:568*1600] for d in desktops}) == 1
        if forms:
            # First-run DBIDE sample, RGB565 in bottom-up stripes as decoded
            # from FreeRDP's 800x600 reference image, no task bar or user ID.
            for _,writer in clients:
                writer.write(click(606,428)+command(33,struct.pack('<B3x4H',1,0,0,799,599)))
            screens = await asyncio.gather(*(frame(r) for r,_ in clients))
            for i,data in enumerate(screens,1):
                digest = hashlib.sha256(data[96*1600:320*1600]).hexdigest()
                assert digest == "103f392835043769d56a62711db086664611c2b1f5c315e83761c580af44176f", i
            print('OK: 16 separate DBRUN example forms',flush=True)
            return
        for i,(_,writer) in enumerate(clients):
            if i%2 == 0:
                writer.write(click(280,581))
        for _,writer in clients:
            writer.write(command(33,struct.pack('<B3x4H',1,0,0,799,599)))
        frames = await asyncio.gather(*(frame(r) for r,_ in clients))
        for i,(before,after) in enumerate(zip(desktops,frames)):
            assert (after == before) == (i%2 == 1), i
            for row in range(576,592):
                name = slice(row*1600+890,row*1600+1300)
                assert after[name] == before[name]
        assert len(set(frames)) == 16
        if guest:
            # When full, decline an extra X.224 connection without evicting anyone.
            r,w = await asyncio.open_connection('127.0.0.1',port)
            w.write(wrap(bytes.fromhex('0ee000000000000100080001000000')))
            try:
                assert not await asyncio.wait_for(r.read(1),10)
            except ConnectionResetError:
                pass
            finally:
                w.close()
            print('OK: 16 active users, 8 calculators, 8 unchanged sessions, limit enforced',flush=True)
            async def refuse(payload):
                r,w = await asyncio.open_connection('127.0.0.1',port)
                try:
                    await join(r,w,pin)
                    await frame(r)
                    w.write(payload)
                    try:
                        # Some versions send the redrawn password field before FIN.
                        assert len(await asyncio.wait_for(r.read(),12)) < 16384
                    except ConnectionResetError:
                        pass
                finally:
                    w.close()
            clients[0][1].write(click(710,583))
            await asyncio.wait_for(clients[0][0].read(),12)
            clients[0][1].close()
            await refuse(keys(codes[1]))  # user 02 is already working
            await refuse(keys('0'*18)*3)
            assert await open_peer(0) == desktops[0]
            print('OK: logoff, duplicate, invalid codes and slot reuse',flush=True)
    finally:
        # The guest closes its TCP handle without a TLS close_notify.
        # Release all transports before asyncio closes this test loop.
        for pair in clients:
            if pair: pair[1].transport.abort()
        await asyncio.sleep(.02)


class Native278(unittest.TestCase):
    def test_native_sessions(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            for n in (0,17):
                with self.assertRaises(ValueError):
                    config(out,n)
            config(out,16)
            bear = extract(out)
            cc = ['gcc','-O1','-no-pie']
            ide = out/'ide.o'
            subprocess.run([*cc,'-DAPP160_ROLE=17','-Dmain=main_user278','-c',
                            'src/tests/mdi240_host.c','-o',ide],cwd=ROOT,check=True)
            subprocess.run([*cc,'-DRDP278_TEST','-I'+tmp,'-I'+str(bear/'inc'),'-I'+str(bear/'src'),
                            'src/tests/rdp278_host.c',ide,'src/common/sha25675.c',
                            'src/userland/rdp278/server.c',*sorted((bear/'src').rglob('*.c')),
                            '-o',out/'host'],cwd=ROOT,check=True)
            with subprocess.Popen([out/'host'],stdout=subprocess.PIPE,start_new_session=True,
                                  cwd=ROOT/'examples/designer275') as host:
                try:
                    port = int(host.stdout.readline())
                    asyncio.run(asyncio.wait_for(exercise(port,out/'access278.txt'),60))
                finally:
                    os.killpg(host.pid,signal.SIGTERM)


if __name__ == '__main__':
    if len(sys.argv)==3 and sys.argv[1] in ('--guest','--forms'):
        asyncio.run(asyncio.wait_for(exercise(13389,Path(sys.argv[2]),True,sys.argv[1]=='--forms'),300))
    else:
        unittest.main()
