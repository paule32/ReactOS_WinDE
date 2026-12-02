# Stage 30 Fix 23 – 32 Editorfenster, Kontextmenü, Mausrad und Message-Dialoge

Basis: Stage 30 Fix 22. Die Änderungen betreffen die dBASE-Textumgebung
(Bootziel 1), die gemeinsame Mausereignisschnittstelle und die HID-/PS/2-Treiber.
Die Bootmenü-Quelle, FAT32-/Registry-Code, C64-ROM, Amiga-Bootbild und die
Windows-Grafikoberfläche bleiben erhalten. Kein neues Festplattenabbild nötig.

## Editorfenster und Kontextmenü

Bis zu 32 unabhängige Editorfenster können gleichzeitig geöffnet werden.
Jedes besitzt 8192 Byte Dokumentinhalt, eigenen Cursor, Auswahl, Geometrie
und Scrollposition. Die Kaskade wird nach jeweils sechs Fenstern wiederholt,
damit auch neue Fenster im Arbeitsbereich sichtbar sind. F2 / File-New
öffnet ein Fenster; F7 / Window-Next wechselt zum nächsten. Beim 33. Versuch
erscheint ein verschiebbarer Hinweis. Nach dem Schließen ist der Slot wieder
verwendbar. Die Verwerfensabfrage für nichtleere Dokumente bleibt erhalten.

Rechtsklick auf ein sichtbares Editorfenster öffnet ein begrenztes, graues
Kontextmenü. Die bestehende Auswahl wird nicht verschoben. Cut kopiert und
entfernt die Auswahl, Copy kopiert, Paste fügt den gemeinsamen 8192-Byte-
Zwischenablageinhalt an der Einfügeposition ein (ersetzt ggf. die Auswahl),
Select All markiert den vollständigen Dokumentinhalt. Nicht verfügbare
Aktionen sind dunkelgrau und werden nicht ausgeführt. Pfeile / Enter
und Esc bedienen bzw. schließen das Popup auch über die Tastatur.

![Kontextmenü – Host-Zellwerte](images/stage30-fix23-context.svg)

## Mausrad

Drei Zeilen pro Rasterung, nach oben bzw. unten, begrenzt auf den gültigen
Dokumentausschnitt. Das Fenster unter dem Mauszeiger wird gescrollt, ohne es
zu aktivieren oder die Textauswahl und Cursorposition zu verändern. Modale
Dialoge, Menüs und laufende Drag-Operationen haben Vorrang. Die horizontale
TScrollBar bleibt unverändert bedienbar.

Das 16-Byte-Ereignisformat bleibt erhalten. Bei Typ 2 stehen die Maustasten in
Bits 0–2 des letzten DWORDs, der vorzeichenbehaftete Scrollwert in Bits 8–15
(positiv = nach oben). Nicht-Text-Ziele erhalten weiterhin nur die drei
Maustasten-Bits. Der PS/2-Treiber versucht im Textziel die IntelliMouse-
Aushandlung (Sample Rates 200, 100, 80; Geräte-ID abfragen). ID 0 verwendet
weiterhin drei Bytes, ID 3 bzw. 4 vier Bytes; horizontale Explorer-Wheel-
Pakete werden nicht als vertikale Bewegung interpretiert. Bei USB werden
kompatible Vier-Byte-Berichte (Buttons, X, Y, Wheel) verarbeitet; Drei-Byte-
Bootmäuse bleiben bedienbar. Der Textmodus akzeptiert eine direkt am UHCI-
Rootport angeschlossene Boot-Tastatur oder Boot-Maus. Wie bisher ist nur ein
natives USB-HID-Gerät gleichzeitig unterstützt, das andere Eingabegerät muss
über PS/2 verfügbar sein. Keine universelle HID-Report-Descriptor-Auswertung.
Das QEMU-USB-Mausformat ist in `hw/input/hid.c` (`hid_pointer_poll`) beschrieben:
https://github.com/qemu/qemu/blob/master/hw/input/hid.c

## Message-Dialoge

Alle Message-Dialoge der Textumgebung können am oberen Rahmen mit der Maus
verschoben werden. Die Schaltflächen bleiben an den relativen Positionen,
auch ihre Hit-Tests und die Hardwarecursorposition wandern mit. Die Dialoge
bleiben modal und innerhalb der 80x25-Arbeitsfläche (Zeilen 1–23). Enter/Space
bestätigt den gewählten Button; beim Verwerfen eines Textes ist No die sichere
Voreinstellung. Tab und Links/Rechts wechseln zwischen Yes und No; Esc bricht ab.

![Message-Dialog – Host-Zellwerte](images/stage30-fix23-dialog.svg)

| Element | VGA-Attribut |
| --- | --- |
| Dialogfläche und Rahmen (hellgrau auf dunkelgrau) | 0x87 |
| Button (schwarz auf hellgrau) | 0x70 |
| Button-Schatten (schwarz auf dunkelgrau) | 0x80 |
| Fensterschatten (Originalzeichen hellgrau auf schwarz) | 0x07 |

Der Button-Schatten benutzt `0xDD` (linker Halbblock) rechts und `0xDF`
(oberer Halbblock) eine Zeile darunter, jeweils schwarz auf der Dialogfarbe.
Dadurch wirkt er kleiner als der vollständige Zeichenschatten der Fenster.
Der VGA-Attribute-Controller schaltet im Textziel von Blink-Attributen auf
16 Hintergrundfarben um. Der blinkende CRTC-Hardwarecursor bleibt erhalten.

## Speicher und Build

Das Textmodul bleibt bei 0x120000–0x12FFFF eingebettet, das Bootlayout und
die 192-KiB-Kerneldatei ändern sich nicht. Die NOLOAD-BSS wird separat bei
0x55000000–0x55047FFF gemappt: 72 Seiten (288 KiB) aus dem PMM, nur beim
Textziel. Dokumentpuffer belegen zusammen 256 KiB. Bei einer fehlgeschlagenen
Seitenzuweisung wird der bereits zugewiesene Zustand zurückgerollt und die
statische Textansicht bleibt als Fallback. Text-UI-ABI-Version 2 verlangt die
neue Speicherinitialisierung. Alte Bootabbilder werden vom ISO-Build abgelehnt.

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Das übliche QEMU-Kommando mit `-usb -device usb-kbd` kann weiterhin verwendet
werden (QEMU PS/2-Maus mit Rad). Alternativ `-usb -device usb-mouse` mit PS/2-
Tastatur. Erwartete Debugmarker: `PS2 WHEEL READY`, `TEXTUI READY`, bei einem
Mausradereignis `TEXTUI WHEEL EVENT OK`. USB-Maus: `USB HID MOUSE READY`.

## Teststatus

- 154 bestandene Hosttests, ein NASM-Test übersprungen (155 insgesamt).
- 32 Dokumente mit unabhängigen Texten, vollständiger Umlauf, Limit und Slot-
  Wiederverwendung; Kontextmenü mit Maus/Tastatur, Auswahl und Clipboard;
  gescrollte Ausschnitte; Dialogverschiebung und exakte VGA-Attribute.
- Echte x86-Instruktionen in einer GNU-Assembler-Hostbrücke: PS/2-Decoder,
  Aushandlung mit simulierten Geräteantworten, 72 Seiten und Fehler-Rollback.
- UHCI-Register-/DMA-Modell: 3-/4-Byte-Mausberichte und USB-HID-Auswahl.
- GCC und Clang/LLD: freestanding ELF32-Builds; NOLOAD-Sektionsgrenzen geprüft.
- Die zwei Vorschauen verwenden tatsächliche Host-Zellwerte; die Schriftform
  wird schematisch wiedergegeben. Keine QEMU-Screenshots.
- NASM, QEMU und xorriso fehlen in der lokalen Testumgebung. Vollständiger
  Kernel-/ISO-Build und echte VGA-/USB-/PS2-Gastbedienung sind noch offen.
  `test_boot.py` prüft beim Textziel die Wheel-Bootmarker und ein Radereignis.
  Datei öffnen/speichern ist weiterhin nicht implementiert; Dokumente im RAM.
