"""Build-time binding of the ISO-only boot image to its separate PE files.

This is metadata, not an embedded PE bundle. The kernel reads PE files from
ISO9660, while the ISO builder uses the hashes to reject stale build outputs.
"""
import hashlib
import struct
from pathlib import Path
from tools.shell_bundle54 import NAMES, packed_name

MAGIC = b'SI55'
HEADER = struct.Struct('<4sII')
ENTRY = struct.Struct('<12sI32s')
SIZE = HEADER.size + len(NAMES) * ENTRY.size
MAX_FILE = 1024 * 1024


def _files(directory):
    files = {}
    for name in NAMES:
        data = (Path(directory) / name).read_bytes()
        if not 64 <= len(data) <= MAX_FILE or data[:2] != b'MZ':
            raise ValueError(f'Invalid or oversized PE image: {name}')
        files[name] = data
    return files


def build_manifest(directory):
    files = _files(directory)
    return HEADER.pack(MAGIC, SIZE, len(NAMES)) + b''.join(
        ENTRY.pack(packed_name(name), len(data), hashlib.sha256(data).digest())
        for name, data in files.items())


def verify_manifest(manifest, directory):
    if len(manifest) < SIZE or HEADER.unpack_from(manifest) != (MAGIC, SIZE, len(NAMES)):
        raise ValueError('Missing ISO-only PE manifest; rebuild with --iso-only')
    files = _files(directory)
    for index, (name, data) in enumerate(files.items()):
        if ENTRY.unpack_from(manifest, HEADER.size + index * ENTRY.size) != (
                packed_name(name), len(data), hashlib.sha256(data).digest()):
            raise ValueError(f'Stale ISO-only PE image: {name}; rebuild with --iso-only')
    return files
