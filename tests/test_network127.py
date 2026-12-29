"""Stage127 integration of the real FTP client, server, socket owner and FAT32.
Host simulation: no QEMU or physical NIC required."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import subprocess, tempfile, shutil, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class Network127(unittest.TestCase):
    def test_integration(self):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d); flags=['gcc','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-fno-pie','-fno-builtin','-ffunction-sections','-fdata-sections']; objs=[]
            sources=[('tests/network127_host.c',[]),('tests/net127_owner.c',[]),('src/native/fat32.c',['-DREDE_DOS_HOST']),('tests/share122_fatmock.c',['-Dfat_date193=mock_fat_date193','-Dfat_visit253=mock_fat_visit253','-Dfat_seed250=mock_fat_seed250']),('src/common/sha25675.c',[]),('src/userland/ws2_32/ws2_32.c',[]),('src/userland/netapps/ftp.c',['-Dapp_entry=ftp_client127_entry']),('src/userland/netapps/ftpsrv.c',['-Dapp_entry=ftp_server127_entry']),('src/userland/netapps/netstat.c',['-Dapp_entry=netstat127_entry'])]+[(f'src/native/network/{name}',[]) for name in ('network.c','dns.c','net.c','net_dispatch.c')]
            for i,(src,extra) in enumerate(sources):
                o=out/f'{i}.o';subprocess.run(flags+extra+['-c',src,'-o',str(o)],cwd=ROOT,check=True);objs.append(str(o))
            exe=out/'net127';subprocess.run(['gcc','-no-pie','-Wl,--gc-sections',*objs,'-o',str(exe)],cwd=ROOT,check=True);subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
