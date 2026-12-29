"""Regression checks for WordprocessingML and FAT DOCX files."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from zipfile import ZipFile, ZIP_DEFLATED

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
REL = "http://schemas.openxmlformats.org/package/2006/relationships"
OD = "http://schemas.openxmlformats.org/officeDocument/2006/relationships"
CT = "http://schemas.openxmlformats.org/package/2006/content-types"
DRAW = "http://schemas.openxmlformats.org/drawingml/2006/main"


def fixture(path):
    with ZipFile(path, "w", ZIP_DEFLATED) as doc:
        doc.writestr("[Content_Types].xml", f'''<Types xmlns="{CT}">
          <Override PartName="/report/main.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/>
          </Types>''')
        doc.writestr("_rels/.rels", f'''<Relationships xmlns="{REL}">
          <Relationship Id="main" Type="{OD}/officeDocument" Target="report/main.xml"/>
          </Relationships>''')
        doc.writestr("report/_rels/main.xml.rels", f'''<Relationships xmlns="{REL}">
          <Relationship Id="s" Type="{OD}/styles" Target="../props/styles.xml"/>
          <Relationship Id="t" Type="{OD}/theme" Target="theme.xml"/>
          </Relationships>''')
        doc.writestr("report/theme.xml", f'''<a:theme xmlns:a="{DRAW}"><a:themeElements><a:fontScheme>
          <a:majorFont><a:latin typeface="Theme Serif"/></a:majorFont>
          <a:minorFont><a:latin typeface="Arial"/></a:minorFont>
          </a:fontScheme></a:themeElements></a:theme>'''.encode("utf-16"))
        doc.writestr("props/styles.xml", f'''<x:styles xmlns:x="{W}">
          <x:docDefaults><x:rPrDefault><x:rPr><x:rFonts x:asciiTheme="minorHAnsi"/>
          <x:sz x:val="24"/></x:rPr></x:rPrDefault></x:docDefaults>
          <x:style x:type="paragraph" x:styleId="Base"><x:rPr><x:rFonts x:asciiTheme="majorHAnsi"/>
          <x:sz x:val="36"/></x:rPr><x:pPr><x:jc x:val="center"/></x:pPr></x:style>
          <x:style x:type="paragraph" x:styleId="Heading"><x:basedOn x:val="Base"/>
          <x:rPr><x:b/></x:rPr></x:style>
          <x:style x:type="character" x:styleId="Colored"><x:rPr><x:color x:val="008080"/></x:rPr></x:style>
          </x:styles>''')
        doc.writestr("report/main.xml", f'''<x:document xmlns:x="{W}"><x:body>
          <x:p><x:pPr><x:pStyle x:val="Heading"/></x:pPr><x:r><x:t>Titel &amp; Mitte</x:t></x:r></x:p>
          <x:p><x:pPr><x:jc x:val="right"/></x:pPr>
          <x:r><x:rPr><x:rFonts x:ascii="Courier New"/><x:sz x:val="23"/></x:rPr>
          <x:t>Rechts Grüße € &#x1F600;</x:t><x:tab/></x:r>
          <x:r><x:rPr><x:rStyle x:val="Colored"/></x:rPr><x:t>Teal</x:t><x:br/>
          <x:t><![CDATA[Fortsetzung]]></x:t></x:r>
          <x:del><x:r><x:delText>Deleted</x:delText></x:r></x:del></x:p>
          <x:p><x:pPr><x:jc x:val="both"/></x:pPr>
          <x:r><x:t>Blocksatz.</x:t></x:r></x:p>
          <x:p><x:pPr><x:jc x:val="center"/><x:rPr><x:sz x:val="44"/></x:rPr></x:pPr></x:p>
          </x:body></x:document>''')



ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("gcc"), "gcc required")
class WordPad369(unittest.TestCase):
    def test_compressed_docx_properties_and_roundtrip(self):
        codec = ROOT / "src/userland/win32"
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            fixture(folder / "source.docx")
            exe = folder / "docx"
            subprocess.run([
                "gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                "-I", str(codec), "-I", str(ROOT / "src/userland/shell32"),
                str(ROOT / "src/tests/wordpad369_host.c"),
                *(str(codec / name) for name in ("wordpad_doc.c", "wordpad_rtf.c", "wordpad_docx.c")),
                "-o", str(exe),
            ], check=True)
            out = folder / "saved.docx"
            subprocess.run([str(exe), str(folder / "source.docx"), str(out)], check=True, timeout=20)
            with ZipFile(out) as package:
                self.assertIsNone(package.testzip())
                self.assertIn(b'w:val="23"', package.read("word/document.xml"))

    def test_vfat_publication_and_replacement(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "fat-docx"
            subprocess.run([
                "gcc", "-DREDE_DOS_HOST", "-O2", "-Wall", "-Wextra", "-Werror",
                str(ROOT / "src/tests/fat_docx369_host.c"), str(ROOT / "src/native/fat32.c"),
                "-o", str(exe),
            ], check=True)
            subprocess.run([str(exe)], check=True, timeout=20)


if __name__ == "__main__":
    unittest.main()
