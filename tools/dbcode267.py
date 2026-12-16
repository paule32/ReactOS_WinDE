"""Inspect a DBRUN v1 file without executing it or opening its sources."""
import argparse
from pathlib import Path
import struct
import sys

HEADER = struct.Struct('<24I16s16s')
INSTRUCTION = struct.Struct('<B6I')
INPUT = struct.Struct('<256sII')
NAMES = ('INVALID NEW CALL PRINT LITERAL RESERVED5 TRY THROW CATCH ASSIGN NUMBER '
         'VAR RESERVED12 ADD SUB MUL DIV NEG CLASS METHOD SET RESERVED21 BIND DECLARE '
         'PROPERTY LOCAL IF JUMP EQ NE LT LE GT GE PROC_CALL PROC INVOKE RETURN '
         'BREAK PRINT_MORE PRINTER DO NOT AND XOR OR').split()


def fnv(buf):
    h = 2166136261
    for v in buf:
        h = ((h ^ v) * 16777619) & 0xffffffff
    return h


def string(buf):
    return buf.partition(b'\0')[0].decode('utf-8', 'replace')


def inspect(buf, listing=False, previous=None):
    if len(buf) < HEADER.size:
        raise ValueError('Header unvollständig')
    (magic, fmt, compiler, target, total, code, data, entry, init, deps,
     count, size, scopes, classes, methods, modules, files, lines, maps,
     messages, inputs, flags, checksum, alternate, day, clock) = HEADER.unpack_from(buf)
    if magic != 0x19790802 or fmt != 1 or compiler != 267 or target not in (1, 2):
        raise ValueError('Unbekanntes Format oder Zielsystem')
    if previous and (alternate or previous == target):
        raise ValueError('Ungültige Kombination der Zielsysteme')
    extent = alternate or total
    aux = (4*scopes + 152*classes + 544*methods + 784*modules +
           256*files + (8 if target == 1 else 12)*maps + 268*messages)
    if (total != len(buf) or code != HEADER.size or data != code + count*INSTRUCTION.size
            or not code <= entry <= data or (entry-code) % INSTRUCTION.size
            or init != data + size or deps != init + aux or deps + INPUT.size*inputs != extent
            or flags > 1 or extent > total or not modules or not size or buf[data]):
        raise ValueError('Ungültige Bereichsgrenzen')
    if fnv(buf[:88]) ^ fnv(buf[92:extent]) != checksum:
        raise ValueError('Prüfsumme stimmt nicht')
    print(f'0x{magic:08X}   v{fmt}   Build {compiler}   {("DOS32", "WIN32")[target-1]}')
    print(f'{string(day)} {string(clock)}   {extent} Bytes   {count} Befehle')
    print(f'Code 0x{code:X}   Entry 0x{entry:X}   Data 0x{data:X}   Init 0x{init:X}')
    print(f'{classes} Klassen   {methods} Routinen   {modules} Module   {lines} Zeilen')
    for pos in range(deps, extent, INPUT.size):
        path, n, digest = INPUT.unpack_from(buf, pos)
        print(f'{digest:08x}  {n:10}  {string(path)}')
    if flags:
        print('Beim nächsten F2 neu übersetzen')
    if listing:
        print('   Offset  Befehl           Zeile          A          B          C          D      Scope')
        for pos in range(code, data, INSTRUCTION.size):
            op, line, *args = INSTRUCTION.unpack_from(buf, pos)
            if not 0 < op < len(NAMES) or op in (5, 12, 21):
                raise ValueError(f'Ungültiger Opcode bei 0x{pos:X}')
            mark = '>' if pos == entry else ' '
            print(f'{mark}{pos:08x}  {NAMES[op]:13} {line:8}', *(f'{x:10d}' for x in args))
    if alternate:
        inspect(buf[alternate:], listing, target)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('file', type=Path)
    parser.add_argument('--list', action='store_true', help='Alle Anweisungen auflisten')
    args = parser.parse_args()
    try:
        inspect(memoryview(args.file.read_bytes()), args.list)
    except (OSError, ValueError, struct.error) as error:
        sys.exit(str(error))
