"""Release provenance regressions; no NASM or xorriso required."""
import _repo  # Set up project imports for direct test execution.
import os
from pathlib import Path
import py_compile
import shutil
import subprocess
import sys
import tempfile
import unittest
from tools.build_stamp160 import KERNEL_MARKER, RELEASE, validate_kernel_release
from tools.pack_kernel import pack_kernel_image, unpack_kernel_image

ROOT = Path(__file__).resolve().parents[1]


class Release171(unittest.TestCase):
    def test_exact_packed_marker(self):
        data = b'\x90' * 100 + KERNEL_MARKER + b'\n\0' + bytes(4096)
        validate_kernel_release(unpack_kernel_image(pack_kernel_image(data)))
        for bad in (b'', b'REACTOS DE STAGE 168\n\0', KERNEL_MARKER + b'0\n\0',
                    KERNEL_MARKER + b'\n\0REACTOS DE STAGE 168\n\0'):
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, 'kernel release mismatch'):
                validate_kernel_release(bad)

    def test_entry_points_ignore_same_timestamp_and_size_stale_cache(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            # Include all top-level Python helpers and tools, but not generated caches.
            for path in ROOT.glob('*.py'):
                if not path.name.startswith('test_'):
                    shutil.copy2(path, root/path.name)
            shutil.copytree(ROOT/'tools', root/'tools', ignore=shutil.ignore_patterns('__pycache__', '*.pyc'))
            kernel = root/'src/kernel/kernel.asm'
            kernel.parent.mkdir(parents=True)
            shutil.copy2(ROOT/'src/kernel/kernel.asm', kernel)
            module = root/'tools/build_stamp160.py'
            original = module.read_bytes()
            stamp = 1700000000
            # Use the actual Stage 168 constants to model obsolete bytecode.
            stale = b"RELEASE = 'Stage 168'\nKERNEL_MARKER = b'REACTOS DE STAGE 168'\n"
            stale = stale.ljust(len(original), b' ')
            module.write_bytes(stale)
            os.utime(module, (stamp, stamp))
            cache = root/'tools/__pycache__'
            cache.mkdir(exist_ok=True)
            cache_file = cache/f'build_stamp160.{sys.implementation.cache_tag}.pyc'
            py_compile.compile(str(module), cfile=str(cache_file), doraise=True,
                               invalidation_mode=py_compile.PycInvalidationMode.TIMESTAMP)
            module.write_bytes(original)
            os.utime(module, (stamp, stamp))
            env = dict(os.environ)
            for key in ('PYTHONPYCACHEPREFIX', 'PYTHONDONTWRITEBYTECODE', 'PYTHONPATH', 'PYTHONOPTIMIZE'):
                env.pop(key, None)
            def run(*args):
                return subprocess.check_output([sys.executable, *args], cwd=root, env=env, text=True).strip()
            self.assertEqual(run('-c', 'from tools.build_stamp160 import RELEASE; print(RELEASE)'), 'Stage 168')
            before = cache_file.read_bytes()
            for entry in ('build.py', 'build_iso.py'):
                self.assertEqual(run(entry, '--version'), RELEASE)
            self.assertEqual(cache_file.read_bytes(), before)


if __name__ == '__main__':
    unittest.main()
