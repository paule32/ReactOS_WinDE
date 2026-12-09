# ReactOS DE – Stage 185: C64 BASIC und Bildschirmeditor

Stage 185 basiert auf Stage 184 und implementiert alle vier Erweiterungen: C64-Scrolling, PETSCII-Zeichenumsetzung, Farbumschaltung pro Zelle und einen ersten funktionsfähigen BASIC-Interpreter.

Quellcode-Archiv: `ReactOS_WinDE_stage185_source.zip` (1,79 MiB; 1.006 Archiveinträge laut Releasebericht; ZIP-Integritätsprüfung erfolgreich). Alle 1.002 bisherigen Archiveinträge wurden beibehalten, sechs Dateien geändert und vier Dateien hinzugefügt.

## 1. C64-Bildschirmeditor und Scrolling

![C64 BASIC-Sitzung](images/stage185/basic-session.svg)

*Illustration einer BASIC-Sitzung, kein QEMU-Screenshot.*

- 40 Zeichen pro Bildschirmzeile und 25 physische Zeilen.
- Bis zu 80 Zeichen pro logischer BASIC-Eingabezeile, automatischer Umbruch und Scrollen am unteren Rand.
- Bereits angezeigte Bildschirmzeilen bearbeiten, Zeichen einfügen und löschen.
- Zeichen- und Farbinformationen werden beim Scrollen gemeinsam verschoben.
- RETURN liest die aktuelle logische Eingabezeile direkt aus dem Bildschirmspeicher.

### Tastaturbelegung

| Taste | Funktion |
| --- | --- |
| ↑ ↓ ← → | Cursor bewegen |
| RETURN | BASIC-Zeile übernehmen |
| POS1 | Cursor nach links oben |
| SHIFT + POS1 | Bildschirm löschen (USB) |
| BACKSPACE | Vorheriges Zeichen löschen |
| ENTF | Aktuelles Zeichen löschen |
| EINFG | Leerzeichen einfügen |
| F9 | Zeichensatz wechseln |
| F10 | Bildschirm löschen |
| ESC / CTRL + C | Laufendes BASIC-Programm abbrechen |

### Cursor-Blinkfrequenz

Der Phasenakkumulator bildet 20 KERNAL-Jiffies bei etwa 60 Hz aus dem 100-Hz-Systemtimer nach. Der sichtbare und unsichtbare Zustand dauern jeweils rund 333 ms; ein kompletter Blinkzyklus dauert rund 667 ms (1,5 Hz).

## 2. PETSCII und Screen-Codes

PETSCII, Screen-Codes und Farbwerte werden getrennt verwaltet. Das bestehende Character-ROM `src/apps/c64/chargen-901225-01.bin` enthält beide Zeichensatzbänke einschließlich Grafik- und inverser Zeichen.

| Zeichen | PETSCII | Screen-Code |
| --- | ---: | ---: |
| @ | 64 | 0 |
| A | 65 | 1 |
| B | 66 | 2 |
| Z | 90 | 26 |
| Leerzeichen | 32 | 32 |
| 0 | 48 | 48 |
| 9 | 57 | 57 |
| Inverses A | – | 129 |

![Screen RAM und Color RAM](images/stage185/screen-ram.svg)

```c
static uint8_t c64_cells[40 * 25];
static uint8_t c64_colors[40 * 25];
static uint8_t c64_dirty[40 * 25];
static uint8_t c64_cont[25];
```

Der Farbspeicher verwendet die unteren vier Bits. Die Fortsetzungstabelle verbindet bei Bedarf zwei physische Zeilen zu einer logischen Zeile.

## 3. Farbumschaltung pro Zeichen

![C64-Farbpalette](images/stage185/palette.svg)

Neue Zeichen übernehmen die aktuelle Farbe. Bereits vorhandene Zeichen behalten ihre Farbe.

| Tastenkombination | Funktion |
| --- | --- |
| CTRL + 1 bis 8 | Farben 0 bis 7 |
| CTRL + F1 bis F8 | Farben 8 bis 15 |
| CTRL + 9 | Reverse Video einschalten |
| CTRL + 0 | Reverse Video ausschalten |

PETSCII-Steuerzeichen sind auch über BASIC erreichbar:

```basic
PRINT CHR$(28);"RED"
PRINT CHR$(30);"GREEN"
PRINT CHR$(158);"YELLOW"
PRINT CHR$(154);"LIGHT BLUE"
PRINT CHR$(147);
PRINT CHR$(18);"REVERSE TEXT";CHR$(146)
```

CHR$(147) löscht den Bildschirm; CHR$(18) und CHR$(146) schalten Reverse Video ein bzw. aus. Steuerzeichen für Cursorbewegung, Home, Insert/Delete und Zeichensatzwechsel werden ebenfalls unterstützt.

![Beispiele für PETSCII-Farben und POKE](images/stage185/color-examples.svg)

*Statische Beispiele. Die originalen C64-Farben bleiben auf dem hellen Dokumenthintergrund erhalten.*

## 4. BASIC-Interpreter

Native C-Neuimplementierung mit Direktmodus, nummerierten Programmzeilen und 32-Bit-Ganzzahlarithmetik. Die Zeilen werden sortiert gespeichert; eine bestehende Nummer ersetzt die Zeile, eine allein eingegebene Nummer löscht sie. Zeilennummern reichen von 0 bis 63999; maximal 128 Programmzeilen und 16 FOR-/GOSUB-Verschachtelungen. Numerische Variablennamen haben zwei signifikante Zeichen. Mehrere Anweisungen pro Zeile können durch Doppelpunkt getrennt werden.

| BASIC-Befehl | Funktion |
| --- | --- |
| PRINT / ? | Text und Zahlen ausgeben |
| LET / Zuweisung | Variablen setzen |
| LIST | Programm auflisten (optional Bereich) |
| RUN | Programm ausführen (optional Startzeile) |
| NEW | Programm löschen |
| CLR | Variablen zurücksetzen |
| REM | Kommentar |
| GOTO | Zeilensprung |
| GOSUB / RETURN | Unterprogramme |
| IF ... THEN | Bedingte Ausführung |
| FOR ... TO ... STEP / NEXT | Zählschleife |
| END / STOP | Programm beenden bzw. anhalten |
| POKE / PEEK() | Virtuellen C64-Speicher schreiben bzw. lesen |
| CHR$() | PETSCII-Zeichen in PRINT ausgeben |

### Direktmodus

```basic
PRINT 2+3*4
```

Ausgabe: `14`, anschließend `READY.`

### BASIC-Programm

```basic
10 FOR I=1 TO 10
20 PRINT I
30 NEXT I
40 END
LIST
RUN
```

### Unterprogramm

```basic
10 A=5
20 GOSUB 100
30 PRINT A
40 END
100 A=A*2
110 RETURN
```

Nach RUN erscheint `10` und `READY.`

### Bildschirmspeicher

```basic
POKE 1024,1
POKE 55296,2
```

Oben links wird ein rotes A angezeigt.

| Dezimal | Hexadezimal | Funktion |
| --- | --- | --- |
| 1024–2023 | $0400–$07E7 | Screen RAM |
| 55296–56295 | $D800–$DBE7 | Color RAM |
| 53280 | $D020 | Rahmenfarbe |
| 53281 | $D021 | Hintergrundfarbe |
| 646 | $0286 | Aktuelle Schriftfarbe |

```basic
POKE 53280,0
POKE 53281,0
POKE 646,5
```

Beispiel: schwarzer Rahmen, schwarzer Hintergrund, grüne Schrift. PEEK/POKE arbeiten ausschließlich auf simulierten C64-Registern und -Speicherbereichen; sie greifen nicht auf beliebige physische Kerneladressen zu.

## 5. Double Buffering und Dirty Rectangle

![Rendering-Pipeline](images/stage185/render-pipeline.svg)

Nur geänderte Zellen werden aus dem Character-ROM rasterisiert und aus dem bestehenden Backbuffer in den RGB565-Framebuffer übertragen. Beim Cursor-Blinken wird ein 16 × 16 Pixel großer Block aktualisiert; bei Cursorbewegungen die alte und neue Position. Scrolling zeichnet den Zeichenbereich, nicht den äußeren Rahmen, neu. Farbregister- und Zeichensatzänderungen invalidieren die betroffenen Bereiche. Es gibt keine neuen Pixelpuffer-Allokationen pro Tastendruck.

| Cursor-Blinken | Zu aktualisierende Pixel |
| --- | ---: |
| Stage 184 | 480.000 |
| Stage 185 | 256 |

Die zu aktualisierende Bildfläche sinkt rechnerisch um 99,947 %. Dies ist kein gemessener QEMU-Geschwindigkeitswert.

Auch Endlosschleifen blockieren die Eingabe nicht dauerhaft: Der Interpreter führt höchstens acht Anweisungen pro Idle-Tick aus. ESC bzw. CTRL+C bricht ab.

```basic
10 PRINT "HELLO ";
20 GOTO 10
RUN
```

## 6. Testergebnisse

Die folgenden Angaben stammen aus dem Stage-185-Releasebericht; für diese Markdown-Aufbereitung wurde kein neuer Systembuild durchgeführt.

| Prüfung | Ergebnis |
| --- | --- |
| C64-Startbildschirm – Pixelvergleich | Bestanden |
| Cursor-Blinken und Dirty Rectangle | Bestanden |
| USB-HID-Tastaturereignisse | Bestanden |
| PETSCII-Konvertierung | Bestanden |
| Color RAM und Reverse Video | Bestanden |
| Scrolling und 80-Zeichen-Eingabe | Bestanden |
| BASIC-Direktmodus | Bestanden |
| FOR/NEXT und GOSUB/RETURN | Bestanden |
| PEEK und POKE | Bestanden |
| Abbruch einer BASIC-Endlosschleife | Bestanden |
| Amiga-Workbench-Regression | Bestanden |
| Native i386-Build (Clang, -Werror) | Erfolgreich |
| Vollständiger QEMU-Laufzeittest | Ausstehend |

**32/32 gezielte Regressionstests bestanden.**

### Speicherverbrauch

![Rendering-Aufwand und Speicherverbrauch](images/stage185/performance-memory.svg)

| Bereich | Verwendet | Reserviert | Reserve |
| --- | ---: | ---: | ---: |
| Native Image | 95.004 Bytes (48,32 %) | 196.608 Bytes | 101.604 Bytes |
| Native BSS | 178.456 Bytes (68,08 %) | 262.144 Bytes | 83.688 Bytes |

## 7. Build

Unter MSYS2:

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Gezielte Tests:

```bash
python -m unittest -v test_c64185
python -m unittest -v test_c64185 test_retro30 test_retro_pm32 test_amiga182 test_amiga183
```

Native-Build:

```bash
python tools/build_native.py --cc clang --stage 30
```

Beide Build-Skripte melden Stage 185; die alte Release-Kennung 183 in Stage 184 wurde korrigiert.

Neue C64-Module:

```text
src/native/retro/
    c64_editor185.inc
    c64_basic185.inc
```

## 8. Verbleibende Einschränkungen

| Eigenschaft | Stand |
| --- | --- |
| BASIC-Programmzeilen | Maximal 128 |
| Logische Eingabezeile | 80 Zeichen |
| Numerische Variablen | 32-Bit-Ganzzahlen |
| Fließkommazahlen / String-Variablen | Offen |
| INPUT / GET | Offen |
| LOAD / SAVE | Offen |
| Tokenisierte PRG-Dateien | Offen |
| SYS, vollständiger 64-KiB-Adressraum | Offen |
| MOS-6510, VIC-II, SID und CIA | Offen |
| Separate PE32-Anwendung | Offen (derzeit natives Modul) |

Die 38911 BASIC BYTES FREE sind eine originalgetreue Startbildschirmangabe, keine dynamisch gemessene BASIC-Speichergröße. Der Interpreter führt nicht das Commodore BASIC-/KERNAL-ROM aus. Die Eingabe von Steuerzeichen im Quote-Modus sowie eine vollständige C64-Tastaturmatrix fehlen. Zwischen Variablen und folgenden Schlüsselwörtern können Leerzeichen erforderlich sein. NASM, QEMU und xorriso waren beim Release-Test nicht verfügbar; vollständiger ISO-Build und Systemstart wurden nicht geprüft. Die bekannte RWX-Linker-Warnung besteht weiterhin.

## Technische Referenzen

- [C64-Wiki – Bildschirmeditor](https://www.c64-wiki.de/wiki/Bildschirmeditor)
- [C64-Wiki – Jiffy-Clock](https://www.c64-wiki.de/wiki/Jiffy-Clock)
- [C64 Memory Map](https://dusted.dk/pages/c64/C64-programming/files/c64ref/c64mem/)
- [PETSCII-Referenz](https://github.com/rhmoller/commodore64/blob/master/docs/appendix-g-petscii.md)
