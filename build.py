from pathlib import Path
import argparse
import subprocess

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument('--stage', type=int, choices=(1, 2, 3), default=3)
parser.add_argument('--test-fault', action='store_true')
args = parser.parse_args()
if args.test_fault and args.stage != 3:
    parser.error('--test-fault requires Stage 3')
modules = [('boot', 'src/boot.asm', 512), ('loader', 'src/stage1/loader.asm' if args.stage == 1 else 'src/loader.asm', 8192)]
if args.stage >= 2:
    modules.append(('kernel', 'src/kernel/kernel.asm', 8192))
parts = []
for name, source, size in modules:
    output = root / f'{name}.bin'
    subprocess.run(['nasm', '-f', 'bin', f'-DSTAGE={args.stage}', *(['-DTEST_FAULT=1'] if args.test_fault else []), '-I', str(root / 'src/kernel/ke') + '/', '-I', str(root / 'src/include') + '/', '-I', str(root / 'src/kernel/mm') + '/', str(root / source), '-o', str(output)], check=True)
    data = output.read_bytes()
    if len(data) != size or (name == 'boot' and data[-2:] != b'\x55\xaa'):
        raise SystemExit(f'Invalid {name} binary')
    parts.append(data)
image = root / f'reactos-de-stage{args.stage}{"-fault" if args.test_fault else ""}.img'
image.write_bytes(b''.join(parts).ljust(1474560, b'\0'))
print(image)
