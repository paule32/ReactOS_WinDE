"""Manifest parity, safe source analysis, backups, CLI, Qt viewer and build trace."""
import _repo  # Set up project imports for direct test execution.
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from tools.source_audit import audit, profile_roots, reports, render, CATEGORIES, ROOT
from tools.source_manifest import native_sources, supervisor_sources, shell_sources
from tools.source_cleanup import backup, clean_build, restore, unused
from tools.source_dependencies import inventory, graph

class Stage227(unittest.TestCase):
    @classmethod
    def setUpClass(cls):cls.data=audit(ROOT,{'stage':30,'native':True})
    def test_native_manifest_parity(self):
        for stage in (28,29,30):
            expected=[p for p in (ROOT/'src/native').glob('*.c') if stage>=30 or p.name not in ('console.c','console_net.c','ping_pe.c')]
            if stage==30:
                for folder in ('src/native/network','src/drivers/network','src/native/image','src/native/retro','src/drivers/audio'):expected+=list((ROOT/folder).glob('*.c'))
                expected += [p for p in (ROOT/'src/drivers/usb').glob('*.c') if p.name not in ('media.c','ehci.c','xhci.c')]
            self.assertEqual(native_sources(ROOT,stage),sorted(expected))
    def test_supervisor_manifest_parity(self):
        k=ROOT/'src/kernel/userland';n=ROOT/'src/native'
        for shell,usb in ((False,False),(True,False),(True,True)):
            expected=[*sorted(k.glob('*.c')),k/('boot/boot_shell.c' if shell else 'boot/boot_probe.c'),k/'context.S',n/'fat32.c',n/'ata_pio.c',n/'runtime.c']
            if shell:expected += [ROOT/'src/common/sha25675.c',k/'boot/pagefile.c',*[p for p in sorted((ROOT/'src/kernel/kmod').glob('*.c')) if p.name not in ('peloader.c','subsystem.c')]]
            if usb:expected += [ROOT/'src/drivers/usb'/name for name in ('uhci.c','hid_keyboard.c','storage.c','bulk.c','volume.c','drives.c','media.c','ehci.c','xhci.c','manager.c')]
            self.assertEqual(supervisor_sources(ROOT,shell,usb),expected)
    def test_pe_manifest_parity(self):
        from tools import build_shell54 as b
        seen=set()
        def fake(cmd,**kwargs):
            if '-c' in cmd:seen.add(Path(cmd[cmd.index('-c')+1]).resolve())
            for x in cmd:
                if x.startswith('/out:'):Path(x[5:]).write_bytes(b'')
        with tempfile.TemporaryDirectory() as d,patch.object(b,'pe_tools',return_value=(['cc'],['link'])),patch.object(b,'embed'),patch.object(b.subprocess,'run',side_effect=fake):b.build(out=d)
        self.assertEqual(seen,shell_sources(ROOT))
    def test_profiles(self):
        default=profile_roots(ROOT,{});self.assertNotIn('src/bootcodec/decode223.c',default);self.assertNotIn('src/drivers/usb/ehci.c',default)
        for method in ('lzma','deflate','lz4','auto'):self.assertIn('src/bootcodec/decode223.c',profile_roots(ROOT,{'pack_kernel':method}))
        self.assertIn('src/drivers/usb/ehci.c',profile_roots(ROOT,{'usb_boot':True}))
        self.assertIn('src/kernel/userland/boot/boot_probe.c',profile_roots(ROOT,{'userland_test':True}))
        self.assertNotIn('src/userland/dbasec/main.c',profile_roots(ROOT,{'legacy_textui':True}))
        for stage in range(1,31):self.assertTrue(profile_roots(ROOT,{'stage':stage}))
    def test_audit_partition(self):
        d=self.data;all_files=[p for v in d['categories'].values() for p in v];self.assertEqual(set(d['categories']),set(CATEGORIES));self.assertEqual(len(all_files),len(set(all_files)));self.assertEqual(sorted(all_files),inventory(ROOT));self.assertFalse(d['manifest_errors']);self.assertFalse(d['missing_registered']);self.assertFalse(d['unregistered']);self.assertIn('tools/printserver214.py',d['categories']['Host Tool']);self.assertIn('src/userland/netapps/'+'ftpsrv_multi'+'.c',d['categories']['Unknown']);self.assertFalse(d['categories']['Unused'])
    def test_static_graph(self):
        with tempfile.TemporaryDirectory() as d:
            r=Path(d);(r/'src').mkdir();(r/'tools').mkdir();(r/'src/a.c').write_text('#include "a.h"\n');(r/'src/a.h').write_text('#include "b.h"\n');(r/'src/b.h').write_text('');(r/'tools/helper.py').write_text('');(r/'main.py').write_text('from tools import helper\n')
            g,missing,amb=graph(r,inventory(r));self.assertEqual(g['src/a.c'],['src/a.h']);self.assertEqual(g['src/a.h'],['src/b.h']);self.assertIn('tools/helper.py',g['main.py']);self.assertFalse(missing)
    def test_new_c_file_not_compiled_and_strict_rejects(self):
        p=ROOT/'src/native/stage227_unregistered_fixture.c';self.assertFalse(p.exists())
        try:
            p.write_text('#error must not compile\n');self.assertNotIn(p,native_sources(ROOT,30));d=audit(ROOT);self.assertIn(p.relative_to(ROOT).as_posix(),d['unregistered']);self.assertNotIn(p.relative_to(ROOT).as_posix(),d['categories']['Unused'])
        finally:p.unlink(missing_ok=True)
    def test_confirmed_alias_cleanup(self):
        mapping=json.loads((ROOT/'docs/STAGE132_RENAMES.json').read_text());old,new=next((a,b) for a,b in mapping.items() if not (ROOT/a).exists() and (ROOT/b).is_file() and a.endswith('.h'))
        with tempfile.TemporaryDirectory() as d:
            r=Path(d)
            for folder in ('src','tools','manifests'):
                shutil.copytree(ROOT/folder,r/folder,ignore=shutil.ignore_patterns('__pycache__'))
            (r/'docs').mkdir();shutil.copy2(ROOT/'docs/STAGE132_RENAMES.json',r/'docs/STAGE132_RENAMES.json')
            for p in ROOT.glob('*.py'):shutil.copy2(p,r/p.name)
            (r/old).parent.mkdir(parents=True,exist_ok=True);shutil.copy2(r/new,r/old)
            paths,where=unused(r,True);self.assertIn(old,paths);self.assertFalse((r/old).exists());self.assertEqual((where/old).read_bytes(),(r/new).read_bytes());restore(r,where);self.assertTrue((r/old).exists())
    def test_backup_restore_and_clean_build(self):
        with tempfile.TemporaryDirectory() as d:
            r=Path(d);(r/'dist/native').mkdir(parents=True);(r/'dist/native/test.o').write_bytes(b'object');(r/'dist/native/disk.img').write_bytes(b'data');(r/'personal.img').write_bytes(b'personal');(r/'kernel.bin').write_bytes(b'kernel')
            paths,where=clean_build(r,True);self.assertEqual(set(paths),{'dist/native/test.o','kernel.bin'});self.assertTrue((r/'personal.img').exists());self.assertTrue((r/'dist/native/disk.img').exists());self.assertEqual(restore(r,where),2);self.assertEqual((r/'kernel.bin').read_bytes(),b'kernel');self.assertRaises(ValueError,restore,r,where)
    def test_reports(self):
        with tempfile.TemporaryDirectory() as d:
            out=reports(Path(d),self.data);self.assertEqual(json.loads((out/'source-audit.json').read_text())['counts'],self.data['counts']);self.assertIn('src/loader.asm',(out/'source-dependencies.json').read_text());self.assertIn('[Unknown]',render(self.data,'Unknown'));self.assertNotIn('[Active]',render(self.data,'Unknown'))
    def test_cli_no_nasm(self):
        result=subprocess.run([sys.executable,'build.py','--stage','30','--pack-kernel=lzma','--list-sources','--strict-sources'],cwd=ROOT,capture_output=True,text=True,check=True);self.assertIn('src/bootcodec/decode223.c',result.stdout)
    def test_trace(self):
        with tempfile.TemporaryDirectory() as d:
            code='from tools.build_report227 import start; import subprocess,sys; s=start(sys.argv[1],{}); subprocess.run([sys.executable,"-c","print(123)"],check=True); s["status"]="success"'
            subprocess.run([sys.executable,'-c',code,d],cwd=ROOT,check=True,capture_output=True);report=json.loads((Path(d)/'dist/reports/build-report.json').read_text());self.assertEqual(report['status'],'success');self.assertEqual(len(report['commands']),1)
    @unittest.skipUnless(importlib.util.find_spec('PyQt5'),'PyQt5 not installed')
    def test_qt_dialog(self):
        os.environ.setdefault('QT_QPA_PLATFORM','offscreen')
        from PyQt5.QtWidgets import QApplication,QPlainTextEdit
        from tools.analyse import CategoryDialog,MainWindow,OPTIONS
        app=QApplication.instance() or QApplication([]);dialog=CategoryDialog();self.assertEqual(set(dialog.buttons),set(OPTIONS));dialog.buttons['Unknown'].setChecked(True);self.assertEqual(dialog.category(),'Unknown');window=MainWindow();self.assertIsInstance(window.editor,QPlainTextEdit);self.assertTrue(window.editor.isReadOnly());window.show_result('analysis result','test');window.editor.selectAll();window.editor.copy();self.assertEqual(app.clipboard().text(),'analysis result');window.close()
if __name__=='__main__':unittest.main()
