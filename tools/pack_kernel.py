"""Boot payload codecs: KCP2 LZSS, raw DEFLATE, raw LZ4 and raw LZMA1.
All packets use the legacy 16-byte size/FNV-1a header.
"""
from __future__ import annotations
import struct
import lzma
import zlib
from dataclasses import dataclass
from collections import defaultdict, deque
from pathlib import Path

MAGIC = b'KCP2'
MAGICS = {'lzss': MAGIC, 'deflate': b'KCD3', 'lz4': b'KCL3', 'lzma': b'KCM3'}
METHODS = (*MAGICS, 'auto')
LZMA_FILTERS = [{'id': lzma.FILTER_LZMA1, 'dict_size': 1 << 20, 'lc': 3, 'lp': 0, 'pb': 2, 'preset': 6}]
HEADER_SIZE = 16
MAX_LITERAL = 128
MAX_RUN = 130
MAX_DISTANCE = 65535
MAX_OUTPUT = 448 * 1024  # Match boot_layout.py and bootcodec/decode223.c.

@dataclass(frozen=True)
class PackedKernelInfo:
    unpacked_size: int
    packed_size: int
    method: str = "lzss"


def checksum(data):
    value = 2166136261
    for b in data:
        value = ((value ^ b) * 16777619) & 0xffffffff
    return value


def _compact_lzss(data: bytes) -> bytearray:
    """Choose the least expensive token sequence for the existing decoder.

    Any prefix of a match is legal. A literal costs its length plus one,
    while each reference costs three bytes. Search up to 256 recent matches
    for each prefix. Only near-full boot slots need this extra pass.
    """
    size = len(data)
    # A three-byte reference has only one possible length, so its
    # most recent occurrence suffices. Index longer matches separately
    # to avoid losing rare four-byte prefixes in common opcode triples.
    triples = {}
    positions = defaultdict(list)
    runs = bytearray(size)
    distances = [0] * size
    for i in range(size - 2):
        key = data[i:i+3]
        near = triples.get(key)
        triples[key] = i
        if near is not None and i-near <= MAX_DISTANCE:
            runs[i], distances[i] = 3, i-near
        group = positions[data[i:i+4]]
        limit = min(MAX_RUN, size-i)
        for p in reversed(group[-256:]):
            if i-p > MAX_DISTANCE:
                break
            # Only a longer match improves the set of available tokens.
            n = runs[i] + 1
            if data[p+n-1] != data[i+n-1] or data[p:p+n] != data[i:i+n]:
                continue
            if data[i:i+limit] == data[p:p+limit]:
                runs[i], distances[i] = limit, i-p
                break
            while n < limit and data[i+n] == data[p+n]:
                n += 1
            runs[i], distances[i] = n, i-p
            if n == limit:
                break
        group.append(i)

    cost = [0] * (size+1)
    token = [0] * size
    # Monotone queue: min(j + cost[j]) for i < j <= i + MAX_LITERAL.
    window = deque()
    for i in range(size-1, -1, -1):
        while window and window[0] > i + MAX_LITERAL:
            window.popleft()
        j = i + 1
        while window and window[-1] + cost[window[-1]] > j + cost[j]:
            window.pop()
        window.append(j)
        j = window[0]
        cost[i], token[i] = 1 + j-i + cost[j], j-i
        if runs[i]:
            end = i + runs[i] + 1
            best = min(cost[i+3:end])
            if best + 3 < cost[i]:
                cost[i] = best + 3
                token[i] = i - cost.index(best, i+3, end)

    out = bytearray()
    i = 0
    while i < size:
        n = token[i]
        if n < 0:
            out.extend(struct.pack('<BH', 0x80 | (-n-3), distances[i]))
        else:
            out.append(n-1)
            out.extend(data[i:i+n])
        i += abs(n)
    return out


def _pack_lzss(data: bytes) -> bytes:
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
    if len(out) > 190 * 1024:
        out = _compact_lzss(data)
    return MAGIC + struct.pack('<III', len(data), HEADER_SIZE+len(out), checksum(data)) + out


def _lz4_pack(data):
    # Standard raw LZ4 block, last five bytes literals and last match starts
    # at least twelve bytes before the end. No external package required.
    out = bytearray()
    seen = {}
    i = anchor = 0
    def extra(n):
        while n >= 255:
            out.append(255); n -= 255
        out.append(n)
    def sequence(lit, distance=None, length=0):
        m = length - 4 if distance is not None else 0
        out.append((min(len(lit), 15) << 4) | min(m, 15))
        if len(lit) >= 15: extra(len(lit)-15)
        out.extend(lit)
        if distance is not None:
            out.extend(struct.pack('<H', distance))
            if m >= 15: extra(m-15)
    while i <= len(data)-12:
        key = data[i:i+4]
        previous = seen.get(key, -65536)
        seen[key] = i
        if i-previous > 65535:
            i += 1; continue
        n = 4
        while i+n < len(data)-5 and data[previous+n] == data[i+n]: n += 1
        sequence(data[anchor:i], i-previous, n)
        for j in range(i+1, i+n): seen[data[j:j+4]] = j
        i += n; anchor = i
    sequence(data[anchor:])
    return bytes(out)


def _lz4_unpack(payload, size):
    i = 0; out = bytearray()
    def length(n):
        nonlocal i
        if n == 15:
            while True:
                if i >= len(payload): raise ValueError('truncated LZ4 length')
                b = payload[i]; i += 1; n += b
                if n > size: raise ValueError('LZ4 length overflow')
                if b != 255: break
        return n
    while i < len(payload):
        token = payload[i]; i += 1
        n = length(token >> 4)
        if n > len(payload)-i or n > size-len(out): raise ValueError('LZ4 literal overflow')
        out.extend(payload[i:i+n]); i += n
        if i == len(payload): return bytes(out)
        if i+2 > len(payload): raise ValueError('truncated LZ4 distance')
        d = struct.unpack_from('<H',payload,i)[0]; i += 2
        n = length(token & 15)+4
        if not 0 < d <= len(out) or n > size-len(out): raise ValueError('invalid LZ4 match')
        for _ in range(n): out.append(out[-d])
    raise ValueError('missing final LZ4 sequence')


def pack_kernel_image(data: bytes, method: str = 'lzss') -> bytes:
    if not 0 < len(data) <= MAX_OUTPUT: raise ValueError('invalid kernel image size')
    method = method.lower()
    if method == 'auto':
        return min((pack_kernel_image(data, name) for name in MAGICS), key=len)
    if method == 'lzss': return _pack_lzss(data)
    if method == 'deflate':
        c = zlib.compressobj(9, zlib.DEFLATED, -15)
        payload = c.compress(data) + c.flush()
    elif method == 'lzma': payload = lzma.compress(data, format=lzma.FORMAT_RAW, filters=LZMA_FILTERS)
    elif method == 'lz4': payload = _lz4_pack(data)
    else: raise ValueError(f'unknown compression method: {method}')
    return MAGICS[method] + struct.pack('<III', len(data), HEADER_SIZE+len(payload), checksum(data)) + payload


def packed_info(blob: bytes) -> PackedKernelInfo:
    if len(blob) < HEADER_SIZE or blob[:4] not in MAGICS.values():
        raise ValueError('invalid packed-kernel header')
    size, packed, _ = struct.unpack_from('<III', blob, 4)
    if not 0 < size <= MAX_OUTPUT or not HEADER_SIZE < packed <= len(blob):
        raise ValueError('invalid packed-kernel size')
    return PackedKernelInfo(size, packed, next(k for k,v in MAGICS.items() if v == blob[:4]))


def unpack_kernel_image(blob: bytes) -> bytes:
    info = packed_info(blob)
    end = info.packed_size
    if info.method != 'lzss':
        payload = blob[HEADER_SIZE:end]
        try:
            if info.method == 'lz4': out = _lz4_unpack(payload, info.unpacked_size)
            elif info.method == 'deflate':
                d = zlib.decompressobj(-15)
                out = d.decompress(payload, info.unpacked_size+1)
                if not d.eof or d.unused_data or d.unconsumed_tail: raise ValueError('invalid DEFLATE termination')
            else:
                d = lzma.LZMADecompressor(format=lzma.FORMAT_RAW, filters=LZMA_FILTERS)
                out = d.decompress(payload, max_length=info.unpacked_size+1)
                if not d.eof or d.unused_data: raise ValueError('invalid LZMA termination')
        except (zlib.error, lzma.LZMAError) as exc: raise ValueError('invalid compressed stream') from exc
        if len(out) != info.unpacked_size or checksum(out) != struct.unpack_from('<I', blob, 12)[0]:
            raise ValueError('kernel length or checksum mismatch')
        return bytes(out)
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
    p.add_argument('--method', type=str.lower, choices=METHODS, default='lzss')
    a = p.parse_args()
    raw = a.input.read_bytes()
    packed = pack_kernel_image(raw, a.method)
    if unpack_kernel_image(packed) != raw:
        raise SystemExit('verification failed')
    a.output.write_bytes(packed)
    print(f'{packed_info(packed).method.upper()}: {len(raw)} -> {len(packed)} bytes; verified')
