#!/usr/bin/env python3
"""Small two-pass 6510 cross assembler for the Project 301 instruction subset.

Syntax: *= $C000 or .org $C000, labels with colon, ; comments,
hex $NN, decimal, binary %NN, immediate #, index ,X / ,Y.
Zero-page mode is chosen for numeric operands <=255 when supported;
labels use absolute mode except branches. No macros or expressions.
"""
import argparse
import re
from pathlib import Path

# Mode names: imp, imm, zp, zpx, zpy, abs, absx, absy, rel.
MODES = {
    'LDA': dict(imm=0xA9,zp=0xA5,zpx=0xB5,abs=0xAD,absx=0xBD,absy=0xB9),
    'LDX': dict(imm=0xA2,zp=0xA6,zpy=0xB6,abs=0xAE,absy=0xBE),
    'LDY': dict(imm=0xA0,zp=0xA4,zpx=0xB4,abs=0xAC,absx=0xBC),
    'STA': dict(zp=0x85,zpx=0x95,abs=0x8D,absx=0x9D,absy=0x99),
    'STX': dict(zp=0x86,zpy=0x96,abs=0x8E),
    'STY': dict(zp=0x84,zpx=0x94,abs=0x8C),
    'CMP': dict(imm=0xC9,zp=0xC5,abs=0xCD),
    'CPX': dict(imm=0xE0,zp=0xE4,abs=0xEC),
    'CPY': dict(imm=0xC0,zp=0xC4,abs=0xCC),
    'JMP': dict(abs=0x4C), 'JSR': dict(abs=0x20),
}
for name, op in zip('TAX TAY TXA TYA TSX TXS INX INY DEX DEY PHA PLA PHP PLP CLC SEC CLI SEI CLV CLD SED RTS NOP'.split(),
                    (0xAA,0xA8,0x8A,0x98,0xBA,0x9A,0xE8,0xC8,0xCA,0x88,0x48,0x68,0x08,0x28,0x18,0x38,0x58,0x78,0xB8,0xD8,0xF8,0x60,0xEA)):
    MODES[name] = dict(imp=op)
for name, op in zip('BPL BMI BVC BVS BCC BCS BNE BEQ'.split(), (0x10,0x30,0x50,0x70,0x90,0xB0,0xD0,0xF0)):
    MODES[name] = dict(rel=op)
SIZES = dict(imp=1,imm=2,zp=2,zpx=2,zpy=2,abs=3,absx=3,absy=3,rel=2)
LABEL = re.compile(r'[A-Z_][A-Z_0-9]*\Z')


def number(s):
    if s.startswith('$'): return int(s[1:],16)
    if s.startswith('%'): return int(s[1:],2)
    return int(s,10)


def assemble(source):
    origin = pc = None
    labels, instructions = {}, []
    for line_no, raw in enumerate(source.splitlines(),1):
        line = raw.split(';',1)[0].strip().upper()
        if not line: continue
        try:
            if line.startswith('.ORG ') or re.match(r'^\*\s*=',line):
                if origin is not None: raise ValueError('only one origin allowed')
                origin = pc = number(re.sub(r'^(?:\.ORG\s+|\*\s*=\s*)','',line))
                if not 0x0800 <= origin < 0xD000: raise ValueError('origin outside $0800-$CFFF')
                continue
            if pc is None: raise ValueError('missing origin')
            if ':' in line:
                label, line = (s.strip() for s in line.split(':',1))
                if not LABEL.fullmatch(label) or label in labels: raise ValueError('invalid or duplicate label')
                labels[label] = pc
                if not line: continue
            parts = line.split(None,1)
            name = parts[0]
            operand = re.sub(r'\s+','',parts[1]) if len(parts)>1 else ''
            if name not in MODES: raise ValueError('unsupported mnemonic '+name)
            modes = MODES[name]
            if not operand: mode = 'imp'
            elif 'rel' in modes: mode = 'rel'
            elif operand.startswith('#'): mode, operand = 'imm', operand[1:]
            else:
                suffix = ''
                if ',' in operand:
                    operand, suffix = operand.split(',',1)
                    if suffix not in ('X','Y'): raise ValueError('invalid index')
                    suffix = suffix.lower()
                mode = 'abs'+suffix
                try: n = number(operand)
                except ValueError: n = None
                if n is not None and 0 <= n <= 255 and 'zp'+suffix in modes: mode = 'zp'+suffix
            if mode not in modes: raise ValueError('unsupported addressing mode '+mode)
            instructions.append((line_no,pc,modes[mode],mode,operand))
            pc += SIZES[mode]
            if pc>0xD000: raise ValueError('program exceeds RAM range')
        except ValueError as exc:
            raise ValueError(f'line {line_no}: {exc}') from exc
    if origin is None or not instructions: raise ValueError('empty program')
    result=bytearray()
    for line_no, pc, op, mode, operand in instructions:
        try:
            result.append(op)
            size=SIZES[mode]-1
            if not size: continue
            value=labels[operand] if operand in labels else number(operand)
            if mode=='rel':
                if not 0<=value<=65535: raise ValueError('invalid branch target')
                value-=pc+2
                if not -128<=value<=127: raise ValueError('branch out of range')
                value &= 255
            if not 0<=value<1<<(8*size): raise ValueError('operand out of range')
            result.extend(value.to_bytes(size,'little'))
        except ValueError as exc:
            raise ValueError(f'line {line_no}: {exc}') from exc
    return origin,bytes(result)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('-o','--output',type=Path,help='output base name, without extension')
    args=parser.parse_args()
    base=args.output or args.source.with_suffix('')
    try:
        address,code=assemble(args.source.read_text(encoding='utf-8-sig'))
    except (ValueError,OSError) as exc: parser.error(str(exc))
    # Match the guest's existing bounded PRG buffer (see c64_prg186.inc).
    if len(code)>128*85+2: parser.error("program exceeds guest PRG capacity")
    prg=address.to_bytes(2,'little')+code
    Path(str(base)+'.bin').write_bytes(code)
    Path(str(base)+'.prg').write_bytes(prg)
    print(f'${address:04X}: {len(code)} bytes | {base}.bin / {base}.prg')

if __name__=='__main__': main()
