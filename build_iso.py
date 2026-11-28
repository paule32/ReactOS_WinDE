"""Package the selected stage floppy image as an El Torito BIOS CD."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import argparse

ROOT = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage', type=int, choices=(1, 2), default=2)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    output = (args.output or ROOT / f'dist/reactos-de-stage{args.stage}.iso').resolve()
    image = ROOT / f'reactos-de-stage{args.stage}.img'
    data = image.read_bytes()
    if len(data) != 1474560 or data[510:512] != b'\x55\xaa':
        raise SystemExit('Invalid 1.44 MB boot floppy image')
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="iso-tree-", dir=output.parent) as temp:
        tree = Path(temp)
        shutil.copyfile(image, tree / 'boot.img')
        subprocess.run(['xorriso', '-as', 'mkisofs', '-V', f'REACTOS_DE_STAGE{args.stage}',
                        '-b', 'boot.img', '-c', 'boot.cat', '-o', output.name, tree.name],
                       cwd=output.parent, check=True)
    subprocess.run(['xorriso', '-indev', output.name, '-report_el_torito', 'plain'],
                   cwd=output.parent, check=True)
    print(output)


if __name__ == '__main__':
    main()
