"""Stage 160 Fix 1: provenance and transactional ISO publication.
The xorriso boundary is mocked for failure-path tests; no BIOS is emulated.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
from hashlib import sha256
import sys
import runpy
import random
import struct
import shutil
import platform
import tempfile
import unittest
from unittest.mock import patch
import subprocess
import build_iso
from amiga_asset import SIGNATURE
from boot_layout import (
    C64_ROM_BYTES, FLOPPY_BYTES, KERNEL_BASE_30, KERNEL_LBA, SECTOR_BYTES,
    TEXTUI_OFFSET, amiga_png_lba, bootcodec223_lba, c64_rom_lba, native_lba, kernel_disk_bytes,
    pad_kernel, shell_bundle_lba,
)
from make_pe import make_pe
from native_layout119 import CODE_BYTES, CODE_END, META_MAGIC, META_OFFSET
from tools.pack_kernel import checksum, pack_kernel_image
from tools.pack_pe120 import pack_full299
from tools.shell_bundle54 import RECOVERY235, build_bundle
from tools.build_shell54 import DOS21_IMAGES386, NET_NAMES
from tools.net_manifest70 import header as network_header
from tools.build_stamp160 import (source_digest, finish, verify, invalidate,
                                 stamp_path, RELEASE, KERNEL_MARKER)

ROOT = Path(__file__).resolve().parents[1]


class BootProvenance160(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'src').mkdir()
        self.source = self.root / 'src/kernel.asm'
        self.source.write_text('kernel version 1')
        self.image = self.root / 'reactos-de-stage1.img'
        self.image.write_bytes(bytes(510) + b'\x55\xaa' + bytes(1474560-512))
        self.output = self.root / 'dist/reactos-de-stage1.iso'
        self.output.parent.mkdir()
        self.output.write_bytes(b'old ISO')
        self.env = patch.dict('os.environ', {'REDE_FONT_DIR':'', 'REDE_START_ICON_DIR':''})
        self.env.start()
        self.addCleanup(self.env.stop)

    def seal(self):
        return finish(self.root, self.image, source_digest(self.root))

    def test_missing_and_invalidated_stamp(self):
        with self.assertRaisesRegex(ValueError, 'Stale or incomplete'):
            verify(self.root, self.image)
        record = self.seal()
        self.assertEqual(verify(self.root, self.image), record)
        invalidate(self.image)
        self.assertTrue(self.image.exists())
        self.assertFalse(stamp_path(self.image).exists())
        with self.assertRaisesRegex(ValueError, 'Stale or incomplete'):
            verify(self.root, self.image)

    def test_source_change(self):
        self.seal()
        self.source.write_text('kernel version 2')
        with self.assertRaisesRegex(ValueError, 'source inputs changed'):
            verify(self.root, self.image)

    def test_tampered_boot_image(self):
        self.seal()
        self.image.write_bytes(b'old image')
        with self.assertRaisesRegex(ValueError, 'boot image changed'):
            verify(self.root, self.image)

    def test_inputs_change_during_build(self):
        fingerprint = source_digest(self.root)
        self.source.write_text('changed')
        with self.assertRaisesRegex(ValueError, 'changed during compilation'):
            finish(self.root, self.image, fingerprint)
        self.assertFalse(stamp_path(self.image).exists())

    def test_generated_python_cache_does_not_invalidate(self):
        self.seal()
        cache = self.root / 'src/__pycache__'
        cache.mkdir()
        (cache / 'x.pyc').write_bytes(b'cache')
        self.assertEqual(verify(self.root, self.image)['release'], RELEASE)

    def package(self, mode='ok', rebuild=False):
        # Simulate the external commands while exercising actual staging and
        # publish logic, including boot image read-back and old-ISO retention.
        self.calls = []
        captured = {}
        def command(args, cwd=None, check=False):
            self.calls.append(args)
            if args[0] == sys.executable:
                if mode == 'build-fail':
                    invalidate(self.image)
                    raise subprocess.CalledProcessError(1, args)
                self.seal()
            elif '-as' in args:
                if mode == 'mkisofs-fail':
                    raise subprocess.CalledProcessError(1, args)
                tree = Path(cwd) / args[-1]
                captured['/BOOT.IMG'] = (tree / 'boot.img').read_bytes()
                captured['/BUILD.ID'] = (tree / 'BUILD.ID').read_bytes()
                (Path(cwd) / args[args.index('-o')+1]).write_bytes(b'new ISO candidate')
            elif '-extract' in args:
                for i, flag in enumerate(args):
                    if flag == '-extract':
                        data = captured[args[i+1]]
                        if mode == 'readback-fail' and args[i+1] == '/BOOT.IMG':
                            data = b'wrong image'
                        (Path(cwd) / args[i+2]).write_bytes(data)
            elif '-report_el_torito' in args and mode == 'report-fail':
                raise subprocess.CalledProcessError(1, args)
            return subprocess.CompletedProcess(args, 0)
        argv = ['build_iso.py', '--stage', '1', *(['--rebuild'] if rebuild else [])]
        with patch.object(build_iso, 'ROOT', self.root), patch.object(sys, 'argv', argv), \
             patch.object(build_iso.shutil, 'which', return_value='xorriso'), \
             patch.object(build_iso.subprocess, 'run', side_effect=command):
            build_iso.main()

    def test_successful_iso_replacement(self):
        self.seal()
        self.package()
        self.assertEqual(self.output.read_bytes(), b'new ISO candidate')
        self.assertTrue(any('-extract' in cmd for cmd in self.calls))

    def test_missing_stamp_blocks_iso_before_xorriso(self):
        with self.assertRaisesRegex(SystemExit, 'Stale or incomplete'):
            self.package()
        self.assertEqual(self.calls, [])
        self.assertEqual(self.output.read_bytes(), b'old ISO')

    def test_rebuild_order_and_failure(self):
        with self.assertRaises(subprocess.CalledProcessError):
            self.package('build-fail', rebuild=True)
        self.assertEqual(len(self.calls), 1)
        self.assertEqual(self.output.read_bytes(), b'old ISO')
        self.package(rebuild=True)
        self.assertEqual(self.calls[0][0], sys.executable)
        self.assertEqual(self.output.read_bytes(), b'new ISO candidate')

    def test_xorriso_failures_preserve_previous_iso(self):
        self.seal()
        for mode, error in [('mkisofs-fail', subprocess.CalledProcessError),
                            ('report-fail', subprocess.CalledProcessError),
                            ('readback-fail', SystemExit)]:
            with self.subTest(mode=mode):
                with self.assertRaises(error):
                    self.package(mode)
                self.assertEqual(self.output.read_bytes(), b'old ISO')
                self.assertEqual(list(self.output.parent.iterdir()), [self.output])


class PackedShellIso(unittest.TestCase):
    # The reported build appended the supervisor at 0x127860.
    module_offset = 0x127860 - KERNEL_BASE_30

    def kernel(self, *, version=5, offset=None, last_entry=None, legacy=False,
               rdp_magic=b'RDP1', accounts=16):
        if offset is None:
            offset = self.module_offset
        kernel = bytearray(pad_kernel(KERNEL_MARKER + b'\n\0RDP280 TRAY PIXEL OK\0', 30))
        first_entry = KERNEL_BASE_30 + offset + 80
        entries = [first_entry + 4*i for i in range(16)]
        if last_entry is not None:
            entries[-1] = last_entry
        struct.pack_into('<4sI16I4sI', kernel, offset, b'ULB5', version, *entries, rdp_magic, accounts)
        kernel[offset + 80:offset + 144] = b'\xc3' * 64
        if legacy:
            kernel[TEXTUI_OFFSET:TEXTUI_OFFSET + 8] = b'TUI1\x04\0\0\0'
        return kernel

    def test_api_rejects_stale_misaligned_or_out_of_range_entries(self):
        for options in (
            {'version': 4},
            {'offset': self.module_offset + 1},
            {'last_entry': 0},
            {'last_entry': KERNEL_BASE_30 + self.module_offset + 64},
            {'last_entry': 0x170000},
        ):
            with self.subTest(**options):
                with self.assertRaisesRegex(ValueError, 'supervisor API v5'):
                    build_iso.validate_shell_kernel(self.kernel(**options))
        truncated = self.kernel()[:self.module_offset + 64]
        with self.assertRaisesRegex(ValueError, 'supervisor API v5'):
            build_iso.validate_shell_kernel(truncated)

    def test_iso_uses_producer_abi_even_with_an_old_layout_import(self):
        def old_validator(*args, **kwargs):
            raise ValueError('old API validator')

        # Simulate the reported v4 boot_layout.py loaded alongside the v5 C module.
        with patch.multiple('boot_layout', SHELL_BOOT_API_VERSION=4,
                            SHELL_BOOT_API_SIGNATURE=b'ULB5\x04\0\0\0',
                            validate_boot_api=old_validator):
            iso = runpy.run_path(str(ROOT/'build_iso.py'))
            self.assertEqual(iso['SHELL_BOOT_API_VERSION'], 5)
            iso['validate_shell_kernel'](self.kernel())
            with self.assertRaisesRegex(ValueError, 'supervisor API v5'):
                iso['validate_shell_kernel'](self.kernel(version=4))

    def test_api_rejects_legacy_text_ui_even_with_a_valid_supervisor(self):
        with self.assertRaisesRegex(ValueError, 'embedded legacy text UI'):
            build_iso.validate_shell_kernel(self.kernel(legacy=True))

    def test_api_reads_exact_rdp_count_without_debug_output(self):
        for count in (0, 1, 16):
            self.assertEqual(build_iso.validate_shell_kernel(self.kernel(accounts=count)), count)
        for options in ({'accounts': 17}, {'rdp_magic': b'\0'*4}):
            with self.assertRaisesRegex(ValueError, 'RDP build profile'):
                build_iso.validate_shell_kernel(self.kernel(**options))

    def test_reported_rebuild_profile_reaches_iso_staging(self):
        # Synthetic disk with real LZMA envelopes and real recovery bundle
        # framing. Only the toolchain and the ISO staging boundary are mocked.
        class ReachedStaging(Exception):
            pass

        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            image = root/'reactos-de-stage30.img'
            shell = root/'dist/shell54'
            shell.mkdir(parents=True)
            packed_pe = pack_full299(make_pe())
            for name in set(RECOVERY235) | set(NET_NAMES) | set(DOS21_IMAGES386) | {'RDPSRV.EXE'}:
                (shell/name).write_bytes(packed_pe)
            self.assertNotIn('#define REDE_RDP278', network_header(shell))
            (shell/'rdp278.on').write_text('16', encoding='ascii')
            self.assertTrue(network_header(shell).startswith('#define REDE_RDP278 16\n'))

            disk = bytearray(FLOPPY_BYTES)
            disk[510:512] = b'\x55\xaa'
            def put(lba, payload):
                offset = lba * SECTOR_BYTES
                disk[offset:offset + len(payload)] = payload

            kernel=self.kernel()
            start=self.module_offset+144
            kernel[start:start+32] = sha256(packed_pe).digest()
            start += 32
            noise=random.Random(330).randbytes(198700)
            kernel[start:start+len(noise)]=noise
            packed=pack_kernel_image(kernel,'lzma')
            self.assertGreater(len(packed),192*1024)
            self.assertLessEqual(len(packed),kernel_disk_bytes(30))
            put(KERNEL_LBA,packed)
            native = bytearray(CODE_BYTES)
            native[:8] = b'RDN4\x01\0\0\0'
            struct.pack_into('<4I', native, META_OFFSET, META_MAGIC,
                             META_OFFSET + 16, CODE_END, CODE_END)
            put(native_lba(30), pack_kernel_image(native, 'lzma'))
            put(amiga_png_lba(30), b'APNG' + struct.pack('<I', 45) +
                SIGNATURE + bytes(45 - len(SIGNATURE)))
            put(c64_rom_lba(30), b'C64R' + struct.pack('<I', C64_ROM_BYTES) + bytes(C64_ROM_BYTES))
            put(shell_bundle_lba(30), build_bundle(shell, recovery=True))
            codec = b'\xc3'
            put(bootcodec223_lba(30),
                b'B224' + struct.pack('<III', len(codec), checksum(codec), 0) + codec)
            expected = bytes(disk)

            flags = ['--stage', '30', '--pack-pe', '--pack-kernel=lzma',
                     '--pack-native=lzma', '--rebuild', '--rdp', '16']

            def simulate_build(command, *, cwd, check):
                self.assertEqual(command, [sys.executable, str(root/'build.py'),
                    '--stage', '30', '--pack-pe', '--rdp', '16',
                    '--pack-kernel', 'lzma', '--pack-native', 'lzma'])
                self.assertEqual(cwd, root)
                self.assertTrue(check)
                image.write_bytes(expected)
                finish(root, image, source_digest(root), rdp_accounts=16)

            def verify_staging(tree, shell_files):
                self.assertEqual((tree/'boot.img').read_bytes(), expected)
                self.assertEqual(shell_files['RDPSRV.EXE'], packed_pe)
                raise ReachedStaging

            with patch.object(build_iso, 'ROOT', root), patch.object(sys, 'argv', ['build_iso.py', *flags]), \
                 patch.object(build_iso.shutil, 'which', return_value='xorriso'), \
                 patch.object(build_iso.subprocess, 'run', side_effect=simulate_build), \
                 patch.object(build_iso, 'export_fixtures'), \
                 patch('tools.desktop_assets156.stage_iso_assets'), \
                 patch('tools.kmod_manifest91.verify_kernel', return_value={}), \
                 patch.object(build_iso, 'stage_win32_apps', side_effect=verify_staging):
                with self.assertRaises(ReachedStaging):
                    build_iso.main()


class GuiWiring160(unittest.TestCase):
    def test_current_gui_sources_are_included(self):
        kernel = (ROOT / 'src/kernel/kernel.asm').read_text()
        wm = ROOT / 'src/kernel/wm'
        self.assertIn(KERNEL_MARKER.decode(), kernel)
        self.assertIn('call debug_string', kernel.split('mov esi,release160fix1', 1)[1].split('%endif', 1)[0])
        self.assertIn('%include "controls158.asm"', kernel)
        self.assertIn('call dlg_extra_draw158', (wm/'desktop.asm').read_text())
        self.assertIn('call dlg_extra_click158', (wm/'desktop.asm').read_text())
        self.assertIn("sm_console_name155 db 'DOS Prompt'", (wm/'start155.asm').read_text())
        self.assertIn("console_title db 'DOS Prompt'", (wm/'console30.asm').read_text())
        self.assertIn("sm_reg_name160 db 'Registry Editor'", (wm/'start155.asm').read_text())
        self.assertIn('mov ecx,420\n mov edx,300', (wm/'wmtest.asm').read_text())


    @unittest.skipUnless(platform.system() == 'Linux' and platform.machine() == 'x86_64' and shutil.which('as') and shutil.which('ld'), 'GNU x86 host raster tools required')
    def test_window2_controls_on_packed_surface(self):
        from test_desktop158 import source158
        from test_desktop155 import gas155, stage30
        source = source158()
        wm = ROOT / 'src/kernel/wm'
        raw = (wm/'desktop.asm').read_text().split('wm_paint:', 1)[0]
        # Execute the real WM render dispatch and packed-surface compositor.
        # Only the unrelated old controls, native apps and caption painter
        # are stubbed; the new controls and menu renderer are real code.
        real = gas155(stage30(raw.replace('%ifdef NATIVE28', '%if STAGE >= 28')))
        a = source.index('wm_draw_one:')
        b = source.index('\n.data', a)
        source = source[:a] + real + '\ncomp_decor: ret\ndlg_draw: ret\nnative_draw: ret\nconsole_draw: ret\n' + source[b:]
        needle = ' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]'
        self.assertIn(needle, source)
        extra = r''' mov DWORD PTR [case_no],161
 mov DWORD PTR [wm_focus],2
 mov DWORD PTR [sh_hidden],0
 mov BYTE PTR [comp_valid+1],0
 mov DWORD PTR [wm_windows+WM_SIZE+8],420
 mov DWORD PTR [wm_windows+WM_SIZE+12],300
 mov eax,2
 call comp_window
 cmp BYTE PTR [comp_valid+1],1
 jne fail
 /* Selected combo is navy; checklist interior remains white. */
 cmp WORD PTR [COMP_BIG_WIN2+210*840+140*2],0x0010
 jne fail
 cmp WORD PTR [COMP_BIG_WIN2+225*840+350*2],0xffff
 jne fail
 /* Radio indicator and status bar borders are real rendered pixels. */
 cmp WORD PTR [COMP_BIG_WIN2+83*840+217*2],0x8410
 jne fail
 cmp WORD PTR [COMP_BIG_WIN2+280*840+4*2],0x8410
 jne fail
'''
        source = source.replace(needle, extra + needle)
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p/'test.s').write_text(source)
            subprocess.run(['as','--64',str(p/'test.s'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
            result = subprocess.run([str(p/'test')], capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, f'packed Window 2 host case {result.returncode}')


if __name__ == '__main__':
    unittest.main()
