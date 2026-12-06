"""KCP2: byte-token LZSS with 16-bit distance and FNV-1a checksum."""
from __future__ import annotations
import struct
from dataclasses import dataclass
from collections import defaultdict, deque
from pathlib import Path

MAGIC = b'KCP2'
HEADER_SIZE = 16
MAX_LITERAL = 128
MAX_RUN = 130
MAX_DISTANCE = 65535
MAX_OUTPUT = 262144

@dataclass(frozen=True)
class PackedKernelInfo:
    unpacked_size: int
    packed_size: int


def checksum(data):
    value = 2166136261
    for b in data:
        value = ((value ^ b) * 16777619) & 0xffffffff
    return value


def pack_kernel_image(data: bytes) -> bytes:
    if not 0 < len(data) <= MAX_OUTPUT:
        raise ValueError('invalid kernel image size')
    positions = defaultdict(lambda: deque(maxlen=64))
    out = bytearray()
    literals = bytearray()
    def flush():
        if literals:
            out.append(len(literals)-1)
            out.extend(literals)
            literals.clear()
    i = 0
    while i < len(data):
        best, distance = 0, 0
        limit = min(MAX_RUN, len(data)-i)
        if limit >= 3:
            for p in reversed(positions[data[i:i+3]]):
                d = i-p
                if d > MAX_DISTANCE:
                    break
                n = 3
                while n < limit and data[i+n] == data[p+n]:
                    n += 1
                if n > best:
                    best, distance = n, d
                if n == limit:
                    break
        if best >= 4:
            flush()
            out.append(0x80 | (best-3))
            out.extend(struct.pack('<H', distance))
            count = best
        else:
            literals.append(data[i])
            if len(literals) == MAX_LITERAL:
                flush()
            count = 1
        for p in range(i, i+count):
            if p+3 <= len(data):
                positions[data[p:p+3]].append(p)
        i += count
    flush()
    return MAGIC + struct.pack('<III', len(data), HEADER_SIZE+len(out), checksum(data)) + out


def packed_info(blob: bytes) -> PackedKernelInfo:
    if len(blob) < HEADER_SIZE or blob[:4] != MAGIC:
        raise ValueError('invalid packed-kernel header')
    size, packed, _ = struct.unpack_from('<III', blob, 4)
    if not 0 < size <= MAX_OUTPUT or not HEADER_SIZE < packed <= len(blob):
        raise ValueError('invalid packed-kernel size')
    return PackedKernelInfo(size, packed)


def unpack_kernel_image(blob: bytes) -> bytes:
    info = packed_info(blob)
    end = info.packed_size
    i = HEADER_SIZE
    out = bytearray()
    while i < end:
        ctrl = blob[i]; i += 1
        n = (ctrl & 127)+3 if ctrl & 128 else ctrl+1
        if len(out)+n > info.unpacked_size:
            raise ValueError('output overflow')
        if ctrl & 128:
            if i+2 > end:
                raise ValueError('truncated match')
            d = struct.unpack_from('<H', blob, i)[0]; i += 2
            if not 0 < d <= len(out):
                raise ValueError('invalid match distance')
            for _ in range(n):
                out.append(out[-d])
        else:
            if i+n > end:
                raise ValueError('truncated literal')
            out.extend(blob[i:i+n]); i += n
    if len(out) != info.unpacked_size or checksum(out) != struct.unpack_from('<I', blob, 12)[0]:
        raise ValueError('kernel length or checksum mismatch')
    return bytes(out)

if __name__ == '__main__':
    import argparse
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('input', type=Path)
    p.add_argument('output', type=Path)
    a = p.parse_args()
    raw = a.input.read_bytes()
    packed = pack_kernel_image(raw)
    if unpack_kernel_image(packed) != raw:
        raise SystemExit('verification failed')
    a.output.write_bytes(packed)
    print(f'LZSS: {len(raw)} -> {len(packed)} bytes; verified')
