"""Exercise the actual freestanding PNG decoder, raw boot payload and ABI."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import hashlib
from pathlib import Path
import random
import shutil
import struct
import subprocess
import tempfile
import unittest
import zlib

from amiga_asset import load_asset, load_c64_logo, load_reactos_logo, pack_logo, pack_png, SIGNATURE
from boot_layout import (AMIGA_PNG_MAX, AMIGA_PNG_BASE, AMIGA_PNG_END, amiga_png_lba,
                         amiga_logo_lba, reactos_logo_lba, c64_logo_lba, net235_lba, NET235_BYTES,
                         C64_LOGO_BASE, C64_LOGO_MAX, C64_ROM_BASE, C64_ROM_SECTORS)
from tools.pack_kernel import packed_info, unpack_kernel_image

ROOT = Path(__file__).resolve().parents[1]
WORK_BYTES = 192 * 1024


def chunk(tag, data):
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))


def png(w, h, depth, kind, raw, *, level=6, strategy=zlib.Z_DEFAULT_STRATEGY, extra=b'', compressed=None, interlace=0):
    if compressed is None:
        c = zlib.compressobj(level, zlib.DEFLATED, 15, 8, strategy)
        compressed = c.compress(raw) + c.flush()
    # Deliberately split even the zlib header and trailer into multiple IDATs.
    return (SIGNATURE + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, depth, kind, 0, 0, interlace)) + extra
            + b''.join(chunk(b'IDAT', compressed[i:i+17]) for i in range(0, len(compressed), 17)) + chunk(b'IEND', b''))


def rgb565(r, g, b, a=255):
    r, g, b = [(v*a+255*(255-a)+127)//255 for v in (r,g,b)]
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def filtered(rows, bpp):
    result = bytearray()
    previous = bytes(len(rows[0]))
    for i, row in enumerate(rows):
        mode = i % 5
        result.append(mode)
        for x, v in enumerate(row):
            a = row[x-bpp] if x >= bpp else 0
            b = previous[x]
            c = previous[x-bpp] if x >= bpp else 0
            p = a+b-c
            paeth = min((a,b,c), key=lambda k: abs(p-k))
            pred = (0,a,b,(a+b)//2,paeth)[mode]
            result.append((v-pred)&255)
        previous = row
    return bytes(result)


class AmigaAsset(unittest.TestCase):
    def test_c64_logo_preserves_resolution_and_has_room_beside_rom(self):
        source = (ROOT/'src/apps/c64/boot.png').read_bytes()
        dimensions = struct.unpack_from('>II', source, 16)
        blob = load_c64_logo(ROOT, compressed=True)
        magic, length, width, height = struct.unpack_from('<4sIHH', blob)
        self.assertEqual((magic, (width, height)), (b'RZ65', dimensions))
        self.assertEqual(len(unpack_kernel_image(blob[12:8+length])), width*height*2)
        self.assertEqual(C64_LOGO_BASE, C64_ROM_BASE + C64_ROM_SECTORS * 512)
        self.assertEqual(c64_logo_lba(30), reactos_logo_lba(30) +
                         (AMIGA_PNG_END-AMIGA_PNG_BASE)//512)
        for asset in (blob, load_c64_logo(ROOT, compressed=False)):
            self.assertLessEqual(len(asset), C64_LOGO_MAX + 8)
            self.assertEqual(struct.unpack_from('<HH', asset, 8), dimensions)

    def test_reactos_logo_uses_full_resolution_and_separate_disk_slot(self):
        blob = load_reactos_logo(ROOT, compressed=True)
        magic, length, width, height = struct.unpack_from('<4sIHH', blob)
        png = (ROOT/'src/apps/reactos/boot.png').read_bytes()
        self.assertEqual(magic, b'RZ65')
        self.assertEqual((width, height), struct.unpack_from('>II', png, 16))
        self.assertEqual(packed_info(blob[12:8+length]).method,'lz4')
        raster = unpack_kernel_image(blob[12:8+length])
        self.assertEqual(len(raster), width*height*2)
        self.assertEqual(raster[:2], b'\0\0')  # black surrounding the uploaded logo
        self.assertEqual(reactos_logo_lba(30), amiga_logo_lba(30) +
                         (AMIGA_PNG_END-AMIGA_PNG_BASE)//512)
        fallback = load_reactos_logo(ROOT, compressed=False)
        self.assertEqual(fallback[:4], b'R565')
        self.assertLessEqual(len(fallback), AMIGA_PNG_END-AMIGA_PNG_BASE)

    def test_early_logo_runs_keep_source_pixels_and_disk_slots(self):
        source = png(3, 2, 8, 2, bytes.fromhex('00 ff0000 ff0000 00ff00 00 00ff00 0000ff 0000ff'))
        blob = pack_logo(source)
        magic, length, width, height = struct.unpack_from('<4sIHH', blob)
        self.assertEqual((magic, width, height), (b'R565', 3, 2))
        runs = list(struct.iter_unpack('<HH', blob[12:8+length]))
        self.assertEqual(runs, [(2, 0xf800), (1, 0x07e0), (1, 0x07e0), (2, 0x001f)])
        self.assertEqual(amiga_logo_lba(30), net235_lba(30) + NET235_BYTES//512)
        path, _ = load_asset(ROOT)
        self.assertEqual(path.name, 'boot.png')
        expected = struct.unpack_from('>II', path.read_bytes(), 16)
        self.assertEqual(struct.unpack_from('<HH', pack_logo(path.read_bytes()), 8), expected)

    def test_exact_png_payload_and_preference(self):
        source = (ROOT/'src/apps/amiga/boot-fallback.png').read_bytes()
        p = pack_png(source)
        self.assertEqual(p[:8], b'APNG'+struct.pack('<I', len(source)))
        self.assertEqual(p[8:8+len(source)], source)
        self.assertEqual(len(p)%512, 0)
        self.assertLessEqual(len(p), AMIGA_PNG_END-AMIGA_PNG_BASE)
        self.assertEqual(amiga_png_lba(30), 881)
        with tempfile.TemporaryDirectory() as d:
            folder = Path(d)/'src/apps/amiga';folder.mkdir(parents=True)
            (folder/'boot-fallback.png').write_bytes(source)
            replacement = png(1,1,8,2,b'\0\xff\0\0')
            (folder/'boot.png').write_bytes(replacement)
            path, blob = load_asset(d)
            self.assertEqual(path.name,'boot.png')
            self.assertEqual(blob[8:8+len(replacement)],replacement)
            (folder/'boot.png').write_bytes(b'broken')
            with self.assertRaises(ValueError): load_asset(d) # never silently replace a bad user file
        with self.assertRaises(ValueError): pack_png(bytes(AMIGA_PNG_MAX+1))
        with self.assertRaises(ValueError): pack_png(png(1,1,8,2,b'\0\0\0\0',interlace=1))

    def test_loader_and_bridge_contract(self):
        loader=(ROOT/'src/loader.asm').read_text()
        layout=(ROOT/'src/include/bootlayout.inc').read_text()
        bridge=(ROOT/'src/kernel/wm/amiga_png30.asm').read_text()
        native=(ROOT/'src/native/kernel_native.c').read_text()
        self.assertIn('%define AMIGA_PNG_BASE 0x78000',layout)
        self.assertIn('%define AMIGA_PNG_END 0x98000',layout)
        self.assertIn('%define AMIGA_PNG_LBA NATIVE_END_LBA',layout)
        self.assertIn('call load_amiga_png',loader.split('amiga_mode:',1)[1].split('try_graphics:',1)[0])
        self.assertIn('cmp ax,AMIGA_PNG_END/1024',loader)
        self.assertIn('add word [amiga_seg],32',loader)
        self.assertRegex(native, r'0x31474e50u,\s*png_render_rgb565')
        self.assertIn('call [NATIVE_BASE+0x88]',bridge)
        self.assertIn('AMIGA_WORK_BYTES equ 0x30000',bridge)
        self.assertLess(bridge.index('jnz .release_error',bridge.index('NC_EXIT')),bridge.index('call gfx_bitblt'))
        self.assertIn('call unmap_page',bridge)
        self.assertIn('call free_page',bridge)


@unittest.skipUnless(shutil.which('gcc'), 'requires GCC host compiler')
class PngDecoder(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        out=Path(cls.tmp.name)/'png.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/native/image/png.c'),'-o',str(out)],check=True)
        cls.lib=C.CDLL(str(out))
        cls.render=cls.lib.png_render_rgb565
        cls.render.argtypes=[C.c_void_p,C.c_uint32,C.c_void_p,C.c_uint32,C.c_uint32,C.c_void_p,C.c_uint32]
        cls.render.restype=C.c_int

    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()

    def decode(self, data, w, h, *, expected=0, work_bytes=WORK_BYTES):
        image=(C.c_uint16*(w*h+2))();image[0]=image[-1]=0x1234
        work=(C.c_uint32*(WORK_BYTES//4+2))();work[0]=work[-1]=0x12345678
        result=self.render(data,len(data),C.byref(image,2),w,h,C.byref(work,4),work_bytes)
        if expected==0:self.assertEqual(result,0)
        else:self.assertLess(result,0)
        self.assertEqual((image[0],image[-1]),(0x1234,0x1234))
        self.assertEqual((work[0],work[-1]),(0x12345678,0x12345678))
        return list(image)[1:-1]

    def test_deflate_and_all_filters(self):
        w,h=100,40
        rows=[bytes((x*3+y*11)%256 for x in range(w*3)) for y in range(h)]
        raw=filtered(rows,3)
        expected=[rgb565(*row[x:x+3]) for row in rows for x in range(0,len(row),3)]
        for level,strategy in [(0,zlib.Z_DEFAULT_STRATEGY),(6,zlib.Z_FIXED),(9,zlib.Z_DEFAULT_STRATEGY)]:
            with self.subTest(level=level,strategy=strategy):
                self.assertEqual(self.decode(png(w,h,8,2,raw,level=level,strategy=strategy),w,h),expected)
        # Cross the 32 KiB sliding-window boundary using highly compressible data.
        rows=[bytes([x%256 for x in range(800*3)])]*60
        self.assertEqual(self.decode(png(800,60,8,2,filtered(rows,3)),800,60),[rgb565(*rows[0][i:i+3]) for i in range(0,2400,3)]*60)

    def test_color_types_and_alpha(self):
        pal=chunk(b'PLTE',bytes([255,0,0,0,255,0,0,0,255,0,0,0]))+chunk(b'tRNS',bytes([255,128,0]))
        self.assertEqual(self.decode(png(4,1,2,3,b'\0\x1b',extra=pal),4,1),[rgb565(255,0,0),rgb565(0,255,0,128),0xffff,0])
        self.assertEqual(self.decode(png(4,1,2,0,b'\0\x1b'),4,1),[rgb565(x,x,x) for x in (0,85,170,255)])
        self.assertEqual(self.decode(png(2,1,8,4,b'\0\0\x80\xff\0'),2,1),[rgb565(0,0,0,128),0xffff])
        self.assertEqual(self.decode(png(2,1,8,6,b'\0\xff\0\0\x80\0\0\xff\0'),2,1),[rgb565(255,0,0,128),0xffff])
        self.assertEqual(self.decode(png(2,1,16,2,b'\0'+struct.pack('>6H',0xffff,0,0,0,0x8000,0)),2,1),[rgb565(255,0,0),rgb565(0,128,0)])
        self.assertEqual(self.decode(png(1,1,8,2,b'\0\x12\x34\x56',extra=chunk(b'tRNS',struct.pack('>3H',18,52,86))),1,1),[0xffff])

    def test_fit_and_center(self):
        # Small source is not upscaled; larger source is fitted proportionally.
        src=png(2,1,8,2,b'\0\xff\0\0\0\0\xff')
        self.assertEqual(self.decode(src,4,3),[0xffff]*5+[0xf800,0x001f]+[0xffff]*5)
        raw=b'\0'+b'\xff\0\0'*4
        self.assertEqual(self.decode(png(4,2,8,2,raw*2),2,2),[0xf800,0xf800,0xffff,0xffff])

    def test_bad_pngs_are_rejected(self):
        good=png(1,1,8,2,b'\0\x12\x34\x56')
        damaged=bytearray(good);damaged[29]^=1
        wrong_adler=bytearray(zlib.compress(b'\0\x12\x34\x56'));wrong_adler[-1]^=1
        cases=[bytes(damaged),good[:-1],good+b'x',png(1,1,8,2,b'\x05\0\0\0'),
               png(1,1,8,2,b'\0\0\0\0x'),png(1,1,8,2,b'\0\0'),
               png(1,1,8,2,b'',compressed=bytes(wrong_adler)),png(1,1,8,2,b'\0\0\0\0',interlace=1),
               png(1,1,8,3,b'\0\x01',extra=chunk(b'PLTE',b'\0\0\0')),
               png(1,1,8,2,b'',compressed=b'\x78\x9c\x07\0\0\0\1')]
        for i,bad in enumerate(cases):
            with self.subTest(case=i):self.decode(bad,1,1,expected=-1)
        self.decode(good,1,1,expected=-1,work_bytes=WORK_BYTES-1)
        # Random corruptions/truncations must not write past destination/workspace.
        rng=random.Random(30)
        for _ in range(100):
            b=bytearray(good);b[rng.randrange(len(b))]^=rng.randrange(1,256)
            self.decode(bytes(b),1,1,expected=-1)

    def test_actual_amiga_screenshot_pixels(self):
        # Independent Pillow conversion of the exact supplied screenshot crop,
        # recorded once so the regression suite needs no imaging dependency.
        data=(ROOT/'src/apps/amiga/boot-fallback.png').read_bytes()
        pixels=self.decode(data,800,600)
        self.assertEqual(hashlib.sha256(struct.pack('<480000H',*pixels)).hexdigest(),
                         'aa5b4214947a80f33d7589a35ef4ff197f9686732d9dad8978c6cab3ab8f4c6b')


if __name__=='__main__':unittest.main()
