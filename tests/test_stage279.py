"""Local tray + TLS integration test on a disposable QEMU snapshot.

Build with --rdp 16, then run python tests/test_stage279.py dbase-dos.img
from the project root. Use --disabled when testing a build without --rdp.
Extra QEMU firmware paths via repeated --firmware.
"""
import _repo  # Set up project imports for direct test execution.
import argparse
import asyncio
from pathlib import Path
import struct
import subprocess
import tempfile
from PIL import Image
from test_stage278 import command, exercise, frame, join, keys, wrap


async def run(vm, work, args):
    log = work/'guest.log'
    if not args.disabled:
        access = args.access.read_text().splitlines()
        assert len(access) == 17, 'Build with --rdp 16'

    async def send(command, delay=.09):
        vm.stdin.write((command+'\n').encode())
        vm.stdin.flush()
        await asyncio.sleep(delay)

    async def wait_for(marker, count=1):
        for _ in range(600):
            if vm.poll() is not None:
                raise RuntimeError('QEMU stopped')
            if log.exists() and log.read_bytes().count(marker.encode()) >= count:
                return
            await asyncio.sleep(.1)
        raise TimeoutError(marker)

    async def move(x,y):
        # Relative PS/2 input. Re-synchronise in the lower right corner.
        for _ in range(10):
            await send('mouse_move 98 75',.035)
        dx,dy = x-799,y-599
        while dx or dy:
            a,b = max(-100,dx),max(-100,dy)
            await send(f'mouse_move {a} {b}',.05)
            dx,dy = dx-a,dy-b

    async def click(x,y,button=1):
        await move(x,y)
        await send(f'mouse_button {button}')
        await send('mouse_button 0',.18)

    async def screenshot(name):
        await move(458,504)
        await send('screendump '+name+'.ppm',.3)
        with Image.open(work/(name+'.ppm')) as im:
            assert im.size == (800,600)
            if args.shots:
                args.shots.mkdir(exist_ok=True,parents=True)
                im.save(args.shots/(name+'.png'))
            return im.copy()

    async def rejected():
        r,w = await asyncio.open_connection('127.0.0.1',args.port)
        try:
            w.write(wrap(bytes.fromhex('0ee000000000000100080001000000')))
            assert not await asyncio.wait_for(r.read(1),10)
        except ConnectionResetError:
            pass
        finally:
            w.close()

    await asyncio.sleep(args.boot_delay)
    await send('sendkey down',.25)
    await send('sendkey ret')
    await wait_for('SHELL DESKTOP OK')
    await wait_for('RDP280 TRAY PIXEL OK')
    if args.disabled:
        desktop = await screenshot('desktop')
        for button in (1,2):
            await click(711,583,button)
            panel = await screenshot('disabled')
            assert panel.getpixel((537,378))[0] > 220
            assert panel.getpixel((537,378))[1] < 30
            if button==1:
                await click(728,535)
            else:
                await send('sendkey esc',.25)
            closed = await screenshot('closed')
            assert closed.crop((522,334,794,563)).tobytes() == desktop.crop((522,334,794,563)).tobytes()
            for im in (desktop,panel,closed):
                assert im.getpixel((707,584))[0]>220 and im.getpixel((707,584))[1]<30
                assert min(im.getpixel((708,582)))>230
        assert b'RDP278 LISTEN' not in log.read_bytes()
        print('OK: disabled icon, no listener, both clicks, OK and Escape')
        return
    await wait_for('RDP278 LISTEN 3389')
    await asyncio.sleep(.2)
    visible = await screenshot('desktop')
    assert visible.getpixel((707,584))[1] > 170
    assert b'RDP280 TRAY REDRAW' not in log.read_bytes()
    await click(711,583,2)
    green = await screenshot('ready')
    assert green.getpixel((707,582))[1]>170
    assert green.getpixel((537,378))[1]>170
    await click(600,461)
    await click(708,535)  # cancel
    assert b'RDP279 STOP' not in log.read_bytes()
    await click(600,461)
    await click(586,535)
    await wait_for('RDP279 STOP')
    red = await screenshot('stopped')
    assert red.getpixel((707,582))[0]>220
    await asyncio.sleep(1.3)
    assert log.read_bytes().count(b'RDP278 LISTEN') == 1
    await click(600,435)
    await wait_for('RDP278 LISTEN',2)
    print('OK: right-click, cancel, stop, red, start, listen',flush=True)

    peers = []
    for user in [1,6,16,0]:
        r,w = await asyncio.open_connection('127.0.0.1',args.port)
        peers.append((r,w))
        await join(r,w,access[0].split()[-1])
        await frame(r)
        if user:
            w.write(keys(access[user].split()[-1]))
            desktop = await frame(r)
            # Decoded RGB565 stripes are bottom-up, eight rows each.
            offset = ((584 ^ 7)*800+383)*2
            assert desktop[offset:offset+2] == bytes((0x5f,0x02))
            if args.shots and user==1:
                rows = [desktop[(y^7)*1600:((y^7)+1)*1600] for y in range(600)]
                Image.frombytes('RGB',(800,600),b''.join(rows),'raw','BGR;16').save(args.shots/'remote.png')
    await wait_for('RDP278 LOGIN',3)
    blue = await screenshot('connected')
    assert blue.getpixel((707,582))[2]>220
    await click(722,517)
    await asyncio.sleep(2.2)
    idle = await screenshot('idle284')
    for i in range(16):
        r,g,b = idle.getpixel((110,151+20*i))
        assert (g>r+70) == (i in [0,5,15]), (i,r,g,b)
    # Force different rates of complete bitmap refreshes for two users.
    # User 16 stays idle, the fourth connection has no account yet.
    stop = asyncio.Event()
    async def animate(peer,delay):
        r,w = peer
        refresh = command(33,struct.pack('<B3x4H',1,0,0,799,599))
        while not stop.is_set():
            w.write(refresh)
            await asyncio.wait_for(frame(r),12)
            await asyncio.sleep(delay)
    jobs = [asyncio.create_task(animate(peers[0],.02)),
            asyncio.create_task(animate(peers[1],.35))]
    try:
        await asyncio.sleep(2.2)
        live = await screenshot('stats284')
    finally:
        stop.set()
        await asyncio.gather(*jobs)
    for i in (0,5,15):
        for x1,x2 in [(200,266),(266,434),(434,534)]:
            box = (x1,142+20*i,x2,162+20*i)
            assert (live.crop(box).tobytes()!=idle.crop(box).tobytes()) == (i!=15), (i,x1)
    await move(190,76)
    await send('mouse_button 1')
    await send('mouse_move 42 23',.2)
    await send('mouse_button 0',.2)
    moved = await screenshot('moved284')
    assert moved.getpixel((152,174))[1]>100 and moved.getpixel((152,174))[0]<50
    await click(690,502)
    print('OK: statistics, independent FPS, totals and rates, idle, drag and back',flush=True)
    await click(602,517)
    grid = await screenshot('sessions')
    for i in range(16):
        r,g,b = grid.getpixel((536+64*(i%4),429+25*(i//4)))
        assert (b>r+90) == (i in [0,5,15]), i
    print('OK: blue, accounts 01/06/16 and one pending login',flush=True)
    await click(592,541)
    await click(592,541)
    await click(702,472)
    limited = await screenshot('limit')
    # Four occupied slots, including the pending login. Lowering the
    # cap below that count must leave all four intact and reject newcomers.
    for _ in range(12):
        await click(702,472)
    await rejected()
    assert b'RDP278 END' not in log.read_bytes()
    for _ in range(13):
        await click(770,472)
    restored = await screenshot('settings')
    assert limited.crop((725,462,750,482)).tobytes()!=restored.crop((725,462,750,482)).tobytes()
    await click(611,435)
    await wait_for('RDP279 PAUSE ACCEPT')
    await rejected()
    await screenshot('paused')
    assert b'RDP278 END' not in log.read_bytes()
    await click(611,435)
    await wait_for('RDP279 RESUME ACCEPT')
    await click(592,541)
    await click(600,488)
    await screenshot('restart')
    await click(600,535)
    await wait_for('RDP279 RESTART')
    await wait_for('RDP278 LISTEN',3)
    for r,w in peers:
        try:
            await asyncio.wait_for(r.read(),10)
        except ConnectionResetError:
            pass
        w.close()
    await send('sendkey esc',.3)
    await click(711,583)
    assert (await screenshot('restarted')).getpixel((537,378))[1]>170
    await click(722,517)
    empty = await screenshot('cleared284')
    for i in range(16):
        r,g,b = empty.getpixel((152,174+20*i))
        assert r==g or abs(r-g)<12, (i,r,g,b)
    # Check that every numeric column was cleared using an offline row
    # of matching parity as a reference.
    for i in (0,5,15):
        j=2+i%2
        def numbers(row):
            return empty.crop((243,165+20*row,742,185+20*row)).tobytes()
        assert numbers(i)==numbers(j), i
    await click(738,99)
    closed = await screenshot('closed284')
    box=(129,83,755,525)
    assert closed.crop(box).tobytes()==visible.crop(box).tobytes()
    print('OK: limit enforcement, pause, refusal, resume, restart and reconnect readiness',flush=True)
    if args.stress:
        await exercise(args.port,args.access,True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('disk',type=Path)
    parser.add_argument('--iso',type=Path,default=Path('dist/reactos-de-stage30.iso'))
    parser.add_argument('--access',type=Path,default=Path('dist/shell54/rdp278/access278.txt'))
    parser.add_argument('--qemu',default='qemu-system-i386')
    parser.add_argument('--firmware',type=Path,action='append',default=[])
    parser.add_argument('--port',type=int,default=13389)
    parser.add_argument('--boot-delay',type=float,default=3)
    parser.add_argument('--shots',type=Path)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--stress',action='store_true')
    mode.add_argument('--disabled',action='store_true')
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        cmd=[args.qemu,*[v for p in args.firmware for v in ('-L',str(p.resolve()))],
             '-cpu','max','-m','256','-cdrom',str(args.iso.resolve()),'-boot','d',
             '-drive',f'file={args.disk.resolve()},format=raw,if=ide,index=1,snapshot=on',
             '-netdev',f'user,id=net0,hostfwd=tcp:127.0.0.1:{args.port}-10.0.2.15:3389',
             '-device','rtl8139,netdev=net0','-debugcon','file:guest.log',
             '-global','isa-debugcon.iobase=0xe9','-display','none','-monitor','stdio','-no-reboot']
        with subprocess.Popen(cmd,cwd=tmp,stdin=subprocess.PIPE,stdout=subprocess.DEVNULL) as vm:
            try:
                asyncio.run(asyncio.wait_for(run(vm,Path(tmp),args),300))
            finally:
                if vm.poll() is None:
                    vm.terminate()
                    try:
                        vm.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        vm.kill()


if __name__ == '__main__':
    main()
