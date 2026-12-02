"""Import a host file into a stopped REDE FAT32 image, without replacing files
by default. Explicit --replace-ping is limited to PING.EXE.
Short uppercase root names only. Do not use while QEMU has the image open.
"""
import argparse, os, struct, time
from pathlib import Path

def short_name(name):
    p=name.upper().split('.')
    if len(p)>2 or not 1<=len(p[0])<=8 or (len(p)==2 and not 1<=len(p[1])<=3):
        raise ValueError('8.3 name required')
    if any(c not in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-' for s in p for c in s):
        raise ValueError('unsupported short name character')
    return (p[0].ljust(8)+(p[1] if len(p)==2 else '').ljust(3)).encode('ascii')

def import_root(image, source, name, replace_ping=False):
    name=short_name(name); source=Path(source); stat=source.stat(); size=stat.st_size
    if replace_ping and name!=b'PING    EXE': raise ValueError('replacement allowed only for PING.EXE')
    if size>0xffffffff: raise ValueError('FAT32 file too large')
    with open(image,'r+b') as f, source.open('rb') as src:
        boot=f.read(512)
        if len(boot)!=512 or boot[3:11]!=b'REDE2026' or boot[67:71]!=b'EDER' or boot[510:]!=b'\x55\xaa':
            raise ValueError('not a dedicated REDE image')
        spc=boot[13]; res=struct.unpack_from('<H',boot,14)[0]; nf=boot[16]; total=struct.unpack_from('<I',boot,32)[0]; spf=struct.unpack_from('<I',boot,36)[0]; root=struct.unpack_from('<I',boot,44)[0]
        if spc not in (1,8) or nf!=2 or res!=32 or root!=2 or not spf or total*512!=os.fstat(f.fileno()).st_size: raise ValueError('unsupported geometry')
        data=res+nf*spf; count=(total-data)//spc; cb=spc*512
        if count<65525 or count+2>spf*128: raise ValueError('invalid FAT capacity')
        f.seek(res*512); fat=bytearray(f.read(spf*512)); mirror=f.read(spf*512)
        if len(fat)!=spf*512 or len(mirror)!=spf*512: raise ValueError('truncated FAT')
        if fat!=mirror: raise ValueError('FAT mirrors differ. Stop QEMU and run: python tools/repair_fat.py IMAGE (read-only diagnosis). Do not overwrite the original image.')
        def nxt(c): return struct.unpack_from('<I',fat,c*4)[0]&0xfffffff
        def offset(c): return (data+(c-2)*spc)*512
        slot=None; existing=None; c=root; seen=set(); end=False
        while 2<=c<count+2 and c not in seen:
            seen.add(c); f.seek(offset(c)); block=f.read(cb)
            for i in range(0,cb,32):
                e=block[i:i+32]
                if not e[0]:
                    if slot is None: slot=(offset(c)+i, True)
                    end=True; break
                if e[0]==229:
                    if slot is None: slot=(offset(c)+i,False)
                elif e[:11]==name and e[11]!=15:
                    if not replace_ping or e[11]&0x18 or existing is not None: raise FileExistsError(name)
                    existing=(offset(c)+i,e)
            if end: break
            c=nxt(c)
            if c>=0xffffff8: break
        old_chain=[]
        if existing:
            pos,e=existing; slot=(pos,False)
            c=struct.unpack_from('<H',e,20)[0]<<16|struct.unpack_from('<H',e,26)[0]
            old_size=struct.unpack_from('<I',e,28)[0];old_need=(old_size+cb-1)//cb
            # Refuse to replace an already inconsistent directory entry/chain.
            if old_need>count or (old_need==0 and c!=0): raise ValueError('invalid old PING.EXE chain')
            visited=set()
            for i in range(old_need):
                if c<2 or c>=count+2 or c in seen or c in visited: raise ValueError('invalid old PING.EXE chain')
                visited.add(c);old_chain.append(c);c=nxt(c)
            if old_need and c<0xffffff8: raise ValueError('invalid old PING.EXE end of chain')
        if slot is None: raise ValueError('root directory full; use guest FAT allocation')
        need=(size+cb-1)//cb; free=[]
        for c in range(2,count+2):
            if len(free)==need: break
            if not nxt(c): free.append(c)
        if len(free)!=need: raise OSError('disk full')
        for i,c in enumerate(free):
            b=src.read(cb); expected=min(cb,size-i*cb)
            if len(b)!=expected: raise OSError('source changed')
            f.seek(offset(c)); f.write(b.ljust(cb,b'\0'))
            old=struct.unpack_from('<I',fat,c*4)[0]
            struct.pack_into('<I',fat,c*4,(old&0xf0000000)|(free[i+1] if i+1<len(free) else 0xfffffff))
        f.flush(); os.fsync(f.fileno())
        for k in range(nf): f.seek((res+k*spf)*512); f.write(fat)
        f.flush(); os.fsync(f.fileno())
        e=bytearray(32); e[:11]=name; e[11]=32; first=free[0] if free else 0
        # FAT timestamps are local wall-clock values; zero denotes unknown/out of range.
        try:
            t=time.localtime(stat.st_mtime)
            if 1980<=t.tm_year<=2107:
                date=(t.tm_year-1980)<<9|t.tm_mon<<5|t.tm_mday
                clock=t.tm_hour<<11|t.tm_min<<5|t.tm_sec//2
                struct.pack_into('<HH',e,22,clock,date)
        except (OverflowError, OSError, ValueError):
            pass
        struct.pack_into('<H',e,20,first>>16);struct.pack_into('<H',e,26,first&65535);struct.pack_into('<I',e,28,size)
        f.seek(slot[0]);f.write(e);f.flush();os.fsync(f.fileno())
        # Only release the old allocation after the new entry is durable.
        # An interrupted upgrade can leak clusters, but never deliberately
        # replaces the old file's data in place.
        if old_chain:
            for c in old_chain:
                old=struct.unpack_from('<I',fat,c*4)[0]
                struct.pack_into('<I',fat,c*4,old&0xf0000000)
            for k in range(nf): f.seek((res+k*spf)*512);f.write(fat)
            f.flush();os.fsync(f.fileno())

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('image',type=Path);p.add_argument('source',type=Path);p.add_argument('--name',default='FONT.TTF');p.add_argument('--replace-ping',action='store_true',help='explicitly replace root PING.EXE only');a=p.parse_args();import_root(a.image,a.source,a.name,a.replace_ping)
