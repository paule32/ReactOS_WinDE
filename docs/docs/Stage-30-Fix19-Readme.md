# Stage 30 Fix 19 – Arial-Systemschriften und deutsche Konsolenzeichen

Basis: Stage 30 Fix 18. Die Bootziele, Registry, FAT32-Daten und Retro-Assets bleiben erhalten.

## Arial aus dem FAT32-Laufwerk

Beim Start des Windows-Desktops (Bootziel 2) liest der native FAT32-Treiber
`C:\ARIAL.TTF` und bevorzugt `C:\ARIALBD.TTF` fuer die fette Variante.
Alternativ werden die beiden Dateien im Verzeichnis `C:\FONTS` gesucht.
Die Datei mit den entsprechenden 8.3-Namen muss jeweils die passende TrueType-Schrift enthalten.
Es werden keine Schriftdateien mitgeliefert und keine FAT32-Dateien automatisch installiert oder ersetzt.

| GUI-Bereich | Schrift | Logische Groesse bei 96 DPI |
| --- | --- | --- |
| Fenstertitel | Arial Bold | 10 pt, gerundet 13 px |
| Menueleisten | Arial Bold | 9 pt, 12 px |
| Popup-/System-/Kontextmenues, Startmenue-Eintraege | Arial Regular | 9 pt, 12 px |
| Start- und Taskleistenbuttons | Arial Bold | 10 pt, gerundet 13 px |

Die Textzeile der Taskleistenbuttons wird vertikal in ihrem 24-px-Rahmen
zentriert. Der dekorative senkrechte Startmenue-Schriftzug bleibt wie zuvor.
Bei fehlendem oder fehlerhaftem Bold-Font wird die Regular-Schrift durch
Erweiterung der Glyphenmaske synthetisch gefettet. Fehlt Arial Regular, bleibt
der bisherige Bitmapfont aktiv. Einzelne vom einfachen TrueType-Parser nicht
unterstuetzte Glyphen werden durch den bisherigen Bitmapfont ersetzt. Eine
vollstaendige TrueType-Kompositglyphen-, Hinting- oder Unicode-Engine ist
nicht Bestandteil dieser Stufe.

## Installation (nur bei beendetem QEMU)

Das bisherige FAT32-Abbild sichern. Bereits vorhandene Dateien nicht erneut
importieren. Beispiel fuer eine lokale Windows-Installation unter C:\Windows:

```sh
python tools/import_file.py reactos-de-hdd.img /c/Windows/Fonts/arial.ttf --name ARIAL.TTF
python tools/import_file.py reactos-de-hdd.img /c/Windows/Fonts/arialbd.ttf --name ARIALBD.TTF
```

Die Schrift wird beim naechsten Windows-Desktop-Start geladen. Erwartete
Debugmeldung: `UI ARIAL REGULAR AND BOLD READY`; andernfalls `UI ARIAL READY (SYNTHETIC BOLD)` oder `UI ARIAL UNAVAILABLE - BITMAP FALLBACK`.

## Rendering und Speicher

`native_ui_prepare` wird ueber die additiv erweiterte Native-API (Magic bei
0x9c, Funktionszeiger bei 0xa0) genau einmal nach `comp_init` vor der ersten
Desktop-Komposition aufgerufen. Die bestehende TrueType-Rasterisierung
berechnet je 95 ASCII-Glyphen fuer drei Stile. Der Atlas bei `0x54722000`
belegt 73.245 Bytes (95 * 3 * (1 Advance-Byte + 256 Alpha-Bytes)), reserviert
sind 19 Seiten bzw. 76 KiB. Der temporaere Boot-Framebuffer und die davon
abgeleiteten Retro-Surfaces beginnen nun bei bzw. nach `0x54735000`.
Bisherige Windows-Surface- und Move-Cache-Adressen bleiben unveraendert.
Der Font Viewer hat weiterhin seinen eigenen Dateizustand; der gemeinsam
verwendete Rasterizer und FAT-Lesecache werden nur seriell benutzt, wobei
der Lesecache bei jedem Wechsel invalidiert wird.

`uifont30.asm` gibt die gespeicherten Alpha-Masken mit proportionalen
Zeichenabstaenden auf RGB565 aus. Die aktuelle Fenstergrenze bzw. der
Menue-/Button-Innenbereich wird beruecksichtigt. Beim Zeichnen werden keine
Schriftdateien erneut gelesen und keine Outlines neu gerastert.

## Fensterbuttons

Minimieren, Maximieren/Wiederherstellen und Schliessen sind jetzt 16x16 px
statt 14x14 px gross, inklusive vergroesserter Symbole und zweier Pixel
Abstand. Die Hittests fuer die Mausklicks und die Resize-Cursor benutzen
dieselben exklusiven Grenzen. Die vorhandenen Fenster-Surfaces reichen aus.

## Deutsche Eingabeaufforderung

PS/2- und USB-HID-QWERTZ liefern jetzt die CP1252-Bytes fuer ae/oe/ue
(jeweils klein und gross mit Umlaut) sowie das scharfe S. Shift, Caps Lock,
AltGr und Backslash bleiben beruecksichtigt. Die sieben neuen 5x7-Glyphen
werden im bisherigen monospaced Konsolenfont ausgegeben. Die Kodierung ist
bewusst ein Byte pro Zeichen: Editierung, Caret, Scrollback, Auswahl,
Zwischenablage, Befehlshistorie, ECHO und TYPE (CP1252) behalten dadurch ihre
bisherigen Zeichenindizes. Keine allgemeine UTF-8- oder Unicode-Unterstuetzung;
FAT32-Pfadnamen bleiben auf die bisherige 8.3-ASCII-Unterstuetzung beschraenkt.

## Bauen

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Das vorhandene FAT32-Image und das QEMU-Kommando koennen weiterverwendet werden.

## Tests

- Hosttest fuer die FAT32-Atlas-Erstellung mit regularer und echter fetter
  Testschrift, synthetischem Bold, fehlender Schrift, Puffergrenzen und
  unveraendertem Font-Viewer-Ergebnis. Als lokale Testfonts wird Liberation
  Sans verwendet, nicht Microsoft Arial. Die Fonts werden nicht archiviert.
- Echte x86-Masken-/Bitmap-Instruktionen in einer GNU-x86-64-Testbruecke:
  drei Atlasstile, proportionale Abstaende, Randclipping, sieben deutsche
  Bitmap-Glyphen und ihre Pixel; PS/2-Scancodes und Shift/Caps/AltGr.
- USB-HID-Reports bis zur Konsoleneingabe, ECHO, Historie, Auswahl und Clipboard.
- Erweiterte Caption-Hit-Test-Grenzen, bisherige Host-Regressionen.
- GCC und Clang/LLD erzeugen weiterhin ELF32-i386-Module. 64 KiB natives
  Codebudget bleibt erhalten; die verbleibende Reserve ist sehr gering.
- NASM, QEMU und xorriso stehen in der Arbeitsumgebung nicht zur Verfuegung.
  Gesamtbuild, Darstellung der echten Arial-Dateien und Gastbedienung offen.
