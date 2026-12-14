"""Read-only Qt5 viewer for ReactOS DE Help. Run python help_viewer.py [HELP.MO]."""
import argparse
from pathlib import Path
import sys
from urllib.parse import unquote

from PyQt5 import QtCore as C, QtGui as G, QtWidgets as Q
if __package__:
    from .help_editor import preview_components, read_mo, resolve_id, home_id, toc_rows, split_id
else:
    from help_editor import preview_components, read_mo, resolve_id, home_id, toc_rows, split_id

CatalogDocument, asset_image = preview_components()


class Viewer(Q.QMainWindow):
    def __init__(self, path=None):
        super().__init__()
        self.setWindowTitle("ReactOS DE Help Viewer")
        self.resize(960, 660)
        self.entries = {}
        self.path = self.current = None
        self.history = []
        self.future = []

        bar = self.menuBar()
        bar.setNativeMenuBar(False)
        file_menu = bar.addMenu("File")
        file_menu.addAction("Open", self.open_file, G.QKeySequence("Ctrl+O"))
        file_menu.addSeparator()
        file_menu.addAction("Exit", self.close, G.QKeySequence("Ctrl+F4"))
        bar.addMenu("Help").addAction("About ...", self.about, G.QKeySequence("F1"))
        nav = self.addToolBar("Navigation")
        nav.setMovable(False)
        nav.setStyleSheet("QToolButton {padding: 6px 10px;} QToolBar {spacing: 4px;}")
        nav.addAction(file_menu.actions()[0])
        nav.addSeparator()
        self.back = nav.addAction("Zurück", lambda: self.step(self.history, self.future))
        self.back.setShortcut("Alt+Left")
        self.forward = nav.addAction("Vor", lambda: self.step(self.future, self.history))
        self.forward.setShortcut("Alt+Right")
        self.home = nav.addAction("Index", lambda: self.navigate(home_id(self.entries)))
        self.home.setShortcut("Alt+Home")
        self.reload = nav.addAction("Neu laden", lambda: self.load(self.path, self.current))
        self.reload.setShortcut("F5")

        self.splitter = Q.QSplitter(C.Qt.Horizontal)
        self.setCentralWidget(self.splitter)
        self.splitter.setChildrenCollapsible(False)
        self.splitter.setHandleWidth(7)
        panel = Q.QWidget()
        layout = Q.QVBoxLayout(panel)
        layout.setContentsMargins(10, 8, 0, 0)
        self.search = Q.QLineEdit()
        self.search.setPlaceholderText("Einträge filtern …")
        self.search.setClearButtonEnabled(True)
        self.search.setMinimumHeight(30)
        self.search.textChanged.connect(self.filter_ids)
        self.search.returnPressed.connect(self.open_match)
        Q.QShortcut(G.QKeySequence("Ctrl+F"), self, activated=self.focus_filter)
        Q.QShortcut(G.QKeySequence("Esc"), self.search, activated=self.search.clear,
                    context=C.Qt.WidgetShortcut)
        self.ids = Q.QTreeWidget()
        self.ids.setHeaderHidden(True)
        self.ids.header().setStretchLastSection(False)
        self.ids.header().setSectionResizeMode(0, Q.QHeaderView.ResizeToContents)
        self.ids.setUniformRowHeights(True)
        self.ids.setIndentation(17)
        self.ids.setStyleSheet("QTreeView::item {height: 26px;}")
        self.ids.setExpandsOnDoubleClick(False)
        self.ids.currentItemChanged.connect(self.choose)
        self.items = []
        self.expanded = None
        self.by_key = {}
        layout.addWidget(self.search)
        layout.addWidget(self.ids, 1)
        self.splitter.addWidget(panel)
        self.preview = Q.QTextBrowser()
        self.preview.setOpenLinks(False)
        self.preview.setOpenExternalLinks(False)
        self.preview.setStyleSheet("QTextBrowser { background: white; color: #18202b; }")
        self.preview.anchorClicked.connect(self.follow_link)
        self.splitter.addWidget(self.preview)
        self.splitter.setSizes([305, 655])
        self.splitter.setStyleSheet("QSplitter::handle:hover { background: #448bcc; }")
        self.splitter.setStretchFactor(1, 1)
        self.preview.setHtml("<h2>ReactOS DE Help</h2>Mit <b>File → Open</b> oder "
                             "<b>Strg+O</b> eine MO-Datei öffnen.")
        self.update_buttons()
        if path:
            self.load(path)

    def about(self):
        Q.QMessageBox.about(self, "About ...", "<b>ReactOS DE Help Viewer 258</b>"
                            "<p>Lokale HTML-Hilfe aus MO-Katalogen mit optionaler Z1-Kompression.")

    def update_buttons(self):
        self.home.setEnabled(bool(self.entries))
        self.reload.setEnabled(bool(self.path))
        self.back.setEnabled(bool(self.history))
        self.forward.setEnabled(bool(self.future))

    def open_file(self):
        path = Q.QFileDialog.getOpenFileName(self, "Open MO", str(self.path or ""),
                                              "GNU gettext (*.mo *.MO)")[0]
        if path:
            self.load(path)

    def load(self, path, key="index"):
        try:
            entries = read_mo(path)
        except (OSError, ValueError) as error:
            Q.QMessageBox.warning(self, "Open MO", str(error))
            return False
        self.entries, self.path = entries, Path(path)
        self.history.clear()
        self.future.clear()
        self.search.clear()
        self.build_tree()
        self.setWindowTitle(f"{self.path.name} – ReactOS DE Help Viewer")
        self.display(key if key and key in entries else home_id(entries))
        return True

    def build_tree(self):
        self.items = []
        self.by_key = {}
        self.expanded = None
        stack = []
        with C.QSignalBlocker(self.ids):
            self.ids.clear()
            for depth, label, name, key in toc_rows(self.entries):
                del stack[depth:]
                parent = stack[-1] if stack else self.ids
                item = Q.QTreeWidgetItem(parent, [label])
                item.setData(0, C.Qt.UserRole, key)
                item.setToolTip(0, key)
                item.setIcon(0, self.style().standardIcon(Q.QStyle.SP_FileIcon))
                if stack:
                    parent.setIcon(0, self.style().standardIcon(Q.QStyle.SP_DirIcon))
                stack.append(item)
                self.items.append((item, (label + " " + name).casefold()))
                self.by_key.setdefault(key, item)
            self.ids.expandAll()

    def choose(self, item, previous):
        if item:
            self.navigate(item.data(0, C.Qt.UserRole))

    def focus_filter(self):
        self.search.setFocus()
        self.search.selectAll()

    def open_match(self):
        term = self.search.text().strip().casefold()
        for item, text in self.items:
            if term in text:
                self.ids.setCurrentItem(item)
                self.ids.setFocus()
                break

    def filter_ids(self, term):
        term = term.strip().casefold()
        if term and self.expanded is None:
            self.expanded = [item.isExpanded() for item, _ in self.items]
        with C.QSignalBlocker(self.ids):
            ancestors = set()
            for item, text in reversed(self.items):
                show = not term or term in text or id(item) in ancestors
                item.setHidden(not show)
                if term and show and item.parent():
                    parent = item.parent()
                    ancestors.add(id(parent))
                    parent.setExpanded(True)
            if not term and self.expanded is not None:
                for (item, _), was_open in zip(self.items, self.expanded):
                    item.setExpanded(was_open)
                self.expanded = None

    def position(self):
        return self.current, self.preview.verticalScrollBar().value()

    def step(self, source, destination):
        if source:
            destination.append(self.position())
            key, offset = source.pop()
            self.display(key, offset)

    def follow_link(self, url):
        ref, _, fragment = url.toString(C.QUrl.FullyEncoded).partition("#")
        key = resolve_id(self.entries, self.current, unquote(ref)) if ref else self.current
        if key:
            self.navigate(key, unquote(fragment))
        else:
            self.statusBar().showMessage(f"Keine passende msgid für {unquote(ref)}", 6000)

    def navigate(self, key, anchor=""):
        if not key or key not in self.entries:
            return
        if self.current and (key != self.current or anchor or self.position()[1]):
            self.history.append(self.position())
            self.history = self.history[-64:]
            self.future.clear()
        self.display(key)
        if anchor:
            self.preview.scrollToAnchor(anchor)

    def display(self, key, offset=0):
        self.current = key
        with C.QSignalBlocker(self.ids):
            item = self.ids.currentItem()
            if not item or item.data(0, C.Qt.UserRole) != key:
                item = self.by_key.get(key)
            if item and item.isHidden():
                self.search.clear()
            self.ids.setCurrentItem(item)
            if item:
                parent = item.parent()
                while parent:
                    parent.setExpanded(True)
                    parent = parent.parent()
                self.ids.scrollToItem(item)
        old = self.preview.document()
        doc = CatalogDocument(self, self.entries, key)
        self.preview.setDocument(doc)
        if isinstance(old, CatalogDocument):
            old.deleteLater()
        value = self.entries[key]
        img = asset_image(value)
        if img.isNull():
            doc.setHtml(value)
        else:
            doc.addResource(G.QTextDocument.ImageResource, C.QUrl("asset:current"), img)
            doc.setHtml(f'<center><img src="asset:current"><p>{img.width()} × '
                        f'{img.height()} Pixel</p></center>')
        self.preview.moveCursor(G.QTextCursor.Start)
        doc.size()
        self.preview.verticalScrollBar().setValue(offset)
        name, title = split_id(key)
        status = f"{self.path.name}    ·    {title or name}"
        if doc.missing:
            status += "    ·    Bild fehlt – " + ", ".join(sorted(doc.missing))[:180]
        self.statusBar().showMessage(status)
        self.update_buttons()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mo", type=Path, nargs="?")
    args = parser.parse_args()
    app = Q.QApplication(sys.argv[:1])
    window = Viewer(args.mo)
    window.show()
    sys.exit(app.exec_())


if __name__ == "__main__":
    main()
