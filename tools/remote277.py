"""Start up to 16 local TLS RDP endpoints for ReactOS DE under QEMU."""
import argparse
import asyncio
from contextlib import AsyncExitStack
from pathlib import Path
import shutil
import signal
import subprocess
import sys

if __package__:
    from .rdp277.service import Desktop, HOST, tls_context
else:
    from rdp277.service import Desktop, HOST, tls_context

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_ISO = ROOT/'dist/reactos-de-stage30.iso'


def settings(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--desktops', type=int, default=1, metavar='1..16')
    p.add_argument('--rdp-port', type=int, default=13389, help='First localhost RDP port')
    p.add_argument('--vm-port', type=int, default=15500, help='First localhost reverse RFB port')
    p.add_argument('--profiles', type=Path, default=ROOT/'dist/rdp277')
    p.add_argument('--mstsc', action='store_true', help='Open each ready slot in Windows mstsc.exe')
    p.add_argument('--boot', action='store_true', help='Launch one QEMU process per desktop')
    p.add_argument('--qemu', default='qemu-system-i386')
    p.add_argument('--iso', type=Path, default=DEFAULT_ISO)
    disks = p.add_mutually_exclusive_group()
    disks.add_argument('--disk', type=Path, help='Read-only RAW base with temporary per-VM writes')
    disks.add_argument('--disk-dir', type=Path, help='Individual writable DE01.img ... DE16.img files')
    a = p.parse_args(argv)
    if not 1 <= a.desktops <= 16:
        p.error('Choose 1 to 16 desktops')
    if not all(1024 <= port <= 65536-a.desktops for port in (a.rdp_port, a.vm_port)):
        p.error('Invalid port range')
    if abs(a.rdp_port-a.vm_port) < a.desktops:
        p.error('Port ranges overlap')
    if not a.boot and (a.disk or a.disk_dir or a.iso != DEFAULT_ISO):
        p.error('Drive options require --boot')
    if a.mstsc and (sys.platform != 'win32' or not shutil.which('mstsc.exe')):
        p.error('--mstsc requires Windows with mstsc.exe')
    if a.boot:
        if not shutil.which(a.qemu):
            p.error(f'Missing QEMU executable: {a.qemu}')
        paths = [a.iso]
        if a.disk:
            paths.append(a.disk)
        if a.disk_dir:
            images = [a.disk_dir/f'DE{i+1:02}.img' for i in range(a.desktops)]
            paths.extend(images)
        for path in paths:
            if not path.is_file():
                p.error(f'Missing file: {path}')
        if a.disk_dir:
            for i, image in enumerate(images):
                if any(image.samefile(other) for other in [a.iso]+images[:i]):
                    p.error('Writable disks must be independent files')
    return a


def profile(port):
    lines = [f'full address:s:{HOST}:{port}', 'screen mode id:i:1', 'desktopwidth:i:800',
             'desktopheight:i:600', 'session bpp:i:16', 'use multimon:i:0',
             'dynamic resolution:i:0', 'enablecredsspsupport:i:0', 'negotiate security layer:i:1',
             'authentication level:i:2', 'prompt for credentials:i:0', 'autoreconnection enabled:i:0',
             'audiomode:i:2', 'redirectclipboard:i:0', 'redirectprinters:i:0',
             'redirectsmartcards:i:0', 'redirectcomports:i:0', 'drivestoredirect:s:',
             'bitmapcachepersistenable:i:0', 'compression:i:0']
    return ('\r\n'.join(lines)+'\r\n').encode('utf-16')


def qemu_command(a, i):
    cmd = [a.qemu, '-name', f'ReactOS-DE-{i:02}', '-m', '128', '-cdrom', str(a.iso),
           '-boot', 'd', '-usb', '-device', 'usb-kbd', '-display', 'none',
           '-vnc', f'{HOST}:{a.vm_port+i-1},reverse=on', '-monitor', 'none',
           '-serial', 'none', '-nic', f'user,model=rtl8139,mac=52:54:00:27:70:{i:02x}']
    if a.disk or a.disk_dir:
        path = a.disk or a.disk_dir/f'DE{i:02}.img'
        opts = 'file='+str(path.resolve()).replace(',', ',,')+',format=raw,if=ide,index=1'
        cmd.extend(['-drive', opts+(',snapshot=on' if a.disk else '')])
    return cmd


async def run(a):
    context, fingerprint = tls_context()
    print('TLS SHA-256', fingerprint, flush=True)
    a.profiles.mkdir(parents=True, exist_ok=True)
    slots = []
    processes = []
    tasks = []
    stop = asyncio.Event()
    # Windows delivers Ctrl+C to the whole console group. Keep QEMU isolated.
    old = signal.getsignal(signal.SIGINT)
    loop = asyncio.get_running_loop()

    warned = False

    def request_exit():
        nonlocal warned
        if not warned and any(p.returncode is None for p in processes):
            warned = True
            print('VMs laufen noch. Bitte zuerst herunterfahren. Erneutes Strg+C erzwingt '
                  'den Abbruch mit moeglichem Datenverlust.', flush=True)
            return
        stop.set()

    signal.signal(signal.SIGINT, lambda *_: loop.call_soon_threadsafe(request_exit))
    peers = set()

    def track(callback):
        def connected(reader, writer):
            task = asyncio.create_task(callback(reader, writer))
            peers.add(task)
            task.add_done_callback(peers.discard)
        return connected


    async def open_profile(slot, path):
        await slot.ready.wait()
        subprocess.Popen([shutil.which('mstsc.exe'), str(path.resolve())])

    async def monitor_vm(slot, proc):
        status = await proc.wait()
        slot.notice(f'QEMU beendet ({status})')
        if all(p.returncode is not None for p in processes) and len(processes) == a.desktops:
            stop.set()

    try:
        async with AsyncExitStack() as stack:
            # Reserve every port before starting any VM. Reject partial fleets.
            for i in range(1, a.desktops+1):
                slot = Desktop(i, context, lambda s: print(s, flush=True))
                for callback, port in ((slot.accept_vm, a.vm_port+i-1),
                                       (slot.accept_client, a.rdp_port+i-1)):
                    server = await asyncio.start_server(track(callback), HOST, port, backlog=4, reuse_address=False)
                    # Stop listeners first. Server.wait_closed() would wait on the
                    # very VM connections which are closed during cleanup below.
                    stack.callback(server.close)
                slots.append(slot)
            for slot in slots:
                i = slot.index
                path = a.profiles/f'ReactOS-DE-{i:02}.rdp'
                path.write_bytes(profile(a.rdp_port+i-1))
                slot.notice(f'{HOST}:{a.rdp_port+i-1}  {path}')
                if not a.boot:
                    slot.notice(f'QEMU: -vnc {HOST}:{a.vm_port+i-1},reverse=on')
                if a.mstsc:
                    tasks.append(asyncio.create_task(open_profile(slot, path)))
            for slot in slots if a.boot else ():
                options = (dict(creationflags=subprocess.CREATE_NEW_PROCESS_GROUP)
                           if sys.platform == 'win32' else dict(start_new_session=True))
                proc = await asyncio.create_subprocess_exec(*qemu_command(a, slot.index), **options)
                processes.append(proc)
                tasks.append(asyncio.create_task(monitor_vm(slot, proc)))
            print('Bereit. Vor Strg+C alle Gastsysteme herunterfahren.', flush=True)
            await stop.wait()
    finally:
        signal.signal(signal.SIGINT, old)
        tasks.extend(peers)
        for task in tasks:
            task.cancel()
        await asyncio.gather(*tasks, return_exceptions=True)
        for proc in processes:
            if proc.returncode is None:
                # A reverse-only VM cannot reconnect when its endpoint exits.
                print(f'Beende laufendes QEMU (PID {proc.pid}).', flush=True)
                try:
                    proc.terminate()
                except ProcessLookupError:
                    pass
        await asyncio.gather(*(proc.wait() for proc in processes))


if __name__ == '__main__':
    if sys.version_info < (3, 11):
        sys.exit('Python 3.11 or newer is required')
    try:
        asyncio.run(run(settings()))
    except ImportError as exc:
        sys.exit(f'{exc}. Install with python -m pip install cryptography')
    except OSError as exc:
        sys.exit(str(exc))
