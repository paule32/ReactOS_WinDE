"""Dynamic standalone EXEC: actual unregistered PE fixtures and manifest isolation."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import hashlib, shutil, subprocess, tempfile, unittest
from tools import net_manifest70 as manifest
ROOT=Path(__file__).resolve().parents[1]

class Project289(unittest.TestCase):
    @unittest.skipUnless(all(shutil.which(x) for x in ('gcc','clang','lld-link')), 'host compiler/linker required')
    def test_unregistered_pe(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);source=p/'new.S';obj=p/'new.obj'
            source.write_text('.intel_syntax noprefix\n.text\n.globl _start\n_start:\n mov eax, OFFSET FLAT:_value\n mov eax,[eax]\n ret\n.data\n_value: .long 1234567\n'.replace('OFFSET FLAT:', 'offset '))
            subprocess.run(['clang','--target=i686-pc-windows-msvc','-c',str(source),'-o',str(obj)],check=True)
            fixtures=[]
            for i,(base,sub,fixed) in enumerate(((0x45000000,'console',True),(0x46000000,'windows',True),(0x400000,'console',False))):
                f=p/f'NEW{i}.EXE';fixtures.append(f)
                subprocess.run(['lld-link','/entry:start','/machine:x86','/nodefaultlib','/safeseh:no','/subsystem:'+sub,'/base:'+hex(base),'/fixed' if fixed else '/dynamicbase','/out:'+str(f),str(obj)],check=True)
            from tools.pack_pe120 import pack_full299
            for f in fixtures[:]:
                packed=p/('P_'+f.name);packed.write_bytes(pack_full299(f.read_bytes()));fixtures.append(packed)
            k=ROOT/'src/kernel/userland';exe=p/'host'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/dos21_288_host.c'),*map(str,sorted(k.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe),*map(str,fixtures)],check=True)
    def test_kernel32_iso_namespaces(self):
        from build_iso import stage_win32_apps
        from tools.build_shell54 import GUI_KERNEL386
        with tempfile.TemporaryDirectory() as tmp:
            tree=Path(tmp)
            files={name:name.encode() for name in manifest.NET_NAMES}
            files['KERNEL32.DLL']=b'dBASE kernel'
            gui=files[GUI_KERNEL386]
            stage_win32_apps(tree,files)
            self.assertEqual((tree/'WIN32/KERNEL32.DLL').read_bytes(),gui)
            self.assertEqual(files['KERNEL32.DLL'],b'dBASE kernel')
            self.assertNotIn(GUI_KERNEL386,files)

    def test_standalone_not_in_kernel_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            for name in ('KERNEL32.DLL','TVISION.DLL',*manifest.NET_NAMES,*manifest.DOS21_IMAGES386):
                (p/name).write_bytes(b'MZ'+name.encode().ljust(62,b'0'))
            trusted=manifest.files(p)
            kernel=b''.join(hashlib.sha256(data).digest() for data in trusted.values())
            head=manifest.header(p)
            for name in manifest.DOS21_IMAGES386:
                self.assertNotIn(name,head)
                self.assertNotIn(name,trusted)
                (p/name).write_bytes(b'MZ'+b'changed sample'.ljust(62,b'1'))
                self.assertIn(name,manifest.verify_kernel(p,kernel))
            (p/'KERNEL32.DLL').write_bytes(b'MZ'+b'x'*62)
            with self.assertRaises(ValueError):manifest.verify_kernel(p,kernel)

if __name__=='__main__':unittest.main()
