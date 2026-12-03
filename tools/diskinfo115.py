"""Read-only inspection of a stopped ReactOS DE raw FAT32 image.

No formatting, repair, mounting, device access or file modification.
Use a copy of the image with QEMU shut down.
"""
import argparse
import os
import struct
import sys
from pathlib import Path

SECTOR = 512

def inspect_image(path, emit=print):
    with Path(path).open('rb') as f:
        size = os.fstat(f.fileno()).st_size
        if size % SECTOR or not 0 < size // SECTOR <= 0x10000000:
            emit(f'ERROR: Invalid raw LBA28 image size: {size} bytes')
            return False
        sectors = size // SECTOR
        def read(lba):
            if not 0 <= lba < sectors:
                raise ValueError(f'LBA outside image: {lba}')
            f.seek(lba * SECTOR)
            b = f.read(SECTOR)
            if len(b) != SECTOR:
                raise ValueError(f'Short read at LBA {lba}')
            return b
        def fail(reason):
            emit('ERROR: ' + reason)
            return False
        b = read(0)
        u16 = lambda o: struct.unpack_from('<H', b, o)[0]
        u32 = lambda o: struct.unpack_from('<I', b, o)[0]
        emit(f'Image: {path}')
        emit(f'Size: {size} bytes; sectors: {sectors}')
        if not any(b):
            return fail('Blank boot sector')
        emit(f'OEM: {b[3:11]!r}; volume ID: {u32(67):08X}')
        emit(f'BPB hidden sectors: {u32(28)}; BPB sectors: {u32(32)}')
        if b[3:11] != b'REDE2026' or u32(67) != 0x52454445:
            return fail('Unknown volume signature (not the dedicated REDE image)')
        if u32(28):
            return fail('Unsupported partition offset (C: expects a superfloppy)')
        if u32(32) != sectors:
            return fail('Volume capacity mismatch')
        spc, nf, res, spf = b[13], b[16], u16(14), u32(36)
        if (b[510:] != b'\x55\xaa' or u16(11) != SECTOR or u16(17) or u16(22)
                or not spc or spc > 128 or spc & (spc-1) or not res or not spf
                or nf not in (1, 2) or res >= sectors or spf > (sectors-res)//nf or u16(40)&128):
            return fail('Invalid FAT32 geometry')
        data = res + spf*nf
        count = (sectors-data)//spc
        if not 65525 <= count < 0xffffff5 or spf < (count+129)//128:
            return fail('Invalid FAT32 cluster count or FAT size')
        root = u32(44)
        if not 2 <= root < count+2:
            return fail('Invalid root cluster')
        emit(f'FAT32: {nf} FAT copies, {spf} sectors/FAT, {spc} sectors/cluster, {count} data clusters')
        if nf == 2:
            for i in range(spf):
                if read(res+i) != read(res+spf+i):
                    return fail(f'FAT mirror mismatch at LBA {res+i} / {res+spf+i}')
        emit('Boot sector, FAT geometry and mirrors: OK' if nf == 2 else 'Boot sector and FAT geometry: OK (single FAT)')
        emit('This is a mount preflight, not a complete file-chain check.')
        return True

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('image', type=Path)
    a = p.parse_args()
    try:
        ok = inspect_image(a.image)
    except (OSError, ValueError) as exc:
        print(f'ERROR: {exc}', file=sys.stderr)
        ok = False
    print('No image modifications performed.')
    return 0 if ok else 2

if __name__ == '__main__':
    sys.exit(main())
