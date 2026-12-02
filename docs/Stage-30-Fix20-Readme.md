# Stage 30 Fix 20 – Interaktive dBASE-Textumgebung

Basis: Stage 30 Fix 19. Bootziel 1 bleibt ein nativer VGA-Textmodus mit
80 × 25 Zeichenzellen im 32-Bit-Protected-Mode. Die anderen Startziele,
das Original-Bootmenü, das FAT32-Abbild und die nativen Grafik-/Registry-Module
bleiben erhalten.

## Oberfläche

![Aus den tatsächlichen VGA-Zellen des Hosttests erzeugte Vorschau](images/stage30-fix20-textui.svg)

- Menüzeile: File, Edit, Search, Run, Window, Help; kein dBASE-2026-Präfix.
- File → New öffnet einen Texteditor (ein unabhängiges Editorfenster).
- Blauer Clientbereich, weißer CP437-Rahmen, gelber Text; markierte Zeichen
  werden invers (schwarz auf hellgrau) dargestellt.
- Der echte VGA-Hardwarecursor wird über CRTC 0x3D4/0x3D5 als Unterstrich
  eingeschaltet. Er folgt der aktiven Menü-/Statusauswahl oder dem
  Eingabecursor; nur wenn die logische Position außerhalb der sichtbaren
  Arbeitsfläche liegt, wird er ausgeblendet. Die VGA-Hardware blinkt ihn.
- Eine zusätzliche invertierte Zeichenzelle stellt die Maus dar.
- Die Statuszeile am Bildschirmrand ist per Maus und Tastatur bedienbar.
- Das Editorfenster zeigt links unten `Z:<Zeile> Sp:<Spalte>` (1-basiert).
- Zeicheneingabe, Enter, Backspace, Entf, Pos1, Ende, Pfeile, Bild auf/ab,
  Tab (vier Leerzeichen), mehrzeilige Mausauswahl, Ctrl+A/C/X/V.
- Lange Zeilen und längere Texte scrollen automatisch horizontal bzw.
  vertikal, wenn der Eingabecursor den sichtbaren Bereich verlässt.
- Umlaute und ß: intern CP1252, Ausgabe als CP437-ROM-Zeichen, über die
  bereits vorhandenen deutschen PS/2- und USB-HID-Eingabepfade.

## Fensterbedienung

| Eingabe | Aktion |
| --- | --- |
| File → New oder F2 | Dokument anlegen |
| F10 | Menüzeile aktivieren / zur Eingabe zurückkehren |
| Tab bei aktiver Menüzeile | Statuszeile auswählen, erneut Tab zur Menüzeile |
| Pfeile / Enter | Menü- oder Statusauswahl und Ausführung |
| Linke Maustaste am oberen Rahmen | Fenster verschieben |
| Linke Maustaste an rechter unterer Ecke | Größe ändern |
| Linke Maustaste im Text | Cursor setzen, ziehen markiert Text |
| F5 / F6 | Fenster verschieben / Größe ändern mit Pfeiltasten |
| Enter / Esc im Geometriemodus | Geometriemodus verlassen |
| F4 / [X] | Editor schließen |
| F1 | Bedienungshilfe |

Die Arbeitsfläche umfasst Zeilen 1–23 (0-basierte Bildschirmkoordinaten).
Die Fensterposition darf X=78 und Y=23 erreichen: zwei Zeichenspalten
bleiben rechts sichtbar, eine Zeile bleibt unmittelbar über der Statuszeile.
Relative Mausbewegungen bleiben auch am Bildschirmrand wirksam.
Mindestgröße 24 × 5 Zeichen, Maximalgröße 80 × 23. Das Rendering clippt
alle Zeichen auf den Bildschirm, Menü- und Statuszeile werden zuletzt
gezeichnet und bleiben sichtbar. Ein teilweise verdeckter Editor kann
am sichtbaren oberen Rahmen wieder zurückgeholt werden.

Das Dokument umfasst bis zu 8.192 Bytes im RAM; die interne Zwischenablage
fasst ebenfalls 8.192 Bytes. New/Close fragen vor dem Verwerfen eines
nichtleeren Dokuments nach. Datei öffnen/speichern, mehrere gleichzeitig
geöffnete Editoren und die Menüs Search/Run sind noch nicht implementiert;
die beiden Menüüberschriften erscheinen deaktiviert. Kein vollständiges
Turbo Vision oder dBASE-Laufzeitsystem.

## Technik

`src/native/textui/textui30.c` verwaltet Dokument, Auswahl, Fenster und
80×25-Zeichen-Backbuffer. `textui_present` veröffentlicht nur geänderte
16-Bit-Zellen in VGA-RAM 0xB8000. Maus/Tastatur werden ausschließlich
im Idle-Kontext verarbeitet; der Windows-Dispatcher wird bei Ziel 1
übersprungen. `src/kernel/wm/textui30.asm` vermittelt die cdecl-Aufrufe
und programmiert den echten Textcursor, ohne BIOS-Aufrufe nach dem
Protected-Mode-Wechsel.

Die separate ELF32-Text-UI wird von `tools/build_textui.py` erzeugt und
von `build.py` in den vorhandenen 192-KiB-Kernel eingebettet:

| Physisch | Verwendung |
| --- | --- |
| 0x100000–0x11FFFF | NASM-Kernel, maximal 128 KiB |
| 0x120000–0x12FFFF | Text-UI-Code, Konstanten und Zustand, 64 KiB |

Der gesamte Bereich wird wie in Fix 16 vom Loader kopiert und anhand E820
geprüft. Der Linker begrenzt die Text-UI inklusive BSS auf ihre 64 KiB;
`embed_textui` prüft Signatur, Funktionsadressen und Überschneidungen.
Der separate native FAT32-/Grafik-Code bei 0x40000 bleibt unverändert.
`build_iso.py` weist alte Stage-30-Bootabbilder ohne Text-UI-Signatur ab.
Direktes NASM-Assemblieren ohne den Python-Build enthält das neue C-Modul
nicht und verwendet die alte statische Textoberfläche als Fallback.

## Bauen und testen

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Vorhandene Clang-/LLD-Umgebungsvariablen und QEMU-Parameter gelten weiter.
Erwartete Debugmeldungen bei Bootziel 1: `TEXTUI READY`, nach File/New
`TEXTUI EDITOR OPEN`.

- Acht neue Hosttests mit echtem C-Renderer, VGA-RAM-Guards,
  mehrzeiliger Auswahl, Umlaute, Cursorposition, Status-/Menübedienung,
  Fenstergrenzen, Textkapazität und ELF32-Einbettung.
- 125 Tests insgesamt, 124 bestanden, ein NASM-Test übersprungen.
- GCC: Text-UI-Payload 8.036 Bytes, BSS 20.492 Bytes.
- Clang/LLD: Text-UI-Payload 9.993 Bytes, BSS 20.492 Bytes.
- Bisheriges natives Modul: GCC 60.359 / Clang 64.744 Bytes Text/rodata.
- `test_boot.py` prüft zusätzlich den neuen Startmarker und File/New im
  Gast. NASM, QEMU und xorriso sind hier nicht verfügbar: vollständiger
  Kernel-/ISO-Build, CRTC-Portzugriff und echte USB/PS2-Gastbedienung offen.
  Die Vorschaugrafik ist aus dem C-Hostrenderer erzeugt, kein Gast-Screenshot.
