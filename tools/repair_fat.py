"""Inspect two FAT32 mirrors of a stopped dedicated REDE image.

Default: read-only report. --output creates a separate image, never changes
or overwrites the input. This is mirror recovery, not a general FAT fsck.
"""
import argparse
from dataclasses import dataclass, field
import os
from pathlib import Path
import struct
import sys

MASK = 0x0fffffff
EOC = 0x0ffffff8
BAD = 0x0ffffff7


def u16(b, o):
    return struct.unpack_from('<H', b, o)[0]


def u32(b, o):
    return struct.unpack_from('<I', b, o)[0]


def read_at(f, offset, length):
    f.seek(offset)
    b = f.read(length)
    if len(b) != length:
        raise ValueError('truncated image')
    return b


@dataclass(frozen=True)
class Geometry:
    reserved: int
    spf: int
    data: int
    count: int
    spc: int
    root: int
    size: int
    media: int

    @classmethod
    def read(cls, f):
        b = read_at(f, 0, 512)
        size = os.fstat(f.fileno()).st_size
        if b[3:11] != b'REDE2026' or b[67:71] != b'EDER' or b[510:] != b'\x55\xaa':
            raise ValueError('not a dedicated REDE image')
        spc, res, nf, total, spf, root = b[13], u16(b,14), b[16], u32(b,32), u32(b,36), u32(b,44)
        if (u16(b,11) != 512 or spc not in (1,8) or nf != 2 or res != 32 or root != 2
                or u16(b,17) or u16(b,22) or u16(b,40) & 128 or u16(b,42)
                or not spf or total * 512 != size or total >= 2**28 or res + 2*spf >= total):
            raise ValueError('unsupported REDE geometry or FAT mirroring disabled')
        data = res + 2*spf
        count = (total-data)//spc
        if count < 65525 or count+2 > spf*128 or count >= 0x0ffffff5:
            raise ValueError('invalid FAT capacity')
        return cls(res, spf, data, count, spc, root, size, b[21])

    def fat_offset(self, number):
        return (self.reserved + (number-1)*self.spf)*512

    def cluster_offset(self, c):
        return (self.data+(c-2)*self.spc)*512

    @property
    def cb(self):
        return self.spc*512


@dataclass
class Report:
    number: int
    live: dict = field(default_factory=dict)
    files: int = 0
    dirs: int = 0
    allocated: int = 0
    orphan: int = 0
    errors: list = field(default_factory=list)

    @property
    def valid(self):
        return not self.errors

    def summary(self):
        status = 'OK (reachable chains)' if self.valid else 'INVALID'
        return (f'FAT {self.number}: {status}; files={self.files}, directories={self.dirs}, '
                f'reachable clusters={len(self.live)}, unreferenced allocated clusters={self.orphan}')


def entry(fat, c):
    return u32(fat,c*4) & MASK


def normalized(v):
    v &= MASK
    return MASK if v >= EOC else v


def inspect(f, g, fat, number):
    """Check every reachable chain, including nested directories, and FAT links.

    Accept overallocated files (an interrupted grow may leave extra clusters).
    Keep unreferenced allocations; do not salvage or free them automatically.
    """
    r = Report(number)
    if entry(fat,0) != (0x0fffff00 | g.media) or entry(fat,1) & 0x03ffffff != 0x03ffffff:
        r.errors.append('invalid reserved FAT entries 0/1')
    end = g.count+2
    for c in range(2,end):
        v = entry(fat,c)
        if v and v != BAD:
            r.allocated += 1
            if not (2 <= v < end or v >= EOC):
                if len(r.errors)<8:
                    r.errors.append(f'cluster {c}: invalid link 0x{v:08x}')

    def chain(start, owner):
        c = start
        result = []
        while True:
            if not 2 <= c < end:
                raise ValueError(f'{owner}: invalid cluster {c}')
            if c in r.live:
                raise ValueError(f'{owner}: cycle or cross-link at cluster {c}')
            v = entry(fat,c)
            if not (2 <= v < end or v >= EOC):
                raise ValueError(f'{owner}: cluster {c} has invalid/free/bad link 0x{v:08x}')
            # Directory-entry position identifies the owner even for duplicate names.
            r.live[c] = (owner, normalized(v))
            result.append(c)
            if v >= EOC:
                return result
            c = v

    try:
        todo = [(g.root,'root')]
        while todo:
            start, owner = todo.pop()
            clusters = chain(start,owner)
            r.dirs += 1
            stop = False
            for c in clusters:
                base = g.cluster_offset(c)
                block = read_at(f,base,g.cb)
                for i in range(0,g.cb,32):
                    e = block[i:i+32]
                    if e[0] == 0:
                        stop = True
                        break
                    if e[0] == 229 or e[11] == 15 or e[11] & 8 or e[:11] in (b'.          ',b'..         '):
                        continue
                    child = ((u16(e,20)<<16)|u16(e,26)) & MASK
                    name = e[:11].decode('ascii','replace').strip()
                    tag = f'{name}@{base+i:#x}'
                    if e[11] & 16:
                        todo.append((child,tag))
                    else:
                        r.files += 1
                        size = u32(e,28)
                        if not child and not size:
                            continue
                        ch = chain(child,tag)
                        if size > len(ch)*g.cb:
                            raise ValueError(f'{tag}: file size exceeds cluster chain capacity')
                if stop:
                    break
    except ValueError as exc:
        r.errors.append(str(exc))
    r.orphan = max(0,r.allocated-len(r.live))
    return r


def select(g, fats, reports, requested=None):
    """Auto-select only a clearly valid copy, or an allocation-preserving
    superset with identical reachable chains. Never guess conflicting chains.
    """
    if requested is not None:
        if not reports[requested-1].valid:
            raise ValueError(f'FAT {requested} failed structural checks; refusing repair')
        return requested, 'explicit source selection; file contents not authenticated'
    valid = [r.number for r in reports if r.valid]
    if len(valid)==1:
        return valid[0], 'only copy with valid reachable chains and FAT links'
    if not valid:
        raise ValueError('neither FAT passed validation; manual recovery required')
    if reports[0].live != reports[1].live:
        raise ValueError('both FATs plausible but reachable chains differ; inspect before choosing --source-fat')
    only_a = only_b = False
    for c in range(2,g.count+2):
        a,b = normalized(entry(fats[0],c)),normalized(entry(fats[1],c))
        if a==b:
            continue
        if not b and a:
            only_a=True
        elif not a and b:
            only_b=True
        else:
            raise ValueError('both FATs plausible but allocated links differ; inspect before choosing --source-fat')
    if only_a and only_b:
        raise ValueError('conflicting unreferenced allocations; inspect before choosing --source-fat')
    if only_a or only_b:
        return (1 if only_a else 2), 'identical reachable chains; preserves all allocations of both copies'
    # Differences confined to EOC encoding, reserved bits, or unused FAT padding.
    # For reserved status entry 1 prefer the more conservative (dirty/error) bits.
    a,b = entry(fats[0],1),entry(fats[1],1)
    if a!=b:
        if a & b == a:
            return 1, 'equivalent cluster links; preserves conservative status bits'
        if a & b == b:
            return 2, 'equivalent cluster links; preserves conservative status bits'
        raise ValueError('conflicting FAT status flags; inspect before choosing --source-fat')
    return 1, 'equivalent cluster links; only encoding/padding differs'


def read_mirrors(f,g):
    return [read_at(f,g.fat_offset(n),g.spf*512) for n in (1,2)]


def repair(image, output=None, source_fat=None, emit=print):
    """Return selected source number or None if inspection is ambiguous.

    All input access is read-only. Even on errors the source is unchanged.
    """
    with open(image,'rb') as src:
        g=Geometry.read(src)
        initial=os.fstat(src.fileno())
        fats=read_mirrors(src,g)
        sectors=sum(fats[0][i:i+512]!=fats[1][i:i+512] for i in range(0,len(fats[0]),512))
        entries=sum(u32(fats[0],i)!=u32(fats[1],i) for i in range(0,len(fats[0]),4))
        emit(f'FAT mirrors: {sectors} differing sectors, {entries} differing 32-bit entries')
        shown=0
        for c in range(len(fats[0])//4):
            a,b=u32(fats[0],4*c),u32(fats[1],4*c)
            if a!=b:
                emit(f'  entry {c}: FAT1=0x{a:08x}, FAT2=0x{b:08x}')
                shown+=1
                if shown==12:break
        reports=[inspect(src,g,fat,n) for n,fat in enumerate(fats,1)]
        for r in reports:
            emit(r.summary())
            for e in r.errors:
                emit('  '+e)
        try:
            number,reason=select(g,fats,reports,source_fat)
        except ValueError as exc:
            if output is not None or source_fat is not None:
                raise
            emit('No automatic repair: '+str(exc))
            return None
        emit(f'Selected FAT {number}: {reason}')
        if output is None:
            emit('Read-only check; no image modified.')
            return number
        output=Path(output)
        if Path(image).resolve()==output.resolve():
            raise ValueError('output must be a new file, not the input')
        # Exclusive output creation, no in-place modification. Copy in bounded
        # chunks; skip all-zero chunks when possible to preserve sparse images.
        with output.open('xb') as dst:
            try:
                src.seek(0)
                dst.truncate(g.size)
                remaining=g.size
                zero=bytes(1024*1024)
                while remaining:
                    data=src.read(min(len(zero),remaining))
                    if len(data)!=min(len(zero),remaining):
                        raise ValueError('source image changed during copy')
                    if data==zero[:len(data)]:
                        dst.seek(len(data),os.SEEK_CUR)
                    else:
                        dst.write(data)
                    remaining-=len(data)
                if (Geometry.read(src)!=g or read_mirrors(src,g)!=fats
                        or os.fstat(src.fileno()).st_mtime_ns!=initial.st_mtime_ns):
                    raise ValueError('source FAT changed during copy; stop QEMU first')
                for n in (1,2):
                    dst.seek(g.fat_offset(n))
                    dst.write(fats[number-1])
                dst.flush()
                os.fsync(dst.fileno())
                # Read back using a separate handle, validate actual output bytes.
                with output.open('rb') as verify:
                    gg=Geometry.read(verify)
                    pair=read_mirrors(verify,gg)
                    check=inspect(verify,gg,pair[0],1)
                    if gg!=g or pair!=[fats[number-1]]*2 or not check.valid or check.live!=reports[number-1].live:
                        raise ValueError('output verification failed')
            except BaseException:
                dst.close()
                output.unlink()
                raise
        emit(f'Repaired copy: {output} (original unchanged)')
        return number


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('image',type=Path)
    p.add_argument('--output',type=Path,help='create a NEW repaired image (never overwrite)')
    p.add_argument('--source-fat',type=int,choices=(1,2),help='explicitly choose a structurally valid FAT copy')
    a=p.parse_args()
    try:
        result=repair(a.image,a.output,a.source_fat)
        return 0 if result is not None else 2
    except (OSError,ValueError) as exc:
        print(f'ERROR: {exc}',file=sys.stderr)
        return 2


if __name__=='__main__':
    sys.exit(main())
