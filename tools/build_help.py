"""Compile simple UTF-8 PO help topics; embed the original MO bytes in C.
External GNU msgfmt or your own compiler can supply help.mo instead.
This sample PO compiler intentionally accepts singular msgid/msgstr only.
"""
import argparse
import ast
import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
DEFAULT = ROOT / 'src/apps/dbase/help.mo'
MAX_MO = 40 * 1024

def compile_po(path):
    messages = {}; fields = {}; active = None
    def flush():
        nonlocal fields, active
        if fields:
            if set(fields) != {'msgid', 'msgstr'}:
                raise ValueError('incomplete PO message')
            if fields['msgid'] in messages:
                raise ValueError('duplicate msgid')
            messages[fields['msgid']] = fields['msgstr']
        fields = {}; active = None
    for n, line in enumerate(path.read_text(encoding='utf-8-sig').splitlines(), 1):
        line = line.strip()
        if not line:
            flush(); continue
        if line.startswith('#'):
            if line.startswith('#,') and 'fuzzy' in line:
                raise ValueError(f'line {n}: fuzzy entries not supported')
            continue
        if line.startswith('msgid ') or line.startswith('msgstr '):
            name, literal = line.split(None, 1)
            if name == 'msgid' and fields:
                flush()
            active = name
            if name in fields:
                raise ValueError(f'line {n}: duplicate {name}')
            fields[name] = ast.literal_eval(literal)
        elif line.startswith('"') and active:
            fields[active] += ast.literal_eval(line)
        else:
            raise ValueError(f'line {n}: unsupported PO syntax')
    flush()
    return make_mo(messages)

def make_mo(messages, endian='<'):
    pairs = sorted((k.encode('utf-8'), v.encode('utf-8')) for k,v in messages.items())
    n = len(pairs); off = 28+16*n; tables = []; payload = bytearray()
    for col in (0,1):
        for pair in pairs:
            b = pair[col]; tables.extend((len(b),off+len(payload))); payload.extend(b+b'\0')
    return struct.pack(endian+'7I',0x950412de,0,n,28,28+8*n,0,0)+struct.pack(endian+str(len(tables))+'I',*tables)+payload

def embed(path, output):
    path = Path(path)
    data = path.read_bytes() if path.is_file() else compile_po(path.with_suffix('.po'))
    if not 28 <= len(data) <= MAX_MO:
        raise ValueError(f'help.mo must be 28..{MAX_MO} bytes')
    output.write_text('/* Generated from original MO bytes. */\nstatic const u8 embedded_help[] = {\n'+''.join(' '+','.join(f'0x{x:02x}' for x in data[i:i+16])+',\n' for i in range(0,len(data),16))+'};\n', encoding='ascii')

if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('po',type=Path);p.add_argument('mo',type=Path);a=p.parse_args()
    data=compile_po(a.po)
    if len(data)>MAX_MO:raise ValueError('MO catalog exceeds embedded budget')
    a.mo.write_bytes(data); print(a.mo)
