"""Qt5 editor and standalone GNU MO compiler for ReactOS DE Help.

python help_editor.py [filename.po]
python help_editor.py --compile filename.po [output.mo]
"""
import argparse
import ast
import base64
from html import escape
import json
import os
import posixpath
import re
from pathlib import Path
import struct
import tempfile
import zlib
from urllib.parse import unquote

HEADER = ("Project-Id-Version: ReactOS DE Help\n"
          "MIME-Version: 1.0\nContent-Type: text/plain; charset=UTF-8\n"
          "Content-Transfer-Encoding: 8bit\n")
LIMIT = 2 * 1024 * 1024


# Keep HTML links stable when a human-readable topic is renamed.
HOME_NAMES = ("index", "index.html", "/index.html")
TOC = "index.toc"
TOC_LINE = re.compile(r"( *)([^<>\t\r\n]+)<([^<>\t\r\n]+)> *")


def split_id(key):
    match = re.fullmatch(r"<([^<>\r\n]+)>(?:\{([^\r\n]*)\})?", key or "")
    return (match[1], match[2] or "") if match else (key or "", "")


def make_id(name, title):
    if title:
        return f"<{name}>{{{title}}}"
    return "<index.toc>" if name == TOC else name


def by_name(entries):
    names = {}
    for key in entries:
        if not key:
            continue
        name, _ = split_id(key)
        if name in names:
            raise ValueError(f"Doppelter interner Name: {name}")
        names[name] = key
    return names


def home_id(entries):
    names = by_name(entries)
    return next((names[k] for k in HOME_NAMES if k in names), None)


def toc_rows(entries):
    """Return (depth, label, internal name, original catalog key or None)."""
    names = by_name(entries)
    if TOC not in names:
        first = home_id(entries)
        keys = ([first] if first else []) + [k for k in entries if k and k != first]
        return [(0, title or name, name, key) for key in keys
                for name, title in [split_id(key)]]
    rows = []
    for line_no, line in enumerate(entries[names[TOC]].splitlines(), 1):
        if not line.strip(" "):
            continue
        m = TOC_LINE.fullmatch(line)
        if not m or len(m[1]) % 2 or not m[2].strip() or not m[3].strip():
            raise ValueError(f"index.toc, Zeile {line_no}: Titel<Name> mit zwei Leerzeichen pro Ebene erwartet.")
        depth, label, name = len(m[1]) // 2, m[2].strip(), m[3].strip()
        if depth > (rows[-1][0] + 1 if rows else 0) or depth >= 64 or len(rows) >= 16384:
            raise ValueError(f"index.toc, Zeile {line_no}: Ungültige Tiefe oder zu viele Knoten.")
        full = make_id(name, label)
        target = full if full in entries else names.get(name)
        if not target and name == "index":
            target = home_id(entries)
        rows.append((depth, label, name, None if name == TOC else target))
    if not rows:
        raise ValueError("index.toc enthält keine Themen.")
    return rows


def validate_topics(entries):
    if not entries.get(home_id(entries)):
        raise ValueError('Die Startseite mit internem Namen "index" oder "index.html" fehlt oder ist leer.')
    toc = by_name(entries).get(TOC)
    if toc:
        if len(entries[toc].encode("utf-8")) > MAX_HTML:
            raise ValueError("index.toc überschreitet 128 KiB.")
        for _, label, name, target in toc_rows(entries):
            if not target:
                raise ValueError(f"index.toc enthält ein unbekanntes Ziel: {label}<{name}>")


def rename_toc(entries, before, after):
    """Keep authored labels, update names and labels that followed the old title."""
    toc = by_name(entries).get(TOC)
    old, old_title = split_id(before)
    new, new_title = split_id(after)
    if not toc or not old or TOC in (old, new) or before == after:
        return
    lines = entries[toc].split("\n")
    for i, line in enumerate(lines):
        match = TOC_LINE.fullmatch(line)
        if match and match[3].strip() == old:
            label = match[2].strip()
            if label == (old_title or old):
                label = new_title or new
            lines[i] = f"{match[1]}{label}<{new}>"
    entries[toc] = "\n".join(lines)


def read_po(path):
    """Read singular UTF-8 PO records, preserving escaped newlines exactly."""
    result = {}
    fields = {}
    current = None

    def finish():
        if not fields:
            return
        if set(fields) != {"msgid", "msgstr"}:
            raise ValueError("Unvollständiger PO-Eintrag")
        key = "".join(fields["msgid"])
        value = "".join(fields["msgstr"])
        if key in result or "\0" in key + value:
            raise ValueError(f"Doppelte Kennung oder Nullbyte bei {key!r}")
        result[key] = value
        fields.clear()

    for number, line in enumerate(Path(path).read_text(encoding="utf-8-sig").split("\n"), 1):
        line = line.strip()
        if not line:
            finish()
            current = None
            continue
        if line.startswith("#"):
            if line.startswith("#,") and "fuzzy" in line:
                raise ValueError(f"Ungeprüfte Übersetzung in Zeile {number}")
            continue
        if not line.startswith('"'):
            parts = line.split(None, 1)
            if len(parts) != 2 or parts[0] not in ("msgid", "msgstr"):
                raise ValueError(f"Nur einfache msgid/msgstr-Einträge, Zeile {number}")
            current, line = parts
            if current == "msgid":
                finish()
            if current in fields:
                raise ValueError(f"Doppeltes Feld in Zeile {number}")
            fields[current] = []
        try:
            if current is None or not line.startswith('"') or not line.endswith('"'):
                raise ValueError()
            value = ast.literal_eval(line)
            if not isinstance(value, str):
                raise ValueError()
            fields[current].append(value)
        except (ValueError, SyntaxError) as error:
            raise ValueError(f"Ungültiger PO-Text in Zeile {number}") from error
    finish()
    return result


def quote(text):
    return json.dumps(text, ensure_ascii=False)


def po_text(entries):
    rows = []
    for key, value in {"": HEADER, **entries}.items():
        if "\0" in key + value:
            raise ValueError("Nullbytes sind nicht erlaubt.")
        rows.extend(("msgid " + quote(key), 'msgstr ""'))
        lines = value.split("\n")
        for i, line in enumerate(lines):
            if not line:
                rows.append('""')
            # Wrap long Base64 strings without changing their logical value.
            for j in range(0, len(line), 1024):
                part = line[j:j+1024]
                if j+1024 >= len(line) and i+1 < len(lines):
                    part += "\n"
                rows.append(quote(part))
            if not line and i+1 < len(lines):
                rows.append(r'"\n"')
        rows.append("")
    return "\n".join(rows) + "\n"


Z1_HEADER = "X-ReactOS-DE-Help: Z1\n"
MAX_HTML = 128 * 1024
MAX_EXPANDED = 16 * 1024 * 1024


def is_image_record(text):
    """Keep Base64 images directly consumable by the guest bitmap decoder."""
    if len(text) < 16 or "<" in text:
        return False
    try:
        raw = base64.b64decode("".join(text.split()), validate=True)
    except ValueError:
        return False
    return raw.startswith((b"\x89PNG\r\n\x1a\n", b"BM", b"GIF87a", b"GIF89a",
                           b"\xff\xd8\xff", b"\0\0\1\0"))


def encode_record(key, text):
    if is_image_record(text):
        return text
    data = text.encode("utf-8")
    if len(data) > MAX_HTML:
        raise ValueError(f"{key} überschreitet das Seitenlimit von 128 KiB für HELP.EXE.")
    binary = struct.pack(">I", len(data)) + zlib.compress(data, 9)
    return "Z1:" + base64.b64encode(binary).decode("ascii")


def decode_record(key, text):
    try:
        raw = base64.b64decode(text[3:], validate=True)
        if len(raw) < 12:
            raise ValueError()
        expected, = struct.unpack_from(">I", raw)
        if expected > MAX_HTML:
            raise ValueError()
        stream = zlib.decompressobj()
        page = stream.decompress(raw[4:], expected + 1)
        if (len(page) != expected or not stream.eof or stream.unused_data or
                stream.unconsumed_tail or b"\0" in page):
            raise ValueError()
        return page.decode("utf-8")
    except (ValueError, zlib.error) as error:
        raise ValueError(f"Ungültiger komprimierter Hilfetext für {key!r}.") from error


def read_mo(path):
    """Read the singular UTF-8 MO subset used by HELP.EXE, including big endian."""
    with Path(path).open("rb") as source:
        data = source.read(LIMIT + 1)
    if not 28 <= len(data) <= LIMIT:
        raise ValueError("MO-Datei zu kurz oder größer als 2 MiB.")
    endian = "<" if data[:4] == b"\xde\x12\x04\x95" else ">"
    magic, revision, count, ids, values = struct.unpack_from(endian + "5I", data)
    if (magic != 0x950412de or revision >> 16 > 1 or not 1 <= count <= 16384 or
            max(ids, values) + 8 * count > len(data)):
        raise ValueError("Ungültiger MO-Dateikopf.")

    available = LIMIT
    def field(table, index):
        nonlocal available
        size, start = struct.unpack_from(endian + "II", data, table + 8 * index)
        end = start + size
        available -= size
        if (available < 0 or end >= len(data) or data[end] or
                (table == ids and size > 4096) or data.find(b"\0", start, end) >= 0):
            raise ValueError("Ungültiger MO-Eintrag oder Pluralform.")
        return data[start:end].decode("utf-8")

    records = {}
    previous = None
    compressed = False
    remaining = MAX_EXPANDED
    for i in range(count):
        key = field(ids, i)
        if previous is not None and key <= previous:
            raise ValueError("Doppelte oder unsortierte msgid.")
        previous = key
        value = field(values, i)
        if not key:
            compressed = value.startswith(Z1_HEADER)
            if compressed:
                value = value[len(Z1_HEADER):]
        elif compressed and value.startswith("Z1:"):
            value = decode_record(key, value)
        remaining -= len(value.encode("utf-8"))
        if remaining < 0:
            raise ValueError("Entpackter Katalog größer als 16 MiB.")
        records[key] = value
    validate_topics(records)
    return records


def mo_bytes(entries, compress=False):
    validate_topics(entries)
    records = {"": HEADER, **entries}
    if any("\0" in k or "\0" in v or len(k.encode("utf-8")) > 4096 for k, v in records.items()):
        raise ValueError("Nullbyte oder msgid länger als 4096 Bytes.")
    if records[""].startswith(Z1_HEADER):
        raise ValueError("Reservierter Z1-Dateikopf im PO-Katalog.")
    if compress:
        if sum(len(v.encode("utf-8")) for v in records.values()) > MAX_EXPANDED:
            raise ValueError("Entpackter Katalog größer als 16 MiB.")
        records = {k: encode_record(k, v) if k else Z1_HEADER + v for k, v in records.items()}
    pairs = sorted((k.encode("utf-8"), v.encode("utf-8")) for k, v in records.items())
    n = len(pairs)
    if n > 16384:
        raise ValueError("Zu viele Einträge für HELP.EXE.")
    header = struct.pack("<7I", 0x950412de, 0, n, 28, 28+8*n, 0, 0)
    descriptors, strings = bytearray(), bytearray()
    for column in zip(*pairs):
        for data in column:
            if b"\0" in data:
                raise ValueError("Nullbytes sind nicht erlaubt.")
            descriptors.extend(struct.pack("<II", len(data), 28+16*n+len(strings)))
            strings.extend(data + b"\0")
    result = header + descriptors + strings
    if len(result) > LIMIT:
        raise ValueError("Der Katalog überschreitet das Limit von 2 MiB für HELP.EXE.")
    return result


def atomic(path, data):
    path = Path(path)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        name = tmp.name
        try:
            tmp.write(data)
            tmp.flush()
            os.fsync(tmp.fileno())
        except Exception:
            tmp.close()
            os.unlink(name)
            raise
    try:
        os.replace(name, path)
    except Exception:
        os.unlink(name)
        raise


def compile_po(source, target, compress=False):
    if Path(source).resolve() == Path(target).resolve():
        raise ValueError("PO und MO benötigen unterschiedliche Dateinamen.")
    atomic(target, mo_bytes(read_po(source), compress=compress))


def resolve_id(entries, current, ref):
    """Match HELP.EXE: exact key, page-relative path, then catalog root."""
    if not ref:
        return None
    if ref in entries:
        return ref
    names = by_name(entries)
    if ref in names:
        return names[ref]
    if ref == "index":
        return home_id(entries)
    if ref.startswith("/") or ":" in ref.split("/")[0]:
        return None
    folder = posixpath.dirname(split_id(current)[0])
    relative = posixpath.join(folder, ref)
    for candidate in (relative, posixpath.normpath(relative), "/" + ref):
        if candidate in names:
            return names[candidate]
    return None


def preview_components():
    from PyQt5 import QtCore as C, QtGui as G, QtWidgets as Q

    def image_data(value):
        # Apply the same size limits and bitmap formats as the guest viewer.
        if len(value) > LIMIT:
            return G.QImage()
        try:
            raw = base64.b64decode("".join(value.split()), validate=True)
        except ValueError:
            return G.QImage()
        data = C.QBuffer()
        data.setData(raw)
        data.open(C.QIODevice.ReadOnly)
        reader = G.QImageReader(data)
        if bytes(reader.format()).lower() not in (b"png", b"gif", b"jpeg", b"jpg", b"bmp", b"ico"):
            return G.QImage()
        size = reader.size()
        if not size.isValid() or size.width() > 800 or size.height() > 600:
            return G.QImage()
        return reader.read()

    def asset_image(value):
        # A msgid need not have an extension. Test the stored data, not its name.
        if len(value) < 16 or "<" in value:
            return G.QImage()
        return image_data(value)

    class CatalogDocument(G.QTextDocument):
        """One isolated resource cache per page. Never use Qt's file fallback."""
        def __init__(self, parent, entries, key):
            super().__init__(parent)
            self.entries = entries
            self.key = key
            self.images = {}
            self.missing = set()
            self.setDocumentMargin(14)
            self.setDefaultStyleSheet("""
                body { color: #1c2838; font-size: 15px; }
                h1 { font-size: 26px; margin-top: 6px; margin-bottom: 12px; }
                h2 { font-size: 22px; margin-top: 16px; margin-bottom: 8px; }
                h3 { font-size: 19px; margin-bottom: 6px; }
                h4 { font-size: 16px; margin-bottom: 6px; }
                a { color: #004cad; }
                td, th { padding: 4px; }
            """)

        def loadResource(self, kind, url):
            if kind != G.QTextDocument.ImageResource:
                return C.QVariant()
            ref = unquote(url.toString(C.QUrl.FullyEncoded))
            inline = ref.lower().startswith("data:image/") and ";base64," in ref[:80].lower()
            key = ref if inline else resolve_id(self.entries, self.key, ref)
            if key not in self.images:
                value = ref.partition(",")[2] if inline else self.entries.get(key, "")
                self.images[key] = image_data(value)
            img = self.images[key]
            if img.isNull():
                self.missing.add("Base64" if inline else ref)
                # A non-null placeholder prevents Qt trying a local filename.
                img = G.QImage(18, 18, G.QImage.Format_RGB32)
                img.fill(G.QColor("#fff0ed"))
                painter = G.QPainter(img)
                painter.setPen(G.QPen(G.QColor("#ac3924"), 2))
                painter.drawLine(4, 4, 13, 13)
                painter.drawLine(4, 13, 13, 4)
                painter.end()
            self.addResource(kind, url, img)
            return img

    return CatalogDocument, asset_image


def editor_class():
    from PyQt5 import QtCore as C, QtGui as G, QtWidgets as Q
    CatalogDocument, asset_image = preview_components()

    class HtmlSource(Q.QPlainTextEdit):
        def wheelEvent(self, event):
            if event.modifiers() & C.Qt.ShiftModifier and event.angleDelta().y():
                bar = self.horizontalScrollBar()
                delta = event.pixelDelta().y() or round(event.angleDelta().y() * bar.singleStep() / 40)
                bar.setValue(bar.value() - delta)
                event.accept()
                return
            super().wheelEvent(event)

    class TargetDialog(Q.QDialog):
        def __init__(self, parent, picture, selected):
            super().__init__(parent)
            self.setWindowTitle("Bild einfügen" if picture else "Link einfügen")
            self.resize(490, 395)
            layout = Q.QVBoxLayout(self)
            layout.addWidget(Q.QLabel("Bild auswählen (msgid)" if picture
                                      else "Zielseite auswählen (msgid)"))
            self.search = Q.QLineEdit()
            self.search.setClearButtonEnabled(True)
            self.search.setPlaceholderText("Kennungen filtern …")
            layout.addWidget(self.search)
            self.choices = Q.QListWidget()
            self.choices.setIconSize(C.QSize(48, 40))
            self.choices.setSpacing(2)
            layout.addWidget(self.choices, 1)
            for key, value in parent.entries.items():
                if not key or split_id(key)[0] == TOC:
                    continue
                image = asset_image(value)
                is_image = not image.isNull()
                if is_image != picture:
                    continue
                item = Q.QListWidgetItem(key, self.choices)
                if picture:
                    thumb = image.scaled(48, 40, C.Qt.KeepAspectRatio, C.Qt.SmoothTransformation)
                    item.setIcon(G.QIcon(G.QPixmap.fromImage(thumb)))
                    item.setToolTip(f"{image.width()} × {image.height()} Pixel")
            self.hint = Q.QLabel()
            self.hint.setWordWrap(True)
            layout.addWidget(self.hint)
            self.caption = Q.QLineEdit()
            if not picture and not selected:
                layout.addWidget(Q.QLabel("Linktext"))
                self.caption.setPlaceholderText("Ohne Eingabe wird die msgid verwendet.")
                layout.addWidget(self.caption)
            buttons = Q.QDialogButtonBox(Q.QDialogButtonBox.Ok | Q.QDialogButtonBox.Cancel)
            self.insert = buttons.button(Q.QDialogButtonBox.Ok)
            self.insert.setText("Einfügen")
            self.insert.setDefault(True)
            buttons.button(Q.QDialogButtonBox.Cancel).setText("Abbrechen")
            buttons.accepted.connect(self.accept)
            buttons.rejected.connect(self.reject)
            layout.addWidget(buttons)
            self.choices.itemDoubleClicked.connect(lambda _: self.accept())
            self.search.textChanged.connect(self.filter_items)
            self.filter_items("")
            if not self.choices.count():
                self.hint.setText("Lege mit New und Image einen Bildeintrag an und speichere ihn mit Save."
                                  if picture else "Speichere zuerst eine Hilfeseite mit Save.")
            self.search.setFocus()

        def filter_items(self, term):
            first = -1
            for i in range(self.choices.count()):
                item = self.choices.item(i)
                match = term.casefold() in item.text().casefold()
                item.setHidden(not match)
                if match and first == -1:
                    first = i
            self.choices.setCurrentRow(first)
            self.insert.setEnabled(first >= 0)
            self.hint.setVisible(first < 0)
            if self.choices.count():
                self.hint.setText("Keine passende msgid gefunden.")

        def accept(self):
            item = self.choices.currentItem()
            if item is not None and not item.isHidden():
                self.key = item.text()
                super().accept()

    class Editor(Q.QMainWindow):
        def __init__(self, path=None):
            super().__init__()
            self.resize(1240, 710)
            self.path = None
            self.entries = {}
            self.current = None
            self.history = []
            area = Q.QWidget()
            self.setCentralWidget(area)
            grid = Q.QGridLayout(area)
            grid.setContentsMargins(12, 12, 12, 6)
            grid.setSpacing(9)
            grid.addWidget(Q.QLabel("msgid"), 0, 0)
            self.key = Q.QLineEdit()
            self.key.setPlaceholderText("index   /   /foo/bar.html   /   /img/bild.png")
            self.key.setMinimumHeight(30)
            grid.addWidget(self.key, 0, 1)
            grid.addWidget(Q.QLabel("Thema"), 1, 0)
            self.title = Q.QLineEdit()
            self.title.setMinimumHeight(30)
            self.title.setPlaceholderText("Titel der aktuellen Hilfeseite")
            grid.addWidget(self.title, 1, 1)
            toc = Q.QPushButton("index.toc")
            toc.setToolTip("Inhaltsverzeichnis öffnen oder aus den vorhandenen Themen anlegen")
            toc.clicked.connect(self.open_toc)
            grid.addWidget(toc, 1, 2, 1, 2)
            self.back = Q.QPushButton("Zurück")
            self.back.setShortcut("Alt+Left")
            self.back.clicked.connect(self.go_back)
            self.home = Q.QPushButton("Index")
            self.home.clicked.connect(lambda: self.navigate("index"))
            grid.addWidget(self.back, 0, 2)
            grid.addWidget(self.home, 0, 3)
            grid.setColumnStretch(1, 1)

            self.text = HtmlSource()
            self.text.setLineWrapMode(Q.QPlainTextEdit.NoWrap)
            self.text.setHorizontalScrollBarPolicy(C.Qt.ScrollBarAlwaysOn)
            self.text.setVerticalScrollBarPolicy(C.Qt.ScrollBarAlwaysOn)
            mono = G.QFont("Consolas", 11)
            mono.setStyleHint(G.QFont.Monospace)
            self.text.setFont(mono)
            self.text.setTabStopDistance(32)
            self.text.setPlaceholderText("HTML für diese Hilfeseite eingeben …")
            self.text.document().setDocumentMargin(9)
            self.preview = Q.QTextBrowser()
            self.preview.setOpenLinks(False)
            self.preview.setOpenExternalLinks(False)
            self.preview.setStyleSheet("QTextBrowser { background: white; color: #18202b; }")
            self.preview.anchorClicked.connect(self.follow_link)
            self.ids = Q.QListWidget()
            self.ids.setSpacing(2)
            self.splitter = Q.QSplitter(C.Qt.Horizontal)
            self.splitter.setHandleWidth(8)
            self.splitter.setStyleSheet("""
                QSplitter::handle:horizontal { background: #d3dae2; margin: 0 2px; }
                QSplitter::handle:horizontal:hover { background: #448bcc; }
            """)
            self.splitter.setChildrenCollapsible(False)
            for title, widget in (("msgstr · HTML", self.text), ("Vorschau", self.preview),
                                  ("Einträge", self.ids)):
                pane = Q.QWidget()
                layout = Q.QVBoxLayout(pane)
                layout.setContentsMargins(0, 0, 0, 0)
                label = Q.QLabel(title)
                label.setStyleSheet("font-weight: bold; padding: 3px 0;")
                header = Q.QHBoxLayout()
                header.addWidget(label)
                if widget is self.text:
                    self.build_toolbar()
                    header.addWidget(self.toolbar, 1)
                else:
                    label.setMinimumHeight(self.toolbar.sizeHint().height())
                layout.addLayout(header)
                layout.addWidget(widget)
                self.splitter.addWidget(pane)
            self.splitter.setSizes([450, 490, 260])
            grid.addWidget(self.splitter, 2, 0, 1, 4)
            grid.setRowStretch(2, 1)
            self.statusBar().setSizeGripEnabled(True)
            self.preview_timer = C.QTimer(self)
            self.preview_timer.setSingleShot(True)
            self.preview_timer.setInterval(140)
            self.preview_timer.timeout.connect(self.refresh_preview)
            self.text.textChanged.connect(self.preview_timer.start)
            self.key.textChanged.connect(lambda _: self.preview_timer.start())
            row = Q.QHBoxLayout()
            grid.addLayout(row, 3, 0, 1, 4)
            for name, method in (("Image", self.image), ("Save", self.save),
                                 ("New", self.new), ("Delete", self.delete),
                                 ("Open PO", self.open_po), ("New PO", self.blank),
                                 ("Create", self.create)):
                if name == "New":
                    row.addSpacing(32)
                if name == "Open PO":
                    row.addStretch()
                button = Q.QPushButton(name)
                button.setMinimumHeight(31)
                if name == "Image":
                    button.setToolTip("Bilddatei als Base64 in den aktuellen Eintrag laden")
                if name == "Create":
                    button.setToolTip("Gespeicherte PO-Datei als MO-Datei speichern unter …")
                    button.setStyleSheet("QPushButton { background: #185ba4; color: white; "
                                         "border: 1px solid #134f8d; padding: 4px 18px; } "
                                         "QPushButton:hover { background: #216cbc; } "
                                         "QPushButton:pressed { background: #103f79; }")
                button.clicked.connect(method)
                row.addWidget(button)
            self.ids.currentTextChanged.connect(self.choose)
            self.build_menus()
            self.select(None)
            if path:
                self.load(Path(path))

        def build_menus(self):
            bar = self.menuBar()
            bar.setNativeMenuBar(False)
            file_menu = bar.addMenu("File")
            edit_menu = bar.addMenu("Edit")
            help_menu = bar.addMenu("Help")
            self.commands = {}

            def add(menu, name, shortcut, callback):
                action = menu.addAction(name)
                action.setShortcut(G.QKeySequence(shortcut))
                action.triggered.connect(callback)
                self.commands[name] = action

            add(file_menu, "New", "Ctrl+N", self.new)
            add(file_menu, "Open", "Ctrl+O", self.open_po)
            add(file_menu, "Save", "Ctrl+S", self.save)
            file_menu.addSeparator()
            add(file_menu, "Exit", "Ctrl+F4", self.close)
            for title, key, method in (
                    ("Undo", "Z", "undo"), ("Redo", "Y", "redo"),
                    ("Cut", "X", "cut"), ("Copy", "C", "copy"),
                    ("Paste", "V", "paste"), ("Select All", "A", "selectAll")):
                if title in ("Cut", "Select All"):
                    edit_menu.addSeparator()
                add(edit_menu, title, "Ctrl+" + key,
                    lambda checked=False, op=method: self.edit_command(op))
            edit_menu.addSeparator()
            self.compress_text = edit_menu.addAction("Compress Text")
            self.compress_text.setCheckable(True)
            self.compress_text.setStatusTip("HTML beim Erstellen der MO-Datei komprimieren")
            add(help_menu, "About ...", "F1", self.about)

        def edit_command(self, command):
            target = self.focusWidget()
            if target not in (self.key, self.title, self.text, self.preview):
                target = self.text
            if target is self.preview and command not in ("copy", "selectAll"):
                return
            getattr(target, command)()

        def about(self):
            Q.QMessageBox.about(self, "About ...", "<b>ReactOS DE Help Editor 258</b><p>"
                                "Qt5-Editor für HTML-Hilfeseiten und GNU-gettext-Kataloge."
                                "<p>Compress Text speichert Hilfetexte im Z1-Format für "
                                "HELP.EXE und help_viewer.py ab Version 257.")

        def build_toolbar(self):
            self.toolbar = Q.QToolBar("HTML", self)
            self.toolbar.setMovable(False)
            self.toolbar.setToolButtonStyle(C.Qt.ToolButtonTextOnly)
            self.toolbar.setStyleSheet("""
                QToolBar { border: none; spacing: 3px; padding: 1px; }
                QToolButton { padding: 3px 6px; min-width: 17px; border: 1px solid transparent; }
                QToolButton:hover { border: 1px solid #759fc8; }
                QToolButton:checked, QToolButton:pressed {
                    background-color: #d7eaff; border: 1px solid #6997c8; color: #0c4078;
                }
            """)
            self.actions_html = {}
            for tag, title, description, shortcut in (
                    ("b", "B", "Fett", "Ctrl+B"),
                    ("i", "I", "Kursiv", "Ctrl+I"),
                    ("u", "U", "Unterstrichen", "Ctrl+U"),
                    ("a", "Link …", "Link zu einer msgid", "Ctrl+K"),
                    ("img", "Bild …", "Bild aus dem Katalog", "Ctrl+Shift+I")):
                if tag == "a":
                    self.toolbar.addSeparator()
                action = self.toolbar.addAction(title)
                self.actions_html[tag] = action
                action.setToolTip(f"{description} ({shortcut})")
                action.setShortcut(G.QKeySequence(shortcut))
                action.setShortcutContext(C.Qt.WidgetShortcut)
                self.text.addAction(action)
                button = self.toolbar.widgetForAction(action)
                button.setAccessibleName(description)
                button.setFocusPolicy(C.Qt.NoFocus)
                if tag in ("b", "i", "u"):
                    action.setCheckable(True)
                    font = button.font()
                    font.setBold(tag == "b")
                    font.setItalic(tag == "i")
                    font.setUnderline(tag == "u")
                    font.setPointSize(12)
                    button.setFont(font)
                    action.triggered.connect(lambda _, t=tag: self.toggle_format(t))
                else:
                    action.triggered.connect(lambda _, t=tag: self.insert_target(t == "img"))
            self.text.selectionChanged.connect(self.update_toolbar)
            self.text.textChanged.connect(self.update_toolbar)
            self.update_toolbar()

        def surrounding_tags(self, cursor):
            """Find matching formatting pairs directly around the marked text.

            QTextCursor offsets count UTF-16 units. Do not slice Python strings
            with them, especially when a page contains non-BMP characters.
            """
            start, end = cursor.selectionStart(), cursor.selectionEnd()
            stop = self.text.document().characterCount() - 1
            probe = G.QTextCursor(cursor)
            tags = {}
            while start >= 3 and end + 4 <= stop:
                probe.setPosition(start - 3)
                probe.setPosition(start, G.QTextCursor.KeepAnchor)
                opening = probe.selectedText().lower()
                if opening not in ("<b>", "<i>", "<u>"):
                    break
                tag = opening[1]
                probe.setPosition(end)
                probe.setPosition(end + 4, G.QTextCursor.KeepAnchor)
                if probe.selectedText().lower() != f"</{tag}>":
                    break
                tags.setdefault(tag, (start, end))
                start -= 3
                end += 4
            return tags

        def update_toolbar(self):
            cursor = self.text.textCursor()
            enabled = not getattr(self, "editing_image", False)
            tags = self.surrounding_tags(cursor) if enabled and cursor.hasSelection() else {}
            for tag, action in self.actions_html.items():
                if action.isCheckable():
                    action.setEnabled(enabled and cursor.hasSelection())
                    action.setChecked(tag in tags)
                else:
                    action.setEnabled(enabled)

        def wrap_selection(self, opening, closing, remove=None):
            cursor = self.text.textCursor()
            start, end = cursor.selectionStart(), cursor.selectionEnd()
            left, right = remove or (start, end)
            # Edit the right edge first, so positions to its left stay valid.
            cursor.beginEditBlock()
            cursor.setPosition(right)
            if remove:
                cursor.setPosition(right + len(closing), G.QTextCursor.KeepAnchor)
                cursor.removeSelectedText()
                cursor.setPosition(left - len(opening))
                cursor.setPosition(left, G.QTextCursor.KeepAnchor)
                cursor.removeSelectedText()
            else:
                cursor.insertText(closing)
                cursor.setPosition(left)
                cursor.insertText(opening)
            shift = cursor.position() - left
            cursor.endEditBlock()
            cursor.setPosition(start + shift)
            cursor.setPosition(end + shift, G.QTextCursor.KeepAnchor)
            self.text.setTextCursor(cursor)
            self.text.setFocus()
            self.update_toolbar()

        def toggle_format(self, tag):
            cursor = self.text.textCursor()
            if cursor.hasSelection():
                pair = self.surrounding_tags(cursor).get(tag)
                self.wrap_selection(f"<{tag}>", f"</{tag}>", pair)

        def insert_target(self, picture):
            cursor = self.text.textCursor()
            dialog = TargetDialog(self, picture, cursor.hasSelection())
            try:
                if dialog.exec_() != Q.QDialog.Accepted:
                    return
                name, title = split_id(dialog.key)
                target = escape(name, quote=True)
                if picture:
                    cursor.insertText(f'<img src="{target}"></img>')
                elif cursor.hasSelection():
                    self.wrap_selection(f'<a href="{target}">', '</a>')
                    return
                else:
                    label = escape(dialog.caption.text().strip() or title or name, quote=False)
                    cursor.insertText(f'<a href="{target}">{label}</a>')
                self.text.setTextCursor(cursor)
            finally:
                dialog.deleteLater()
                self.text.setFocus()

        def refresh_preview(self, reset=False):
            self.preview_timer.stop()
            bar = self.preview.verticalScrollBar()
            scroll = 0 if reset else bar.value()
            key = self.key.text().strip()
            value = self.text.toPlainText()
            old = self.preview.document()
            # The editor owns the document. Defer disposal until the current
            # mouse event has returned from anchorClicked.
            doc = CatalogDocument(self, self.entries, key)
            self.preview.setDocument(doc)
            if isinstance(old, CatalogDocument):
                old.deleteLater()
            # Show the decoded asset itself when selecting an image record.
            asset = key.lower().endswith((".bmp", ".png", ".gif", ".ico", ".jpg", ".jpeg"))
            img = asset_image(value)
            self.editing_image = key == TOC or not img.isNull() or (asset and "<" not in value)
            self.update_toolbar()
            if key == TOC:
                doc.setPlainText(value)
            elif self.editing_image:
                if img.isNull():
                    doc.setPlainText("Keine gültigen Base64-Bilddaten.")
                else:
                    doc.addResource(G.QTextDocument.ImageResource, C.QUrl("asset:current"), img)
                    doc.setHtml('<center><img src="asset:current"><p>'
                                f'{img.width()} × {img.height()} Pixel</p></center>')
            elif not value:
                doc.setPlainText("Die Vorschau aktualisiert sich beim Schreiben.")
            else:
                doc.setHtml(value)
            self.preview.moveCursor(G.QTextCursor.Start)
            doc.size()  # Finish layout and resource requests before restoring scroll.
            bar.setValue(scroll)
            if self.statusBar().currentMessage().startswith("Bild fehlt"):
                self.statusBar().clearMessage()
            if doc.missing:
                self.statusBar().showMessage("Bild fehlt oder ist ungültig – " +
                                             ", ".join(sorted(doc.missing))[:180], 6000)

        def follow_link(self, url):
            ref, _, fragment = url.toString(C.QUrl.FullyEncoded).partition("#")
            self.navigate(unquote(ref), unquote(fragment))

        def navigate(self, ref, anchor=""):
            origin = self.key.text().strip()
            target = resolve_id(self.entries, origin, ref) if ref else self.current
            if ref and not target:
                self.statusBar().showMessage(f"Keine passende msgid für {ref}", 6000)
                return
            scroll = self.preview.verticalScrollBar().value()
            if target != self.current:
                if not self.confirm():
                    return
                if self.current and self.current != target:
                    self.history.append((self.current, scroll))
                    self.history = self.history[-64:]
                self.select(target)
            elif self.preview_timer.isActive():
                self.refresh_preview()
            if anchor:
                self.preview.scrollToAnchor(anchor)
            else:
                self.preview.verticalScrollBar().setValue(0)
            self.preview.setFocus()

        def go_back(self):
            if not self.history or not self.confirm():
                return
            # Saving a renamed entry can prune obsolete history items.
            if self.history:
                key, pos = self.history.pop()
                self.select(key)
                self.preview.verticalScrollBar().setValue(pos)

        def select(self, key):
            self.current = key
            self.ids.blockSignals(True)
            self.ids.clear()
            for entry in self.entries:
                if entry:
                    item = Q.QListWidgetItem(entry, self.ids)
                    item.setToolTip(entry)
            matches = self.ids.findItems(key or "", C.Qt.MatchExactly | C.Qt.MatchCaseSensitive)
            self.ids.setCurrentItem(matches[0] if matches else None)
            self.ids.blockSignals(False)
            name, title = split_id(key)
            self.key.setText(name)
            self.title.setText(title)
            self.text.setPlainText(self.entries.get(key, ""))
            self.setWindowTitle(f"{self.path or 'Neuer Katalog'} – ReactOS DE Help")
            self.key.setFocus()
            self.history = [(k, pos) for k, pos in self.history if k in self.entries]
            self.back.setEnabled(bool(self.history))
            self.home.setEnabled(bool(home_id(self.entries)))
            self.statusBar().clearMessage()
            self.refresh_preview(reset=True)

        def error(self, exc):
            Q.QMessageBox.warning(self, "ReactOS DE Help", str(exc))
            return False

        def confirm(self):
            if ((self.key.text(), self.title.text()) == split_id(self.current) and
                    self.text.toPlainText() == self.entries.get(self.current, "")):
                return True
            m = Q.QMessageBox
            answer = m.question(self, "Eintrag", "Änderungen speichern?",
                                m.Save | m.Discard | m.Cancel, m.Save)
            return answer == m.Discard or (answer == m.Save and self.save())

        def choose(self, key):
            if key and key != self.current:
                if self.confirm():
                    self.select(key)
                else:
                    self.ids.blockSignals(True)
                    matches = self.ids.findItems(self.current or "", C.Qt.MatchExactly | C.Qt.MatchCaseSensitive)
                    self.ids.setCurrentItem(matches[0] if matches else None)
                    self.ids.blockSignals(False)

        def new(self):
            if self.confirm():
                self.select(None)

        def open_toc(self):
            if not self.confirm():
                return
            toc = by_name(self.entries).get(TOC)
            self.select(toc)
            if not toc:
                self.key.setText(TOC)
                lines = []
                for _, label, name, key in toc_rows(self.entries):
                    if not is_image_record(self.entries[key]):
                        lines.append(f"{label}<{name}>")
                self.text.setPlainText("\n".join(lines))
                self.refresh_preview(reset=True)
            self.text.setFocus()

        def blank(self):
            if self.confirm():
                self.entries = {}
                self.path = None
                self.select(None)

        def load(self, path):
            try:
                entries = read_po(path)
                by_name(entries)
            except (OSError, ValueError) as e:
                return self.error(e)
            self.path, self.entries = path, entries
            self.select(home_id(entries) or next((k for k in entries if k), None))

        def open_po(self):
            path = Q.QFileDialog.getOpenFileName(self, "Open PO", "", "GNU gettext (*.po)")[0]
            if path and self.confirm():
                self.load(Path(path))

        def commit(self, entries, key):
            path = self.path
            if not path:
                name = Q.QFileDialog.getSaveFileName(self, "Save PO", "HELP.po",
                                                      "GNU gettext (*.po)")[0]
                if not name:
                    return False
                path = Path(name)
            try:
                atomic(path, po_text(entries).encode("utf-8"))
            except (OSError, ValueError) as e:
                return self.error(e)
            self.path, self.entries = path, entries
            self.select(key)
            self.statusBar().showMessage(f"Gespeichert   {path}", 6000)
            return True

        def save(self):
            name, title = self.key.text().strip(), self.title.text().strip()
            if name == "<index.toc>":
                name = TOC
            if not name or any(ch in name + title for ch in "<>\t\r\n"):
                return self.error("Bitte einen Namen und optional ein Thema ohne spitze Klammern eingeben.")
            if by_name(self.entries).get(name) not in (None, self.current):
                return self.error("Dieser interne Name ist bereits vergeben.")
            key = make_id(name, title)
            if (name, title) == split_id(self.current):
                key = self.current
            entries = dict(self.entries)
            if self.current and self.current != key:
                del entries[self.current]
            entries[key] = self.text.toPlainText()
            rename_toc(entries, self.current, key)
            return self.commit(entries, key)

        def delete(self):
            key = self.current
            if key and Q.QMessageBox.question(self, "Delete", f"„{key}“ löschen?",
                    Q.QMessageBox.Yes | Q.QMessageBox.No, Q.QMessageBox.No) == Q.QMessageBox.Yes:
                self.commit({k: v for k, v in self.entries.items() if k != key}, None)

        def image(self):
            name = Q.QFileDialog.getOpenFileName(self, "Image", "",
                        "Bilder (*.png *.bmp *.gif *.jpg *.jpeg *.ico)")[0]
            if not name:
                return
            try:
                path = Path(name)
                if path.stat().st_size > LIMIT * 3 // 4:
                    raise ValueError("Das Bild ist für den MO-Katalog zu groß.")
                reader = G.QImageReader(name)
                size = reader.size()
                if not size.isValid() or size.width() > 800 or size.height() > 600:
                    raise ValueError("Bitte ein gültiges Bild bis 800 × 600 Pixel wählen.")
                if reader.read().isNull():
                    raise ValueError("Die Bilddatei konnte nicht gelesen werden.")
                data = base64.b64encode(path.read_bytes()).decode("ascii")
            except (OSError, ValueError) as e:
                return self.error(e)
            if self.text.toPlainText() and Q.QMessageBox.question(
                    self, "Image", "Aktuellen Text durch Base64-Bilddaten ersetzen?") != Q.QMessageBox.Yes:
                return
            if not self.key.text():
                self.key.setText("/img/" + path.name)
            self.text.setPlainText(data)
            self.refresh_preview(reset=True)

        def create(self):
            suggested = self.path.with_suffix(".mo") if self.path else Path("HELP.mo")
            name, _ = Q.QFileDialog.getSaveFileName(
                self, "Speichern unter – MO-Datei", str(suggested), "GNU gettext (*.mo)")
            if not name:
                return False
            target = Path(name)
            if target.suffix.lower() == ".po":
                return self.error("Bitte als Ziel eine MO-Datei wählen.")
            if target.suffix.lower() != ".mo":
                target = Path(name + ".mo")
                # The native dialog checked the unextended path only.
                if target.exists() and Q.QMessageBox.question(
                        self, "Speichern unter", f"„{target}“ ersetzen?",
                        Q.QMessageBox.Yes | Q.QMessageBox.No,
                        Q.QMessageBox.No) != Q.QMessageBox.Yes:
                    return False
            if not self.confirm():
                return False
            if not self.path:
                return self.error("Bitte zuerst den PO-Katalog speichern.")
            try:
                compile_po(self.path, target, compress=self.compress_text.isChecked())
            except (OSError, ValueError) as e:
                return self.error(e)
            self.statusBar().showMessage(f"MO erstellt   {target}")
            return True

        def closeEvent(self, event):
            if self.confirm():
                event.accept()
            else:
                event.ignore()
    return Editor


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compile", action="store_true")
    parser.add_argument("--compress", action="store_true", help="Z1-Textkompression aktivieren")
    parser.add_argument("po", type=Path, nargs="?")
    parser.add_argument("mo", type=Path, nargs="?")
    args = parser.parse_args()
    if args.compile:
        if not args.po:
            parser.error("PO-Datei fehlt")
        compile_po(args.po, args.mo or args.po.with_suffix(".mo"), compress=args.compress)
    else:
        import sys
        from PyQt5.QtWidgets import QApplication
        app = QApplication(sys.argv[:1])
        window = editor_class()(args.po)
        window.compress_text.setChecked(args.compress)
        window.show()
        sys.exit(app.exec_())


if __name__ == "__main__":
    main()
