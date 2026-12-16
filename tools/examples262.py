"""Generate the DBASEW stress project in a new directory without replacing files."""
import argparse
from pathlib import Path


def generate(folder):
    form = (Path(__file__).resolve().parents[1] / "data/project/FORM1.WFM").read_bytes()
    folder.mkdir(parents=True, exist_ok=False)
    with (folder / "MAIN262.PRG").open("xb") as f:
        f.write(b"#define TEST 140000\n")
        block = (b"data = '" + b"x" * 240 + b"'\r\n") * 1000
        for _ in range(140):
            f.write(block)
        f.write(b"? 'DBASEW - 140000 assignments OK'\r\n? 'Source line at end:'\r\n"
                b"? __LINE__\r\nDO child WITH TEST\r\n? 'Done'\r\n")
    with (folder / "CHILD.PRG").open("xb") as f:
        f.write(b"LOCAL n\n")
        block = b"&& child comment\n" * 10000
        for _ in range(200):
            f.write(block)
        f.write(b"? 'DO CHILD.PRG over 32 MiB'\n? n\n")
    with (folder / "FORM262.WFM").open("xb") as f:
        block = (b"// source line " + b"X" * 46 + b"\r\n") * 1000
        for _ in range(560):
            f.write(block)
        f.write(b'#include "FORM.INC"\r\n')
        f.write(form.replace(b"Welcome to dBASE", b"DBASEW - WFM over 32 MiB"))
    with (folder / "FORM.INC").open("xb") as f:
        f.write(b"#define SIZE 33\n" + b"** include file\r\n" * 70000)
    for path in sorted(folder.iterdir()):
        print(path.name, path.stat().st_size)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, help="New output directory, requires about 101 MiB")
    generate(parser.parse_args().folder)
