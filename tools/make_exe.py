"""Generate the fixed-base private Ring-3 PE32 console fixture."""
import argparse
import struct
from pathlib import Path

CODE = bytes.fromhex("a100000100c60500100060006868245713583d68245713754fb801000000bb00000100b904000000cd2e3d0d0000c07537e8500000006af5e83200000083f80175266a0089e26a00526a1368e110006050e83b0000005a83f801750c83fa1375076a2ae86c0000006a01e865000000837c2404f57508b801000000c20400b8ffffffffc20400b802000000cd2e6bc00ac35589e553837d08017532837d1800752c837d140074268b5d0c8b4d10b801000000cd2e85c0780c8b55148902b801000000eb0b8b5514c7020000000031c05b5dc214008b5c2404b803000000cd2e0f0b48656c6c6f2066726f6d2052696e672033210a")


def make_exe(code=CODE):
    if not (12 < len(code) <= 512 and code[:12] == CODE[:12] and code.endswith(b"Hello from Ring 3!\n")):
        raise ValueError("Unexpected user fixture instructions; verify fault offsets")
    b = bytearray(1024)
    def w(off, fmt, *values):
        struct.pack_into("<" + fmt, b, off, *values)
    b[:2] = b"MZ"
    w(0x3c, "I", 0x80)
    b[0x80:0x84] = b"PE\0\0"
    w(0x84, "HHIIIHH", 0x14c, 1, 0, 0, 0, 224, 0x103)
    o = 0x98
    w(o, "HBBIIIIII", 0x10b, 0, 0, 512, 0, 0, 0x1000, 0x1000, 0)
    w(o+28, "III", 0x60000000, 4096, 512)
    w(o+40, "HHHHHH", 4, 0, 0, 0, 4, 0)
    w(o+56, "IIIHHIIIIII", 8192, 512, 0, 3, 0, 4096, 4096, 0, 0, 0, 16)
    p = o+224
    b[p:p+5] = b".text"
    w(p+8, "IIIIIIHHI", len(code), 4096, 512, 512, 0, 0, 0, 0, 0x60000020)
    b[512:512+len(code)] = code
    return bytes(b)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--code", type=Path)
    p.add_argument("--output", type=Path, default=Path("dist/hello.exe"))
    a = p.parse_args()
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_bytes(make_exe(a.code.read_bytes() if a.code else CODE))
