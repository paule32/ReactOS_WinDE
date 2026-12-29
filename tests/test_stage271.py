"""DBIDE integration and independent validation of the exported DBF, DBT and trees."""
import _repo  # Set up project imports for direct test execution.
from decimal import Decimal
import os
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def u32(data, off):
    return struct.unpack_from("<I", data, off)[0]


def bcd(data):
    digits = (data[1] & 127) >> 2
    mantissa = data[2:].hex()[:digits]
    return Decimal(("-" if data[1] & 128 else "") + (mantissa or "0")).scaleb(data[0] - 52 - digits)


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project271(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        exe = Path(work.name) / "index271"
        subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                        "-Wno-unused-function", "src/tests/index271_host.c", "-o", exe],
                       cwd=ROOT, check=True)
        # The FAT test double passes 32-bit addresses even in a 64-bit process.
        subprocess.run([exe], cwd=work.name, check=True, timeout=30,
                       env=dict(os.environ, MALLOC_MMAP_THRESHOLD_="33554432"))
        cls.dbf, cls.dbt, cls.mdx, cls.ndx = (
            (exe.parent / ("ITEMS." + ext)).read_bytes() for ext in ("DBF", "DBT", "MDX", "NDX"))
        count, start, stride = struct.unpack_from("<IHH", cls.dbf, 4)
        cls.rows = [cls.dbf[i:i+stride] for i in range(start, start + count * stride, stride)]

    def test_compacted_references(self):
        self.assertEqual(len(self.rows), 1250)
        self.assertEqual(self.rows[0][:1], b"*")
        self.assertEqual(self.rows[0][-10:], b" " * 10)
        self.assertEqual(len(self.dbt), 1536)
        self.assertEqual(u32(self.dbt, 0), 3)
        refs = [int(r[-10:]) for r in self.rows if r[-10:].strip()]
        self.assertEqual(refs, [1, 2])
        for ref, text in zip(refs, (b"second", b"changed")):
            p = 512 * ref
            self.assertEqual(u32(self.dbt, p), 0x8ffff)
            self.assertEqual(self.dbt[p+8:p+u32(self.dbt, p+4)], text)

    def verify_tree(self, data, header, field, visited):
        mdx = bool(header)
        width, cap, _, item = struct.unpack_from("<4H", data, header+12)
        self.assertEqual(width, 32 if field == b"TITLE" else (12 if mdx else 8))
        self.assertEqual(data[header+24:header+125].split(b"\0")[0], field)
        self.assertEqual(item, width + (4 if mdx else 8))
        levels = set()
        result = []

        def walk(page, depth):
            self.assertTrue(page and page*512 < len(data) and page not in visited)
            visited.add(page)
            p = page * 512
            count = u32(data, p)
            self.assertTrue(0 < count <= cap)
            p += 8 if mdx else 4
            branch = u32(data, p + (count * item if mdx else 0))
            for j in range(count):
                pos = p + j * item
                raw = data[pos+item-width:pos+item]
                if branch:
                    self.assertEqual(walk(u32(data, pos), depth+1), raw)
                else:
                    levels.add(depth)
                    rec = u32(data, pos if mdx else pos+4)
                    key = raw if field == b"TITLE" else bcd(raw) if mdx else struct.unpack("<d", raw)[0]
                    result.append((key, rec))
            if branch:
                return walk(u32(data, p + count*item), depth+1)
            return raw

        walk(u32(data, header), 0)
        self.assertEqual(len(levels), 1)
        self.assertGreaterEqual(min(levels), 1 if mdx and field == b"ID" else 2)
        expected = [(int(r[1:9]) if field == b"ID" else r[9:41], i)
                    for i, r in enumerate(self.rows, 1) if r[:1] == b" "]
        self.assertEqual(result, sorted(expected))

    def test_mdx(self):
        self.assertEqual(self.dbf[28], 1)
        self.assertEqual(self.dbf[63:128:32], bytes((1, 1, 0)))
        self.assertEqual(self.mdx[28], 2)
        self.assertEqual(u32(self.mdx, 32) * 512, len(self.mdx))
        visited = set()
        for i, field in enumerate((b"ID", b"TITLE")):
            entry = 544 + 32*i
            self.assertEqual(self.mdx[entry+4:entry+15].rstrip(b"\0"), field)
            page = u32(self.mdx, entry)
            visited.add(page)
            self.verify_tree(self.mdx, page*512, field, visited)
        self.assertEqual(visited, set(range(4, len(self.mdx)//512, 2)))

    def test_ndx(self):
        self.assertEqual(u32(self.ndx, 4)*512, len(self.ndx))
        visited = set()
        self.verify_tree(self.ndx, 0, b"ID", visited)
        self.assertEqual(visited, set(range(1, len(self.ndx)//512)))


if __name__ == "__main__":
    unittest.main()
