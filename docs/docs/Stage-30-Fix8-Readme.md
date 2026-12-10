# Stage 30 Fix 8: Schwarzer Bildschirm bis zum fertigen Desktop

Basis: Stage 30 Fix 7. Alle bisherigen Projektdateien bleiben erhalten.

## Ursache und Loesung

Bisher zeichnete `gfx_init` sichtbare GDI-Testmuster direkt in den VESA-Framebuffer. `comp_selftest`, `wm_frame_selftest` und `wm_cursor_selftest` veraenderten danach den sichtbaren Desktop. Beim Start wurden deshalb kurz Testgrafiken, Menues, verschiedene Fenstergeometrien und Cursorformen angezeigt.

Stage 30 setzt den VBE-Modus ohne Preservation-Bit. Der Loader validiert ausserdem den gesamten physischen Framebuffer-Bereich und loescht die sichtbaren 800 x 600 RGB565-Pixel nach Eintritt in den Protected Mode, unter Beruecksichtigung des BIOS-Pitch. `gfx_init` prueft die schwarzen Eckpixel und initialisiert Grafikdaten und Cursorposition; es zeichnet keine Demo mehr auf den Bildschirm. Die RAM-basierten GDI-Tests bleiben erhalten.

1. `comp_init` mappt zusaetzlich die temporaere Boot-Surface `COMP_BOOT_FB` und speichert die echte Framebuffer-Adresse und deren Pitch.
2. `comp_boot_begin` leitet die normale Compositor-Ausgabe in diese RAM-Surface um. Damit funktionieren auch die pixelbasierten GUI-Selbsttests und die Shadow-Vergleiche, ohne den Bildschirm zu veraendern.
3. Nach allen Tests wird der wiederhergestellte Desktop vollstaendig zusammengesetzt.
4. `comp_boot_finish` gibt die 256 temporaeren physischen Seiten frei und stellt mit `comp_boot_publish` den echten Framebuffer wieder her. `comp_first` wird auf 0 gesetzt, damit alle 600 Zeilen geschrieben werden (auch wenn die Shadow-Surface bereits mit dem Desktop uebereinstimmt). Zwei Pixel werden aus dem echten Framebuffer zurueckgelesen und mit dem Shadow verglichen.
5. Danach gelten wieder die regulaeren Dirty-/Cursor-/Move-Cache-Regeln aus Fix 7.

| Bereich | Adresse | Groesse |
|---|---|---|
| Desktop Surface | 0x54000000 | 1 MiB |
| Shadow Buffer | 0x54100000 | 1 MiB |
| Move-Cache | 0x54622000 | 1 MiB |
| Boot-Surface (nur waehrend Start) | 0x54722000 | 1 MiB |

Die Boot-Surface liegt unmittelbar hinter dem regulaeren Compositor-Bereich. Ihre Datenseiten werden freigegeben; der bestehende VMM hat noch keine Page-Table-Reclamation. Die Kernel-/Bootlayout-Grenzen, alle nativen C-Module und das persistente FAT32-Abbild bleiben unveraendert. Stage 29 und aelter behalten den bisherigen Grafikstart.

Fatal- und STOP-Ausgabe greifen weiterhin direkt ueber BootInfo auf den echten VESA-Framebuffer zu; Fehler werden nicht versteckt. Der Textmodus bleibt unveraendert. Es wird kein VGA-spezifischer Display-Off-Schalter verwendet. Der finale Transfer ist ein vollstaendiger Frame, jedoch kein hardwareseitiger VSync/Page-Flip; eine atomare Anzeige wird nicht garantiert.

## Build

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Die Clang-Umgebung, QEMU-Parameter und das vorhandene HDD-Abbild bleiben wie in Fix 7. Im Debuglog erscheinen im Grafikmodus neu:

```text
DESKTOP BOOT BUFFER READY
COMPOSITOR SELFTEST OK
WM FRAME SELFTEST OK
WM CURSOR SELFTEST OK
DESKTOP FIRST FRAME OK
WM DESKTOP OK
```

## Tests

- 79 Hosttests insgesamt: 78 bestanden, ein NASM-Test uebersprungen.
- Isolierter x86-Instruktionstest mit simuliertem LFB (1632 Byte Pitch): alle sichtbaren Pixel bleiben waehrend der RAM-Testframes schwarz, Padding und Guard-Woerter unveraendert. Erster kompletter Frame entspricht bytegenau dem Shadow, Cursor-Overlay stimmt, nachfolgend unveraenderter Frame schreibt keine Zeilen. PMM-Aufrufe fuer genau 256 Boot-Seiten geprueft (PMM selbst gemockt).
- Boot-Reihenfolge und Speichergrenzen statisch geprueft; QEMU-Smoke-Test erwartet die neue Debug-Marker-Reihenfolge.
- Native GCC- und Clang/LLD-i386-Verlinkung erfolgreich. NASM, QEMU und xorriso fehlen: vollstaendiger Kernel-Build, echtes VESA-Verhalten und Boot-Flimmern im Gast noch nicht bestaetigt.
