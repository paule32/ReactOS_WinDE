"""Stage127 integration of the real FTP client, server, socket owner and FAT32.
Host simulation: no QEMU or physical NIC required."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import subprocess, tempfile, shutil, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class Network127(unittest.TestCase):
    def test_integration(self):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d); flags=['gcc','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-fno-pie','-fno-builtin','-ffunction-sections','-fdata-sections']; objs=[]
            sources=[('tests/network127_host.c',[]),('tests/net127_owner.c',[]),('tests/share122_fatmock.c',[]),('src/common/sha25675.c',[]),('src/userland/ws2_32/ws2_32.c',[]),('src/userland/netapps/ftp.c',['-Dapp_entry=ftp_client127_entry']),('src/userland/netapps/ftpsrv.c',['-Dapp_entry=ftp_server127_entry']),('src/userland/netapps/netstat.c',['-Dapp_entry=netstat127_entry'])]+[(f'src/native/network/{name}',[]) for name in ('network.c','dns.c','net.c','net_dispatch.c')]
            for i,(src,extra) in enumerate(sources):
                o=out/f'{i}.o';subprocess.run(flags+extra+['-c',src,'-o',str(o)],cwd=ROOT,check=True);objs.append(str(o))
            exe=out/'net127';subprocess.run(['gcc','-no-pie','-Wl,--gc-sections',*objs,'-o',str(exe)],cwd=ROOT,check=True);subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
