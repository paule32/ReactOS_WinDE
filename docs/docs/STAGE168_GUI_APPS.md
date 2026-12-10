# Stage 168 - Graphische PE32-Anwendungen

Basis: Stage 167 source ZIP; keine Quelldatei entfernt. DBASE EDIT.EXE bleibt getrennt und unveraendert. Stage-30 Release-Workflow mit Python 3.13 und Pillow entsprechend der vorherigen GitHub-Aenderung uebernommen.

## GUI

- ComboBox: geschlossen schwarzer Text auf weiss; offene Liste hebt die aktuelle MouseMove-Zeile navy/weiss hervor. Auswahl und Hover sind verschiedene Zustaende.
- Program -> Explorer: PE32 EXPLORER.EXE; CALC.EXE und FONTVIEW.EXE sind ebenfalls eigenstaendige PE32 GUI-Dateien in /WIN32/APPS. Der bestehende Prozesslader erzeugt private Adressraeume. Die drei Anwendungsmodelle werden im normalen SHELL54-Desktop nicht durch alte Kernel-Modelle ersetzt, wenn der PE-Start scheitert. Gemeinsame GUI-Zeichen- und Input-Routinen und Teile der alten Explorer-/Font-Viewer-Recovery-Implementierung verbleiben im Kernel; noch keine allgemeine USER32-Control-Klassenbibliothek.
- Calculator: klassisches Tastenraster, Anzeige, Back, CE, C, MC/MR/MS/M+, 0..9, Dezimalpunkt, Vorzeichen, vier Grundrechenarten, Prozent, Wurzel, Kehrwert, Gleichheit und wiederholtes Gleichheitszeichen. Vier Nachkommastellen; Festkomma bis +/-214748.3647, Abschneiden bei Division. Kein FPU-Kontext erforderlich. Arithmetikfehler werden angezeigt. TButtons verwenden Stage-167-Capture.
- Font Viewer: TTF-Datei in D:/WIN32/FONTS auswaehlen, Enter/Doppelklick. Drei private gerasterte Schriftproben 12/18/26 px, Wortlaut `The quick Fox jumps over the lazy brown bear.`. Keine Umbrueche; sichtbare Pixel werden am Fenster geclippt. Masken je 896x32 Pixel, 1 Bit pro Pixel, keine geglaettete Alpha-Ausgabe. Bestehende Simple-Glyph-TTF-Grenzen gelten.
- Explorer: Desktop, My Computer, C: FAT32, D: ISO9660. Dynamische Baumliste und Dateiliste im Prozessheap; getrennte X/Y-Offsets und Scrollbars, Mausrad, 5px-Splitter, horizontaler Resize-Cursor. Doppelklick auf Ordner navigiert bzw. klappt Baum auf/zu. Menues File/Edit/View/Tools/Help, Close und Refresh funktionsfaehig; andere Menueaktionen noch nicht implementiert. Statuszeile mit Anzahl der Eintraege. Start von EXE ueber den vorhandenen validierenden Katalogpfad; kein beliebiger Fremd-PE-Start. 24 sichtbare Zeilen pro Pane im Nachrichtenformat, nicht Begrenzung der Verzeichnisgroesse. Horizontale Reichweite beruht auf einer geschaetzten Zeichenbreite. Scrollbar-Track/Drag proportional, kein separater Thumb-Grab-Offset. FAT32 8.3, keine Kopier-/Loesch- oder Netzwerkfreigabe-Operationen.

## Build und Test

`python build.py --stage 30 --native && python build_iso.py --stage 30`

`python tools/build_shell54.py` erfolgreich. CALC.EXE 4608, EXPLORER.EXE 7168, FONTVIEW.EXE 10752 Bytes. Supervisor an 0x11b630 (bisherige gemeldete Basis) erfolgreich gelinkt: 102318 Bytes. Das neue NASM-Image kann eine andere Basis haben.

`python -m unittest -v test_desktop168 test_desktop167 test_desktop166 test_desktop165 test_desktop164 test_desktop158 test_stage160.Launch160 test_build160_fix2`: 31 Tests, alle bestanden. Geprueft: Rechnerarithmetik, Explorer-Modell (simulierte FAT/ISO-Dienste), Schriftproben (DejaVu Sans), PE32 i386/GUI-Subsystem, RGB565-Renderer, Splitter-Mausfang und Wheel-Aktionsweiterleitung, ComboBox-Hover und bisherige Regressionen. Host-Harnesses nutzen Stub-Grenzen fuer Gastdienste. NASM/xorriso/QEMU fehlen in der Testumgebung: kein vollstaendiger Kernel-/ISO-/Gasttest, keine verifizierte Live-Performance oder Prozessisolierung im Gast. Der Release-Workflow wurde im Archiv aktualisiert, nicht erneut auf GitHub geschrieben.
