"""Generate original tiny tracker and PSID fixtures, no external music."""
from pathlib import Path
import struct

def mod_bytes():
    p=bytearray(1084+1024)
    p[:13]=b'ReactOS Audio'
    p[20:24]=b'Tone'
    struct.pack_into('>HBBHH',p,42,16,0,48,0,16)
    p[950]=1
    p[1080:1084]=b'M.K.'
    for row in range(0,64,8):
        for ch,period in enumerate((428,339,285,214)):
            at=1084+row*16+ch*4
            p[at:at+4]=bytes((period>>8,period&255,0x10,0))
    p.extend((i*16 if i<8 else (16-i)*16 if i<16 else -(i-16)*16 if i<24 else -(32-i)*16)&255 for i in range(32))
    return bytes(p)

def sid_bytes():
    code=bytearray()
    for register,value in [(0,0x25),(1,0x1d),(4,0x21),(5,0x02),(6,0xf0),(24,15)]:
        code.extend((0xa9,value,0x8d,register,0xd4))
    code.append(0x60)
    play=0x1000+len(code)
    code.extend((0xee,0x00,0xd4,0x60))
    h=bytearray(124)
    h[:4]=b'PSID'
    struct.pack_into('>7HI',h,4,2,124,0x1000,0x1000,play,1,1,0)
    h[22:35]=b'ReactOS Audio'
    h[54:64]=b'ReactOS DE'
    struct.pack_into('>H',h,118,0x28)
    return bytes(h+code)

def write_samples(folder):
    folder=Path(folder)
    folder.mkdir(parents=True,exist_ok=True)
    (folder/'DEMO190.MOD').write_bytes(mod_bytes())
    (folder/'DEMO190.SID').write_bytes(sid_bytes())
