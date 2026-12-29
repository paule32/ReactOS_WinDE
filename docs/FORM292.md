# ReactOS DE – Project 292: Form Designer

Verbindliche Basis: `ReactOS_DE_Stage254_Project291_Source.zip`.

## Object Palette

Die bisherige Komponentenauswahl wird durch die vollständige, geordnete
Liste ersetzt. Standard, Database und Custom behalten getrennte
Scrollpositionen. Ein Klick wählt das Werkzeug; ein anschließender Klick
oder eine Ziehgeste auf der Formularfläche platziert es. F4 zeigt den
entsprechenden WFM-Quellcode. Database-Objekte werden als nichtvisuelle
Komponenten in der Entwurfsansicht dargestellt. Custom bleibt leer.

**Standard (29):** Rectangle, Browse, PushButton, CheckBox, ComboBox,
DateTimePicker, Entryfield, Grid, Image, TextLabel, Line, ListBox, ListView,
Editor, NoteBook, PaintBox, Container, Progress, RadioButton, ReportViewer,
RichEdit, VScrollBar, HScrollBar, Shape, Text, Slider, SpinBox, TabBox, TreeView.

**Database (5):** Query, Table, DataSource, Database, Session.

Vorhandene Komponenten- und Bytecode-IDs bleiben unverändert. Die neuen
IDs werden angehängt. Grid ist in der Palette eindeutig benannt; der
vorhandene Klassenname TABLEGRID bleibt erhalten, GRID ist ein Alias.
Die neuen visuellen Klassen erhalten eine einfache Darstellung im Designer
und in der GUI-Runtime; ihre spezialisierten interaktiven Funktionen sind
noch nicht implementiert. Database ist ein nichtvisueller Objekt-Typ,
noch keine neue Datenbank-Engine.

## Properties / Events

Bei ausgewähltem FORM-Knoten werden 43 Eigenschaften in acht auf- und
zuklappbaren Kategorien angezeigt. Die fetten Kategoriezeilen erstrecken
sich über beide Spalten. Alle Kategorien sind zunächst offen.

| Kategorie | Keys in Anzeigereihenfolge |
| --- | --- |
| Display | background, clientEdge, colorNormal, doubleBuffered, icon, mousePointer, pageno, scrollBar, scrollHOffset, scrollVOffset, systemTheme |
| Window | allowDrop, autoCenter, autoSize, escExit, maximize, mdi, minimize, moveable, showTaskBarButton, sizeable, smallTitle, topMost, windowState |
| Help | contextHelp, helpFile, helpId, showSpeedTip, statusMessage |
| Menu | menuFile, popupMenu, sysMenu |
| Position | height, left, top, width |
| Font | fontBold, fontName, fontSize |
| Misc | metric, text |
| Access | enabled, visible |

Die Komponenteneigenschaften und der bisherige OnClick-Editor bleiben
verfügbar. Tab / Shift+Tab überspringen Kategoriezeilen und eingeklappte
Eigenschaften. Der vertikale Scrollbalken berücksichtigt die tatsächlich
sichtbaren Zeilen. Kategorienstatus und Scrollposition werden pro
offenem Dokument gehalten.

### Property Editor

Der Plus-Button rechts neben jeder Wertzeile öffnet einen modalen
Editor mit Ok und Cancel. Der Wert kann mit Tastatur, Cursor-Tasten,
Home, End, Backspace, Delete und Ctrl+A bearbeitet werden. Enter bestätigt,
Esc verwirft. Cancel verändert den WFM-Quellcode nicht. Ok verwendet
wie der Inline-Editor die bestehende Undo/Redo-Historie.

Für die zusätzlichen 38 Eigenschaften werden explizite WFM-Literale
verwendet: Ganzzahlen, `.T.`, `.F.` oder Zeichenketten mit Anführungszeichen.
Noch nicht gesetzte Eigenschaften werden leer dargestellt; es werden
keine nicht belegten Defaultwerte in die Datei geschrieben. Das bisherige
63-Zeichen-Limit des Property-Editors bleibt bestehen; er ist ein
Einzeilen-Editor. Text und Geometrie behalten ihre vorhandene Validierung.
Die neu gesetzten Werte werden als WIN32-spezifische Zuweisungen im WFM
abgelegt, in DBASEW/WFO gespeichert und sind im Interpreter lesbar.
Ihre Wirkung auf den realen Window-Manager (beispielsweise topMost,
allowDrop, Font, ClientEdge und Hilfedateien) ist noch nicht angebunden.
Die bisherigen Geometrie- und Textfunktionen arbeiten weiter wie zuvor.

## Build

```sh
python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
```

Das MDI-Nachrichtenformat, die bestehende Grenze von 16 Komponenten je
Formular im Designer und im GUI-Übertragungsformat, der Disk-Cache,
GMP32, DOS21 sowie RDP bleiben unverändert.

## Prüfung

```sh
python -m unittest -v tests.test_project292 tests.test_stage273 tests.test_stage274 tests.test_stage275 tests.test_stage276 tests.test_stage267 tests.test_project286
```

- Alle 34 Palettenelemente über die Scrollposition erreicht, platziert und
  per Undo entfernt; ausgewählte neue Klassen zusätzlich im WFM gespeichert.
- 43 Eigenschaften, Kategorien, modaler Editor, Cancel, Validierung,
  Undo/Redo und WFM-Neuöffnung geprüft.
- WFO-Roundtrip und Konstruktoren sämtlicher 34 Komponentenklassen;
  Lesen und Schreiben zusätzlicher Form-Metadaten geprüft.
- Vorhandene Docking-, Designer-, Bytecode- und GMP-Regressionen geprüft.
  Ein bisheriger IA-32-Ausführungstest übersprungen (Host unterstützt sie nicht).
- DBIDE, DBASEW und GDBRUN sowie GUI-Parser mit Clang als IA-32-COFF
  mit `-Wall -Wextra -Werror` und den projektüblichen Zusatzoptionen kompiliert.

Kein vollständiger ISO-Build und kein nativer QEMU-GUI-Test durchgeführt.
