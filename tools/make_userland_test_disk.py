"""Create a NEW, dedicated FAT32 test image; never modify an existing disk."""
import argparse
from pathlib import Path
from make_hdd import create
from import_file import import_root
from build_probe50 import ensure, NAMES
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('image',type=Path);a=p.parse_args()
    if a.image.exists():p.error('Refusing to overwrite an existing disk image')
    src=ensure()
    create(a.image)
    for name in NAMES:import_root(a.image,src/name,name)
    print(a.image)
