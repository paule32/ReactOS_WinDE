from pathlib import Path
import subprocess
root = Path(__file__).resolve().parent
for name in ('boot', 'loader'):
    subprocess.run(['nasm', '-f', 'bin', str(root / 'src' / f'{name}.asm'), '-o', str(root / f'{name}.bin')], check=True)
boot = (root / 'boot.bin').read_bytes()
loader = (root / 'loader.bin').read_bytes()
assert len(boot) == 512 and boot[-2:] == b'\x55\xaa'
assert len(loader) == 8192
(root / 'reactos-de.img').write_bytes((boot + loader).ljust(1474560, b'\0'))
