"""Package the existing Stage-1 floppy image as an El Torito BIOS CD."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import argparse

ROOT = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'dist/reactos-de-stage1.iso')
    args = parser.parse_args()
    output = args.output.resolve()
    image = ROOT / 'reactos-de.img'
    data = image.read_bytes()
    if len(data) != 1474560 or data[510:512] != b'\x55\xaa':
        raise SystemExit('Invalid 1.44 MB boot floppy image')
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as temp:
        tree = Path(temp)
        shutil.copyfile(image, tree / 'boot.img')
        subprocess.run(['xorriso', '-as', 'mkisofs', '-V', 'REACTOS_DE_STAGE1',
                        '-b', 'boot.img', '-c', 'boot.cat', '-o', str(output), str(tree)], check=True)
    subprocess.run(['xorriso', '-indev', str(output), '-report_el_torito', 'plain'], check=True)
    print(output)


if __name__ == '__main__':
    main()
