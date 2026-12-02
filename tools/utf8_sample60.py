"""Generate the Fix 59 editor sample without external files or dependencies."""
from pathlib import Path

def sample_bytes():
    head = "ReactOS DE Fix 59 - UTF-8 editor test\nLatin-1 codepoints U+0000..U+00FF (raw controls):\n"
    body = "".join(f"{i:04X}-{i+15:04X}: " + "".join(map(chr, range(i, i+16))) + "\n" for i in range(0, 256, 16))
    extra = "".join(bytes([b]).decode("cp1252") for b in range(128, 160) if b not in (129, 141, 143, 144, 157))
    tail = "\nGerman: \u00c4\u00d6\u00dc \u00e4\u00f6\u00fc \u00df\nWindows-1252 extras (Unicode): " + extra + "\nCRLF example: A\r\nB\nLone CR: A\rB\nNUL / TAB: A\x00B\tC\nF11 toggles line-end marks.\n"
    return (head + body + tail).encode("utf-8")

def write_sample(destination):
    destination = Path(destination)
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(sample_bytes())

if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path, default=Path(__file__).resolve().parents[1] / "docs/tests/UTF8TEST.TXT")
    args = parser.parse_args()
    write_sample(args.output)
    print(args.output)
