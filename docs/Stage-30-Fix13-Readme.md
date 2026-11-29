# Stage 30 Fix 13 – Amiga Workbench und Windows-Menüleisten

Basis: Stage 30 Fix 12. Das Original `src/reference/boot2.asm`, die daraus
übernommene Bootmenü-Implementierung, PNG-Reader, Bootbild sowie das
Datenträger- und Bootlayout bleiben unverändert.

## Amiga 500

Bootziel 4 zeigt zunächst das PNG aus `src/apps/amiga/boot.png` bzw. die
vorhandene Ersatzdatei. Nach dem vollständigen Bildtransfer wird der
Splashscreen 300 PIT-Ticks (100 Hz, ca. drei Sekunden) gehalten.
Die CPU wartet mit HLT bei aktivierten IRQs; die Tickdifferenz funktioniert
auch bei einem 32-Bit-Zählerüberlauf. Anschließend wird eine eigenständige,
Workbench-1.x-inspirierte Oberfläche mit blauem Hintergrund, weißer
Titelzeile, orange/weißen Disketten- und Drawer-Icons, Trashcan und einem
geöffneten Workbench-Fenster angezeigt.

![Workbench-Entwurf aus dem tatsächlichen Zeichenlayout](images/stage30-fix13-workbench.svg)

Die 800x600-RGB565-Ansicht wird zunächst auf einer temporären 1-MiB-Surface
bei `COMP_BOOT_END` aufgebaut. Nach einem vollständigen BitBlt in den
VESA-Framebuffer werden die 256 temporären Seiten wieder freigegeben.
Es bleibt der bisherige Splashscreen sichtbar, falls die neue Surface
nicht angelegt werden kann. Der Windows-Compositor wird in diesem Pfad
nicht gestartet. Die Workbench ist derzeit eine statische Vorschau,
keine Emulation von AmigaOS oder ausführbare Amiga-Workbench.

## Windows-Desktop

Die bisherige Windows-95-artige Oberfläche erhält eine private native
Menüleiste in allen drei Fensterslots. Sie liegt unter der Titelleiste
(local y=23 bis 42, inklusive), besitzt klassische graue Farben, unterstrichene
Menüüberschriften, blau hervorgehobene Auswahl, erhabene Popup-Rahmen und
inaktive Einträge in Grau. Menüpunkte sind nach Anwendung getrennt:

| Fenster | File | Edit | View |
| --- | --- | --- | --- |
| Standardfenster | Open Explorer, Open Font Viewer, Close | inaktiv | Open MS-DOS Prompt |
| Explorer | Open Font Viewer, Open MS-DOS Prompt, Close | inaktiv | Up One Level, Previous Page, Next Page, Refresh |
| Font Viewer | Open Font..., Install Font, Close | inaktiv | Installed Fonts, Previous Page, Next Page |
| Settings | Close | Enable Desktop, OK | Open MS-DOS Prompt |
| Konsole | Exit | Copy (Ctrl+C), Paste (Ctrl+V) | Page Up, Page Down |

Help zeigt die Menü-Tastaturhilfe. Mausklick öffnet das Menü; Mausbewegung
über einen anderen Titel wechselt es. Die Pfeiltasten wählen Titel/Zeilen
und Enter führt den aktiven Eintrag aus. F10 aktiviert die Menüleiste, Esc
schließt das Popup. F1 bis F12 werden nun auch vom USB-HID-Treiber in
Set-1-Scancodes umgesetzt (ohne Auto-Repeat). Die Menüs verwenden bestehende
Aktionen, keine neue Win32-HMENU-ABI. Alt-Mnemonics und allgemeine
Untermenüs sind noch nicht implementiert.

Die Menüleiste ist Bestandteil der gepufferten Window-Surface; Popup und
Hervorhebung sind eine Overlay-Komposition. Fokuswechsel, Start- und
Systemmenü sowie Klicks außerhalb schließen das Popup. Es wird innerhalb
der sichtbaren Fensterfläche begrenzt; wenn es nicht vollständig hineinpasst,
bleibt es geschlossen. Beim Verschieben wird weiterhin der vorhandene
Fensterpuffer wiederverwendet. Der Konsolenbereich (Text, Caret, Scrollbar,
Textmarkierung und Hit-Tests) beginnt nun 18 Pixel tiefer. Explorer und
Font Viewer behalten die bisherigen Listen-/Vorschaukoordinaten, ihre
bisherigen Toolbar-Kommandos sind in den Menüs erreichbar. Das originale
Fenstersystemmenü an der Titelleiste bleibt erhalten.

## Bauen und testen

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Das bisherige QEMU-Startkommando und das FAT32-Abbild bleiben gültig.

- `python -m unittest discover -v`: 94 Tests, 93 bestanden, 1 übersprungen
  (NASM nicht installiert).
- `test_workbench_menu30.py`: tatsächliche x86-Instruktionen in einer
  GNU-Assembler-Hostbrücke, mit simulierten PIT-/PMM-Diensten und
  RAM-basierter RGB565-Ausgabe; 300 Ticks inklusive Überlauf, Mapping und
  Freigabe von 256 Seiten, Transfer, Menü-Hit-Tests, Tastatur-/Maussteuerung,
  Clipping, Action-Dispatch. Textausgabe und Menüaktionen im Test sind
  instrumentiert; kein vollständiger Gastbetrieb.
- `test_usb_console30.py`: neue HID-Funktionstasten-Prüfung.
- `test_boot.py`: Gasttest erwartet F10-Menüöffnung beim Windows-Ziel;
  der Amiga-Test erwartet die PNG- und Workbench-Meldungen in der Reihenfolge.

```sh
python test_boot.py dist/reactos-de-stage30.iso --stage 30 --amiga-png --qemu /ucrt64/bin/qemu-system-i386.exe
```

Debugmeldungen: `AMIGA PNG DISPLAY OK`, `AMIGA WORKBENCH DISPLAY OK`,
`WM APP MENU OPEN`. Native i386-C-Verlinkung wurde geprüft. NASM, QEMU und
xorriso sind hier nicht verfügbar, daher sind Gesamtbuild (einschließlich
64-KiB-NASM-Kernelbudget), echte Zeitmessung und Gastdarstellung offen.
