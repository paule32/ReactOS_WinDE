"""Extract the known test files from the embedded FAT12 volume."""
from pathlib import Path
import struct
import argparse
from boot_layout import fat_lba, SECTOR_BYTES, RAMDISK_SECTORS


def extract_fixtures(image, stage):
    if stage not in tuple(range(8,31)):
        raise ValueError('Stage must be 8 through 30')
    lba = fat_lba(stage)
    b = image[lba*SECTOR_BYTES:(lba+RAMDISK_SECTORS)*SECTOR_BYTES]
    if len(b) != 32768 or b[3:11] != b'REACTOSD' or b[510:512] != b'\x55\xaa':
        raise ValueError('Embedded FAT12 fixture not found')
    fat = b[512:1024]
    if fat != b[1024:1536]:
        raise ValueError('FAT copies differ')
    expected = [(b'HELLO   TXT', 'hello.txt', 700)]
    if stage >= 9: expected.append((b'DEMO    DLL', 'demo.dll', 1536))
    if stage >= 14: expected.append((b'DEMO    SYS', 'demo.sys', 1536))
    if stage >= 16: expected.append((b'HELLO   EXE', 'hello.exe', 1536 if stage >= 20 else 1024))
    if stage >= 20: expected += [(b'NTDLL   DLL', 'ntdll.dll', 1536), (b'KERNEL32DLL', 'kernel32.dll', 1536)]
    result = {}
    for i, (short, name, size) in enumerate(expected):
        p = 1536+i*32
        cluster, length = struct.unpack_from('<HI', b, p+26)
        if b[p:p+11] != short or length != size:
            raise ValueError(f'Invalid directory entry: {name}')
        data = bytearray()
        seen = set()
        for _ in range((size+511)//512):
            if not 2 <= cluster < 62 or cluster in seen:
                raise ValueError(f'Invalid cluster chain: {name}')
            seen.add(cluster)
            offset = (4+cluster-2)*512
            data.extend(b[offset:offset+512])
            pos = cluster+cluster//2
            cluster = (int.from_bytes(fat[pos:pos+2], 'little') >> (4 if cluster&1 else 0)) & 4095
        if cluster < 0xff8:
            raise ValueError(f'Missing end of chain: {name}')
        result[name] = bytes(data[:size])
    return result


def export_fixtures(image, stage, output):
    files = extract_fixtures(image, stage)
    output.mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        (output/name).write_bytes(data)
    return files


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('--stage', type=int, default=30, choices=tuple(range(8,31)))
    parser.add_argument('--output', type=Path, default=Path('dist/fixtures'))
    args = parser.parse_args()
    for name in export_fixtures(args.image.read_bytes(), args.stage, args.output):
        print(args.output/name)
