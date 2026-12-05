"""Run Stage 2/3 ISO smoke tests with QEMU and its debug console."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import argparse
from pathlib import Path
import subprocess
import tempfile
import time
import socket

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('iso', type=Path)
    parser.add_argument('--timeout', type=float, default=30)
    parser.add_argument('--log-dir', type=Path)
    parser.add_argument('--qemu', default='qemu-system-i386')
    parser.add_argument('--stage', type=int, choices=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30), default=30)
    parser.add_argument('--disk', type=Path)
    parser.add_argument('--fat-kind', type=int, choices=(12,16,32))
    parser.add_argument('--usb-keyboard', action='store_true', help='Stage 30: test guest UHCI USB keyboard input')
    parser.add_argument('--amiga-png', action='store_true', help='Stage 30: boot target 4 and require the native PNG and Workbench display markers')
    parser.add_argument('--c64-rom', action='store_true', help='Stage 30: boot target 3 and require native ROM rendering')
    parser.add_argument('--amiga-usb-mouse', action='store_true', help='Stage 30: boot target 4 with a guest USB boot mouse and test mouse events')
    parser.add_argument('--no-network', action='store_true', help='Stage 30: test graceful startup without a NIC')
    parser.add_argument('--expect-fault', action='store_true')
    parser.add_argument('--expect-pagefault', action='store_true')
    args = parser.parse_args()
    if bool(args.disk) != bool(args.fat_kind):
        parser.error("--disk and --fat-kind must be used together")
    if args.expect_pagefault and (args.stage < 5 or args.expect_fault):
        parser.error('--expect-pagefault requires Stage 5 or later and excludes --expect-fault')
    expect_stop = args.expect_fault or args.expect_pagefault
    if args.c64_rom and (args.amiga_png or args.amiga_usb_mouse):
        parser.error('C64 and Amiga targets are mutually exclusive')
    amiga = args.amiga_png or args.amiga_usb_mouse
    if (amiga or args.c64_rom) and (args.stage != 30 or expect_stop or args.usb_keyboard or args.disk):
        parser.error('Retro target tests require normal Stage 30 without extra disk/keyboard tests')
    if args.usb_keyboard and (args.stage<30 or expect_stop):
        parser.error('--usb-keyboard requires a normal Stage 30 boot')
    if args.expect_fault and args.stage not in (3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30):
        parser.error('--expect-fault requires Stage 3 or later')
    if args.timeout <= 0:
        parser.error('--timeout must be positive')
    if not args.iso.is_file():
        parser.error('ISO not found')
    if args.disk and not args.disk.is_file():
        parser.error('Disk not found')
    for key in (('4',) if amiga else ('3',) if args.c64_rom else ('1', '2')):
        with tempfile.TemporaryDirectory() as tmp:
            log = Path(tmp) / 'debug.log'
            stderr = Path(tmp) / 'qemu.stderr'
            data = ''
            cmd = [args.qemu, '-machine', 'pc', '-cpu', 'pentium', '-m', '64', '-vga', 'std', '-display', 'none',
                   '-cdrom', str(args.iso.resolve()), '-boot', 'd', '-monitor', 'stdio',
                   '-debugcon', f'file:{log}', '-no-reboot', '-no-shutdown']
            if args.usb_keyboard:
                cmd += ['-usb','-device','usb-kbd']
            if args.amiga_usb_mouse:
                cmd += ['-usb','-device','usb-mouse']
            net_port = None
            if args.stage >= 30:
                if args.no_network or expect_stop or amiga or args.c64_rom:
                    cmd += ['-nic', 'none']
                else:
                    # Local-only forwarding, no LAN or Internet dependency.
                    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                        probe.bind(('127.0.0.1', 0))
                        net_port = probe.getsockname()[1]
                    cmd += ['-netdev', f'user,id=rede,restrict=on,hostfwd=udp:127.0.0.1:{net_port}-:7000',
                            '-device','rtl8139,netdev=rede']
            if args.disk:
                cmd += ['-drive', f'file={args.disk.resolve()},format=raw,if=ide,index=0,snapshot=on']
            with stderr.open('wb') as err, subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=err) as proc:
                try:
                    deadline = time.monotonic() + args.timeout
                    while time.monotonic() < deadline:
                        if proc.poll() is not None:
                            raise RuntimeError('QEMU exited early')
                        proc.stdin.write(f'sendkey {key}\n'.encode())
                        proc.stdin.flush()
                        time.sleep(1)
                        data = log.read_text(errors='replace') if log.exists() else ''
                        if 'PMM ERROR' in data or 'IRQ0 SELFTEST ERROR' in data or 'VMM SELFTEST ERROR' in data or 'HEAP SELFTEST ERROR' in data or 'SCHED SELFTEST ERROR' in data or 'FS SELFTEST ERROR' in data or 'PE SELFTEST ERROR' in data or 'HAL SELFTEST ERROR' in data or 'OB SELFTEST ERROR' in data or 'IO SELFTEST ERROR' in data or 'NT SELFTEST ERROR' in data or 'WDM SELFTEST ERROR' in data or 'PNP SELFTEST ERROR' in data or 'USER SELFTEST ERROR' in data or 'PS SELFTEST ERROR' in data or 'CM SELFTEST ERROR' in data or 'ABI22 SELFTEST ERROR' in data or 'FAT WRITE SELFTEST ERROR' in data or 'INPUT SELFTEST ERROR' in data or 'PS2 INIT ERROR' in data or 'GFX SELFTEST ERROR' in data or 'WM SELFTEST ERROR' in data or 'DIALOG SELFTEST ERROR' in data or 'SHELL SELFTEST ERROR' in data or 'COMPOSITOR INIT ERROR' in data or 'COMPOSITOR SELFTEST ERROR' in data or 'WM FRAME SELFTEST ERROR' in data or 'WM CURSOR SELFTEST ERROR' in data or 'DESKTOP FIRST FRAME ERROR' in data:
                            raise RuntimeError(data)
                        if 'RETRO PM32 ERROR' in data:
                            raise RuntimeError(data)
                        if 'STOP:' in data and not expect_stop:
                            raise RuntimeError(data)
                        marker = ('STOP: VECTOR=0x0000000E ERROR=0x00000000' if args.expect_pagefault else 'STOP: VECTOR=0x0000000D ERROR=0x00000018' if args.expect_fault else f'ReactOS DE Stage {args.stage}: PMM SELFTEST OK')
                        if marker in data and (not expect_stop or 'CR2=0x' in data and data.endswith('\n')):
                            if args.c64_rom:
                                if 'C64 PM32 PAGING OK' not in data or 'C64 ROM DISPLAY OK' not in data or data.find('C64 PM32 PAGING OK') > data.find('C64 ROM DISPLAY OK') or 'VIDEO=GRAPHICS' not in data or 'WM DESKTOP OK' in data or 'RETRO SURFACE OR ABI ERROR' in data:
                                    raise RuntimeError(f'C64 ROM guest display failed: {data}')
                                print(f'Mode 3: {data}')
                                break
                            if amiga:
                                if 'AMIGA PM32 PAGING OK' not in data or 'AMIGA PNG DISPLAY OK' not in data or data.find('AMIGA PM32 PAGING OK') > data.find('AMIGA PNG DISPLAY OK') or 'AMIGA WORKBENCH DISPLAY OK' not in data or data.find('AMIGA WORKBENCH DISPLAY OK') < data.find('AMIGA PNG DISPLAY OK') or 'VIDEO=GRAPHICS' not in data or 'AMIGA PNG ERROR' in data or 'WM DESKTOP OK' in data:
                                    raise RuntimeError(f'Amiga PNG guest display failed: {data}')
                                if 'RETRO SURFACE OR ABI ERROR' in data:
                                    raise RuntimeError(f'Native Workbench fallback: {data}')
                                if args.amiga_usb_mouse:
                                    if 'USB HID MOUSE READY' not in data:
                                        raise RuntimeError(f'Missing guest boot mouse: {data}')
                                    proc.stdin.write(b'mouse_move 24 -5\n');proc.stdin.flush()
                                    input_deadline = time.monotonic() + 5
                                    while time.monotonic() < input_deadline:
                                        time.sleep(.1);data=log.read_text(errors='replace')
                                        if all(m in data for m in ('USB HID MOUSE EVENT OK','AMIGA WORKBENCH MOUSE OK')):break
                                    else:raise RuntimeError(f'Missing USB mouse event in Workbench: {data}')
                                print(f'Mode 4: {data}')
                                break
                            if args.stage >= 3 and 'IDT SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing IDT selftest: {data}')
                            if args.stage >= 4 and not expect_stop and 'IRQ0 SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing IRQ0 selftest: {data}')
                            if args.stage >= 5 and 'VMM SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing VMM selftest: {data}')
                            if args.stage >= 6 and 'HEAP SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing heap selftest: {data}')
                            if args.stage >= 7 and not expect_stop and 'SCHED SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing scheduler selftest: {data}')
                            if args.stage >= 8 and not expect_stop:
                                for required in ['RAM FAT12 OK', 'FS SELFTEST OK'] + ([f'ATA FAT{args.fat_kind} OK'] if args.disk else []):
                                    if required not in data:
                                        raise RuntimeError(f'Missing {required}: {data}')
                            if args.stage >= 9 and not expect_stop and 'PE SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing PE selftest: {data}')
                            if args.stage >= 10 and not expect_stop:
                                for required in ('HAL SELFTEST OK', 'HAL PCI OK', 'HAL RTC OK'):
                                    if required not in data:
                                        raise RuntimeError(f'Missing {required}: {data}')
                            if args.stage >= 11 and not expect_stop and 'OB SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing object manager selftest: {data}')
                            if args.stage >= 12 and not expect_stop and 'IO SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing I/O manager selftest: {data}')
                            if args.stage >= 13 and not expect_stop and 'NT SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing NT API selftest: {data}')
                            if args.stage >= 14 and not expect_stop and 'WDM SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing WDM selftest: {data}')
                            if args.stage >= 15 and not expect_stop and 'PNP SELFTEST OK' not in data:
                                raise RuntimeError(f'Missing PnP selftest: {data}')
                            if args.stage >= 16 and not expect_stop:
                                for required in ('Hello from Ring 3!', 'USER SELFTEST OK'):
                                    if required not in data:
                                        raise RuntimeError(f'Missing {required}: {data}')
                            if args.stage >= 18 and not expect_stop:
                                if 'PS SELFTEST OK' not in data or data.count('USER SELFTEST OK') != 2:
                                    raise RuntimeError(f'Missing process isolation or two user runs: {data}')
                            if args.stage >= 19 and not expect_stop and data.count("SSDT SELFTEST OK") != 2:
                                raise RuntimeError(f"Missing two SSDT tests: {data}")
                            if args.stage >= 20 and not expect_stop and data.count("USER DLL SELFTEST OK") != 2:
                                raise RuntimeError(f"Missing two user DLL tests: {data}")
                            if args.stage >= 21 and not expect_stop and "CM SELFTEST OK" not in data:
                                raise RuntimeError(f"Missing registry selftest: {data}")
                            if args.stage >= 22 and not expect_stop and "ABI22 SELFTEST OK" not in data:
                                raise RuntimeError(f"Missing ABI22 selftest: {data}")
                            if args.stage >= 23 and not expect_stop and "FAT WRITE SELFTEST OK" not in data:
                                raise RuntimeError(f"Missing FAT write selftest: {data}")
                            if args.stage >= 24 and not expect_stop and any(m not in data for m in ("INPUT SELFTEST OK", "PS2 INIT OK")):
                                raise RuntimeError(f"Missing input selftest/init: {data}")
                            if args.expect_pagefault and 'CR2=0x40000000' not in data:
                                raise RuntimeError(f'Unexpected CR2: {data}')
                            expected = 'VIDEO=TEXT' if key == '1' else 'VIDEO=GRAPHICS'
                            if expected not in data:
                                raise RuntimeError(f'Unexpected video mode: {data}')
                            if args.stage >= 25 and not expect_stop:
                                if 'GFX SELFTEST OK' not in data or (key == '2' and 'GFX VESA OK' not in data):
                                    raise RuntimeError(f'Missing graphics selftest: {data}')
                            if args.stage >= 26 and not expect_stop:
                                if 'WM SELFTEST OK' not in data or (key == '2' and 'WM DESKTOP OK' not in data):
                                    raise RuntimeError(f'Missing window manager selftest: {data}')
                            if args.stage >= 27 and not expect_stop and 'DIALOG SELFTEST OK' not in data:
                                raise RuntimeError(f"Missing dialog selftest: {data}")
                            if args.stage >= 28 and not expect_stop:
                                if 'SHELL SELFTEST OK' not in data or (key == '2' and ('SHELL DESKTOP OK' not in data or 'COMPOSITOR INIT OK' not in data or 'COMPOSITOR SELFTEST OK' not in data)):
                                    raise RuntimeError(f'Missing shell selftest: {data}')
                            if args.stage >= 30 and not expect_stop and key == '2':
                                if 'WM FRAME SELFTEST OK' not in data or 'WM CURSOR SELFTEST OK' not in data:
                                    raise RuntimeError(f'Missing window geometry/cursor selftest: {data}')
                                markers = ('DESKTOP BOOT BUFFER READY', 'COMPOSITOR SELFTEST OK',
                                           'WM FRAME SELFTEST OK', 'WM CURSOR SELFTEST OK',
                                           'DESKTOP FIRST FRAME OK', 'WM DESKTOP OK')
                                positions = [data.find(m) for m in markers]
                                if -1 in positions or positions != sorted(positions):
                                    raise RuntimeError(f'Invalid hidden desktop startup sequence: {data}')
                            if args.usb_keyboard and 'USB HID KEYBOARD READY' not in data:
                                raise RuntimeError(f'Missing USB keyboard enumeration: {data}')
                            if args.stage >= 24 and not expect_stop:
                                proc.stdin.write(b'sendkey y\nmouse_move 12 8\n')
                                proc.stdin.flush()
                                input_deadline = time.monotonic() + 5
                                while time.monotonic() < input_deadline:
                                    time.sleep(0.1)
                                    data = log.read_text(errors='replace')
                                    if 'INPUT KEY Z OK' in data and (not args.usb_keyboard or 'USB HID KEY Z OK' in data) and 'INPUT MOUSE OK' in data and (args.stage < 25 or key != '2' or 'GFX CURSOR MOVE OK' in data):
                                        break
                                else:
                                    raise RuntimeError(f'Missing live PS/2 input: {data}')
                            if args.stage >= 30 and not expect_stop and key == '1':
                                if 'TEXTUI READY' not in data or 'TEXTUI MODULE MISSING' in data:
                                    raise RuntimeError(f'Missing text UI: {data}')
                                # File is focused at startup. Enter opens File; Enter selects New.
                                proc.stdin.write(b'sendkey ret\n');proc.stdin.flush();time.sleep(.25)
                                proc.stdin.write(b'sendkey ret\n');proc.stdin.flush()
                                deadline = time.monotonic() + 5
                                while time.monotonic() < deadline:
                                    time.sleep(.1);data=log.read_text(errors='replace')
                                    if 'TEXTUI EDITOR OPEN' in data: break
                                else: raise RuntimeError(f'Text UI File/New failed: {data}')
                                if 'PS2 WHEEL READY' not in data:
                                    raise RuntimeError(f'Missing QEMU IntelliMouse negotiation: {data}')
                                # Fix 22: F2 opens a second editor without replacing the first.
                                proc.stdin.write(b'sendkey f2\n');proc.stdin.flush()
                                deadline = time.monotonic() + 5
                                while time.monotonic() < deadline:
                                    time.sleep(.1);data=log.read_text(errors='replace')
                                    if data.count('TEXTUI EDITOR OPEN') >= 2: break
                                else: raise RuntimeError(f'Text UI second editor failed: {data}')
                                proc.stdin.write(b'sendkey f7\nmouse_move 0 0 -1\n');proc.stdin.flush()
                                deadline = time.monotonic() + 5
                                while time.monotonic() < deadline:
                                    time.sleep(.1);data=log.read_text(errors='replace')
                                    if 'TEXTUI WHEEL EVENT OK' in data: break
                                else: raise RuntimeError(f'Text UI PS/2 wheel event missing: {data}')
                                # Fix 24: F1 opens a parsed GNU MO help topic.
                                proc.stdin.write(b'sendkey f1\n');proc.stdin.flush()
                                deadline = time.monotonic() + 5
                                while time.monotonic() < deadline:
                                    time.sleep(.1);data=log.read_text(errors='replace')
                                    if 'TEXTUI HELP OPEN' in data: break
                                    if 'TEXTUI HELP CATALOG ERROR' in data: raise RuntimeError(f'MO help invalid: {data}')
                                else: raise RuntimeError(f'F1 help failed: {data}')
                                proc.stdin.write(b'sendkey esc\n');proc.stdin.flush()
                            if args.stage >= 29 and not expect_stop and key == '2':
                                proc.stdin.write(b'sendkey e\n');proc.stdin.flush()
                                deadline = time.monotonic() + 5
                                while time.monotonic() < deadline:
                                    time.sleep(0.1);data=log.read_text(errors='replace')
                                    if 'EXPLORER OPEN' in data: break
                                else: raise RuntimeError(f'Missing Explorer startup: {data}')
                                if args.stage >= 30:
                                    proc.stdin.write(b'sendkey f10\n');proc.stdin.flush()
                                    deadline = time.monotonic() + 5
                                    while time.monotonic() < deadline:
                                        time.sleep(.1);data=log.read_text(errors='replace')
                                        if 'WM APP MENU OPEN' in data: break
                                    else: raise RuntimeError(f'Missing application menu: {data}')
                                    proc.stdin.write(b'sendkey esc\n');proc.stdin.flush()
                            if args.stage >= 30 and not expect_stop:
                                if args.no_network:
                                    if 'NET30 RTL8139 NOT FOUND' not in data:
                                        raise RuntimeError(f'Missing no-NIC fallback: {data}')
                                else:
                                    deadline = time.monotonic() + 20
                                    markers = ('NET30 RTL8139 READY','NET30 DHCP BOUND ','NET30 ARP GATEWAY OK')
                                    while time.monotonic() < deadline:
                                        data = log.read_text(errors='replace')
                                        if 'STOP:' in data or 'NET30 DEVICE ERROR' in data:
                                            raise RuntimeError(data)
                                        if all(m in data for m in markers): break
                                        time.sleep(.1)
                                    else: raise RuntimeError(f'Network startup timeout: {data}')
                                    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
                                        sock.settimeout(.5)
                                        token=b'REDE stage30 UDP loopback test'
                                        for _ in range(20):
                                            sock.sendto(token,('127.0.0.1',net_port))
                                            try:
                                                received,_=sock.recvfrom(1024)
                                                if received==token: break
                                            except socket.timeout: pass
                                        else: raise RuntimeError('Stage 30 UDP echo round trip failed')
                                    data=log.read_text(errors='replace')
                            print(f'Mode {key}: {data}')
                            break
                    else:
                        raise RuntimeError(f'Mode {key}: timed out; last debug output: {data!r}')
                finally:
                    proc.terminate()
                    try:
                        proc.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                        proc.wait()

                    if args.log_dir:
                        args.log_dir.mkdir(parents=True, exist_ok=True)
                        stem = f'{args.iso.stem}-mode{key}' + (f'-fat{args.fat_kind}' if args.disk else '')
                        (args.log_dir / (stem + '.log')).write_bytes(log.read_bytes() if log.exists() else b'')
                        (args.log_dir / (stem + '.stderr')).write_bytes(stderr.read_bytes())

if __name__ == '__main__':
    main()
