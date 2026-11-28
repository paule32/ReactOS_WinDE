"""Run Stage 2/3 ISO smoke tests with QEMU and its debug console."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import time

parser = argparse.ArgumentParser()
parser.add_argument('iso', type=Path)
parser.add_argument('--qemu', default='qemu-system-i386')
parser.add_argument('--stage', type=int, choices=(2, 3), default=3)
parser.add_argument('--expect-fault', action='store_true')
args = parser.parse_args()
if args.expect_fault and args.stage != 3:
    parser.error('--expect-fault requires Stage 3')
for key in ('1', '2'):
    with tempfile.TemporaryDirectory() as tmp:
        log = Path(tmp) / 'debug.log'
        cmd = [args.qemu, '-m', '64', '-vga', 'std', '-display', 'none',
               '-cdrom', str(args.iso.resolve()), '-boot', 'd', '-monitor', 'stdio',
               '-debugcon', f'file:{log}', '-no-reboot', '-no-shutdown']
        with subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL) as proc:
            try:
                deadline = time.monotonic() + 30
                while time.monotonic() < deadline:
                    if proc.poll() is not None:
                        raise RuntimeError('QEMU exited early')
                    proc.stdin.write(f'sendkey {key}\n'.encode())
                    proc.stdin.flush()
                    time.sleep(1)
                    data = log.read_text(errors='replace') if log.exists() else ''
                    if 'PMM ERROR' in data:
                        raise RuntimeError(data)
                    if 'STOP:' in data and not args.expect_fault:
                        raise RuntimeError(data)
                    marker = 'STOP: VECTOR=0x0000000D ERROR=0x00000018' if args.expect_fault else 'PMM SELFTEST OK'
                    if marker in data and (not args.expect_fault or 'CR2=0x' in data and data.endswith('\n')):
                        if args.stage == 3 and 'IDT SELFTEST OK' not in data:
                            raise RuntimeError(f'Missing IDT selftest: {data}')
                        expected = 'VIDEO=TEXT' if key == '1' else 'VIDEO=GRAPHICS'
                        if expected not in data:
                            raise RuntimeError(f'Unexpected video mode: {data}')
                        print(f'Mode {key}: {data}')
                        break
                else:
                    raise RuntimeError(f'Mode {key}: timed out')
            finally:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()
