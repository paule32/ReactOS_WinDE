"""Decode the actual slow-path wire stream from the native worker.

Run python -B -m unittest -v test_stage283 on Linux. For one local QEMU
instance use python -B tests/test_stage283.py --guest (account 01 must be free).
The guest test opens and moves a window, then disconnects without saving.
"""
import _repo  # Set up project imports for direct test execution.
import asyncio
from collections import Counter
import os
from pathlib import Path
import signal
from struct import pack, unpack_from
import subprocess
import sys
import tempfile
import unittest

from test_stage278 import join, frame, keys, click, command, rle, server_data, ROOT
from tools.build_rdp278 import config, extract


def capability(kind, data):
    return pack('<HH',kind,len(data)+4)+data


def advertise(caps, version, mode):
    assert [caps[3][36+i] for i in (2,3,27)]==[1,1,1]
    if mode:
        support=bytearray(caps[3])
        for i in (2,3,27):
            support[36+i]=int(i==mode)
        caps[3]=bytes(support)
    if version==1:
        caps[4]=capability(4,bytes(24)+pack('<6H',128,512,128,2048,128,8192))
    else:
        caps[19]=capability(19,pack('<HBB5I',0,0,3,128,128,128,0,0)+bytes(12))
    caps[16]=capability(16,pack('<HH',254,32)*10 + pack('<4H',256,256,version+1,0))


class Surface:
    def __init__(self):
        self.rgb=bytearray(960000)
        self.bitmaps={}
        self.glyphs={}
        self.count=Counter()

    def rect(self,x,y,w,h,topdown):
        assert x+w<=800 and y+h<=600 and len(topdown)==w*h*2
        for j in range(h):
            pos=(800*(y+j)+x)*2
            self.rgb[pos:pos+2*w]=topdown[2*w*j:2*w*(j+1)]

    def bitmap(self,data,x,y,w,h,compressed=True):
        if compressed:
            data=rle(data,2*w*h,height=h)
        rows=[data[i:i+w*2] for i in range(0,len(data),w*2)]
        self.rect(x,y,w,h,b''.join(reversed(rows)))

    def secondary(self,kind,flags,d):
        self.count['define',kind]+=1
        if kind==3:
            if flags:
                assert flags>>8==1
                cache=flags&15
                index,bx,by,w,h=d[:5]
                bits=d[5:]
            else:
                cache,num,index,bx,by,w,h=unpack_from('<BB5H',d)
                assert num==1
                bits=d[12:]
            assert (bx,by,w,h,len(bits))==(0,0,8,16,16)
            self.glyphs[cache,index]=bits
        else:
            if kind==2:
                cache,pad,w,h,bpp,size,index=unpack_from('<5BHH',d)
                assert pad==0 and bpp==16 and flags==1024
                body=d[9:]
            else:
                assert kind==5 and flags&~7==0x420
                cache=flags&7
                w,h=d[:2]
                n=1+(d[2]>>6)
                size=int.from_bytes(d[2:2+n],'big')&((1<<(8*n-2))-1)
                index=d[2+n]
                body=d[3+n:]
            assert (w,h,len(body))==(32,16,size)
            self.bitmaps[cache,index]=body

    def update(self,pdu):
        assert pdu[14]==2
        d=pdu[18:]
        update,=unpack_from('<H',d)
        if update==1:
            _,n,x,y,r,b,w,h,bits,flags,size=unpack_from('<11H',d)
            assert (n,r,b,bits,size)==(1,x+w-1,y+h-1,16,len(d)-22)
            self.bitmap(d[22:],x,y,w,h,flags!=0)
            return
        assert update==0
        count,=unpack_from('<H',d,4)
        d=d[8:]
        for _ in range(count):
            if d[0]==3:
                size,flags,kind=unpack_from('<HHB',d,1)
                self.secondary(kind,flags,d[6:13+size])
                d=d[13+size:]
                continue
            assert d[0]==9
            kind=d[1]
            self.count['draw',kind]+=1
            if kind in (2,13):
                if kind==2:
                    assert d[2]==127
                    d=d[3:]
                else:
                    assert d[2:4]==bytes([255,1])
                    cache,=unpack_from('<H',d,4)
                    d=d[6:]
                x,y,w,h,rop,sx,sy=unpack_from('<4HBHH',d)
                assert rop==204
                d=d[13:]
                if kind==2:
                    source=b''.join(self.rgb[2*(800*j+sx):2*(800*j+sx+w)] for j in range(sy,sy+h))
                    self.rect(x,y,w,h,source)
                else:
                    index,=unpack_from('<H',d)
                    d=d[2:]
                    assert sx==sy==0
                    self.bitmap(self.bitmaps[cache,index],x,y,w,h)
            else:
                assert kind==27 and d[2:5]==bytes([255,63,56])
                cache,acc,inc,transparent=d[5:9]
                assert (acc,inc,transparent)==(51,8,0)
                fg,bg=d[9:11],d[12:14]
                x,y,n=unpack_from('<HHB',d,31)
                assert d[15:23]==d[23:31]==pack('<4H',x,y,x+8*n-1,y+15)
                for i,index in enumerate(d[36:36+n]):
                    bits=self.glyphs[cache,index]
                    self.rect(x+8*i,y,8,16,b''.join(fg if row&(128>>k) else bg
                              for row in bits for k in range(8)))
                d=d[36+n:]
        assert not d


def mouse(flag,x,y):
    return pack('<BBBHHH',4,9,32,flag,x,y)


async def compare(port,access,guest=False):
    lines=access.read_text().splitlines()
    expected=[]
    cases=[(0,0),(1,0),(2,0)]
    if not guest:
        cases.extend([(2,2),(2,3),(2,27)])
    for version,mode in cases:
        r,w=await asyncio.open_connection('127.0.0.1',port)
        try:
            await join(r,w,lines[0].split()[-1],(lambda caps: advertise(caps,version,mode)) if version else None)
            await frame(r)
            desktop=Surface()
            actions=[keys(lines[1].split()[-1]), *([click(280,581)]*4),
                     mouse(0x9000,150,76)+mouse(0x800,219,117)+mouse(0x1000,219,117),
                     mouse(0x9000,219,117)+mouse(0x800,150,76)+mouse(0x1000,150,76),
                     command(33,pack('<B3x4H',1,0,0,799,599))]
            sizes=[]
            for i,data in enumerate(actions):
                w.write(data)
                size=0
                while True:
                    try:
                        packet=await asyncio.wait_for(server_data(r),10 if not size else (.45 if guest else .12))
                    except asyncio.TimeoutError:
                        assert size,'no display update'
                        break
                    desktop.update(packet)
                    size+=len(packet)+15
                sizes.append(size)
                if version:
                    assert expected[i]==desktop.rgb, (version,i,'screen differs')
                else:
                    expected.append(bytes(desktop.rgb))
            if not version:
                baseline=sizes
            if version:
                c=desktop.count
                for feature,order in ((2,2),(3,13),(27,27)):
                    assert bool(c['draw',order])==(mode in (0,feature))
                if mode in (0,2):
                    assert c['draw',2]>=2 and sizes[5]<baseline[5]
                if mode in (0,3):
                    assert c['draw',13]>c['define',2 if version==1 else 5]>0
                if mode in (0,27):
                    assert c['define',3] and len(desktop.glyphs)>10
            print('Revision',version,'single capability',mode,'bytes',sizes,'orders',dict(desktop.count),flush=True)
        finally:
            w.close()
            await asyncio.sleep(.35 if guest else .02)


class Graphics283(unittest.TestCase):
    def test_orders(self):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)
            config(out,1)
            bear=extract(out)
            cc=['gcc','-O1','-no-pie']
            ide=out/'ide.o'
            subprocess.run([*cc,'-DAPP160_ROLE=17','-Dmain=main_user278','-c',
                            'src/tests/mdi240_host.c','-o',ide],cwd=ROOT,check=True)
            subprocess.run([*cc,'-DRDP278_TEST','-I'+tmp,'-I'+str(bear/'inc'),'-I'+str(bear/'src'),
                            'src/tests/rdp278_host.c',ide,'src/common/sha25675.c',
                            'src/userland/rdp278/server.c',*sorted((bear/'src').rglob('*.c')),
                            '-o',out/'host'],cwd=ROOT,check=True)
            with subprocess.Popen([out/'host'],stdout=subprocess.PIPE,start_new_session=True,
                                  cwd=ROOT/'examples/designer275') as host:
                try:
                    asyncio.run(compare(int(host.stdout.readline()),out/'access278.txt'))
                finally:
                    os.killpg(host.pid,signal.SIGTERM)


if __name__=='__main__':
    if sys.argv[1:]==['--guest']:
        asyncio.run(compare(13389,ROOT/'dist/shell54/rdp278/access278.txt',True))
    else:
        unittest.main()
