"""Stage 170: independent IPCONFIG PE32 files and actual ISO/hash/loader checks."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import hashlib, shutil, struct, subprocess, tempfile, unittest
from build_iso import stage_win32_apps
from tools.build_shell54 import NET_IMAGES232, NET_DIRS232
from tools.build_shell54 import GRAPH_APPS, GRAPH_IPCONFIG
from tools.net_manifest70 import header
from test_iso55 import BLOCK, both, record, directory
ROOT=Path(__file__).resolve().parents[1]
PE=ROOT/'dist/shell54'
K=ROOT/'src/kernel/userland'

def ipconfig_iso(tamper=False):
    """Nested directories and exact, real PE binaries in a primary ISO."""
    payloads={name:(PE/name).read_bytes() for name in ('IPCONFIG.EXE','GIPCFG.EXE','KERNEL32.DLL','WS2_32.DLL','CABINET.DLL')}
    if tamper:
        payloads['IPCONFIG.EXE'],payloads['GIPCFG.EXE']=payloads['GIPCFG.EXE'],payloads['IPCONFIG.EXE']
    root,dbase,win,apps,net=21,22,23,24,25
    first=26;ext={}
    for name,data in payloads.items():
        ext[name]=first;first+=(len(data)+BLOCK-1)//BLOCK
    image=bytearray(first*BLOCK)
    def put(lba,data):image[lba*BLOCK:lba*BLOCK+len(data)]=data
    def desc(kind):
        v=bytearray(BLOCK);v[:7]=bytes([kind])+b'CD001\1';return v
    p=desc(1);p[80:88]=both(first);p[120:124]=both(1,2);p[124:128]=both(1,2);p[128:132]=both(BLOCK,2);p[156:190]=record(b'\0',root,BLOCK,2);p[881]=1
    put(16,p);put(17,desc(255))
    def dr(lba,parent,*entries):put(lba,directory([record(b'\0',lba,BLOCK,2),record(b'\1',parent,BLOCK,2),*entries]))
    dr(root,root,record(b'DBASE',dbase,BLOCK,2),record(b'WIN32',win,BLOCK,2))
    dr(dbase,root,record(b'NET',apps,BLOCK,2),*[record((n+';1').encode(),ext[n],len(payloads[n])) for n in ('KERNEL32.DLL','WS2_32.DLL','CABINET.DLL')])
    dr(apps,dbase,record(b'IPCONFIG.EXE;1',ext['IPCONFIG.EXE'],len(payloads['IPCONFIG.EXE'])))
    dr(win,root,record(b'NET',net,BLOCK,2))
    dr(net,win,record(b'IPCONFIG.EXE;1',ext['GIPCFG.EXE'],len(payloads['GIPCFG.EXE'])))
    for n,data in payloads.items():put(ext[n],data)
    return image


class Stage170(unittest.TestCase):
    def test_iso_staging(self):
        files={name:name.encode() for row in NET_IMAGES232.values() for name in row}
        files.update({internal:internal.encode() for internal,_,_,_ in GRAPH_APPS})
        files.update({'PING.EXE':b'ping','IPCONFIG.EXE':b'text PE',GRAPH_IPCONFIG:b'graph PE','FTP.EXE':b'ftp'})
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);stage_win32_apps(p,files)
            self.assertEqual((p/'WIN32/NET/IPCONFIG.EXE').read_bytes(),b'graph PE')
            self.assertEqual((p/'DBASE/NET/IPCONFIG.EXE').read_bytes(),b'text PE')
            self.assertNotIn(GRAPH_IPCONFIG,files)
    def test_no_missing_variant(self):
        for name in ('IPCONFIG.EXE',GRAPH_IPCONFIG):
            files={name:name.encode() for row in NET_IMAGES232.values() for name in row}
            files.update({internal:internal.encode() for internal,_,_,_ in GRAPH_APPS})
            del files[name]
            with tempfile.TemporaryDirectory() as d,self.assertRaises(ValueError):
                stage_win32_apps(Path(d),files)
    def test_dispatch(self):
        net=(K/'boot/netapps.inc').read_text();editor=(K/'boot/editor159.inc').read_text()
        self.assertIn('net_prefix232[environment]', net)
        self.assertIn('tool->packed[0]', net)
        self.assertIn('p->space, NET_WIN232, &r',editor)
    @unittest.skipUnless((PE/GRAPH_IPCONFIG).is_file() and shutil.which('gcc'),'PE build and GCC required')
    def test_real_pe_and_iso_loader(self):
        blobs=[(PE/n).read_bytes() for n in ('IPCONFIG.EXE',GRAPH_IPCONFIG)]
        self.assertNotEqual(hashlib.sha256(blobs[0]).digest(),hashlib.sha256(blobs[1]).digest())
        for data,base in zip(blobs,(0x63100000,0x63e00000)):
            off=struct.unpack_from('<I',data,60)[0];self.assertEqual(data[off:off+4],b'PE\0\0')
            self.assertEqual(struct.unpack_from('<H',data,off+4)[0],0x14c)
            self.assertEqual(struct.unpack_from('<H',data,off+24)[0],0x10b)
            self.assertEqual(struct.unpack_from('<I',data,off+24+28)[0],base)
            self.assertEqual(struct.unpack_from('<H',data,off+24+68)[0],3)
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'net_hashes70.h').write_text(header(PE))
            (p/'image.inc').write_text((K/'boot/netapps.inc').read_text().split('/* One cooperative foreground',1)[0])
            (p/'good.iso').write_bytes(ipconfig_iso());(p/'bad.iso').write_bytes(ipconfig_iso(True))
            exe=p/'loader'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(p),'-I',str(K),str(ROOT/'src/tests/ipconfig170_iso_host.c'),*map(str,sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),str(ROOT/'src/common/sha25675.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe),str(p/'good.iso'),str(p/'bad.iso')],check=True)
if __name__=='__main__':unittest.main()
