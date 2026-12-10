# Stage 30 Fix 12 - Nativer PNG-Reader und Amiga-Startbild

## Basis und Bilddatei

Basis: `reactos-de-stage30-fix11.zip`. Das originale `boot2.asm` und
`src/include/boot2_menu.inc` bleiben bytegenau erhalten. Die Startziele 1-3,
Desktop-Fix, Netzwerk, USB-HID und FAT32 bleiben erhalten.

Die benoetigte Datei ist **`src/apps/amiga/boot.png`**. Sie war in der
bereitgestellten Fix-11-Basis nicht enthalten. Daher liegt als getrennte
Ersatzdatei `src/apps/amiga/boot-fallback.png` der 800x600-Ausschnitt des
vorher vom Benutzer bereitgestellten Amiga-Screenshots ohne QEMU-Titelleiste
vor. Eine vorhandene eigene `boot.png` wird nicht ueberschrieben. Der Build
bevorzugt `boot.png` und verwendet die Ersatzdatei nur, wenn sie fehlt. Eine
vorhandene, aber ungueltige `boot.png` verursacht einen Build-Fehler, soweit
die Headerpruefung dies feststellen kann; keine stille Ersetzung.

## Nativer PNG-Reader

`src/native/image/png.c` / `png.h` implementieren einen freistehenden
PNG-/zlib-/DEFLATE-Decoder ohne externe Bibliotheken im Gast:

- PNG-Signatur, IHDR, PLTE, tRNS, aufeinanderfolgende IDAT und IEND;
- CRC32 je Chunk, zlib-Header und Adler32 der entpackten Daten;
- DEFLATE Stored Blocks, feste/dynamische Huffman-Tabellen, 32-KiB-LZ-Fenster;
- alle fuenf Scanline-Filter (None, Sub, Up, Average, Paeth);
- Graustufen (1/2/4/8/16 Bit), RGB und RGBA (8/16 Bit pro Kanal),
  indizierte Farben (1/2/4/8 Bit), Graustufen mit Alpha (8/16 Bit);
- Alpha-Compositing gegen weissen Hintergrund, RGB565-Ausgabe;
- Originalgroesse, wenn passend, sonst proportional verkleinert
  (Nearest Neighbor), immer mittig auf 800x600 dargestellt;
- begrenzte Dimensionen bis 2048x2048, Eingabedatei bis 131064 Bytes,
  exakt 192 KiB vom Aufrufer bereitgestellter Arbeitsspeicher;
- keine Adam7-Interlace-, APNG-Animations- oder ICC-/Gamma-Korrektur.

```c
int png_render_rgb565(const u8 *file, u32 size, u16 *dst,
                      u32 width, u32 height, void *workspace,
                      u32 work_bytes);
```

Rueckgabewert 0 bedeutet Erfolg. -1 bezeichnet ungueltige Aufrufparameter,
-2 ungueltige/unsupported PNG-Struktur, -3 ungueltigen komprimierten
Datenstrom oder Pixeldaten. Die Ziel-Surface kann bei einem Fehler teilweise
beschrieben sein; daher darf sie erst nach Erfolg sichtbar publiziert werden.

## Integration

`amiga_asset.py` uebernimmt die urspruenglichen PNG-Bytes unveraendert in das
Bootabbild. Es findet keine Konvertierung in ein Rohbild auf dem Host statt.
Die PNG-Datei steht auch als `amiga/boot.png` im sichtbaren ISO-Dateibaum.

| Bereich | Adresse/LBA |
| --- | --- |
| Native Module (unveraendert) | LBA 209-336 / 0x40000 |
| Amiga-PNG-Paket (8-Byte-Header + PNG + Sektor-Padding) | ab LBA 337 |
| Paket im konventionellen Speicher | 0x78000-0x97fff (exklusives Ende 0x98000) |
| Native C-Stack (waechst nach unten) | 0x70000-0x77fff |
| PNG-Ziel-Surface (nur bei Ziel 4) | 0x54822000, 1 MiB |
| PNG-Arbeitsspeicher | 0x54922000, 192 KiB |

Der BIOS-Loader laedt das Paket nur fuer Ziel 4 und prueft vorher per INT 12h,
dass mindestens 608 KiB konventioneller Speicher vorhanden sind. Einzelne
512-Byte-CHS-Lesevorgaenge vermeiden 64-KiB-DMA-Grenzueberschreitungen.
Das Paket ist durch `APNG` und eine 32-Bit-Laenge gekennzeichnet (kein
Verweis auf Animated PNG). BootInfo (44 Byte), Kernelbudget (64 KiB), FAT12
und native Ladeadressen bleiben unveraendert. Das FAT32-HDD-Abbild wird
nicht benoetigt und nicht veraendert.

Die native API wird nur in Stage 30 um Magic `PNG1` bei Offset 0x84 und
`png_render_rgb565` bei Offset 0x88 erweitert. `amiga_png30.asm` nutzt den
bestehenden cdecl-Bridge-Stack und PMM/VMM. Das dekodierte Bild wird einmalig
in den echten VESA-Framebuffer kopiert, danach werden die temporaeren
physischen Bild-/Arbeitsseiten wieder freigegeben. Bei Lese-/Speicherfehlern
im Loader wird das Bootmenue mit Fehlermeldung angezeigt. Bei Parser- oder
Allokationsfehlern im Kernel wird die bisherige Splash-Zeichnung verwendet.

## Bauen und starten

Die eigene PNG-Datei vor dem Build unter `src/apps/amiga/boot.png` ablegen
und normal neu bauen:

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

QEMU wie bisher starten und Menuepunkt 4 waehlen. Erfolgsmarker:
`AMIGA PNG DISPLAY OK`. Fehler: `AMIGA PNG ERROR - USING LEGACY SPLASH`.
Das Bild ist weiterhin ein Startbild, kein Amiga-Emulator.

Optionaler Gasttest (QEMU erforderlich):

```sh
python test_boot.py --stage 30 --amiga-png --qemu /ucrt64/bin/qemu-system-i386.exe dist/reactos-de-stage30.iso
```

## Tests

7 neue Hosttests pruefen die originalgetreue Einbettung, Bevorzugung der
Benutzerdatei, ABI und Bootlayout, PNG-Farbformate, die drei DEFLATE-Modi,
alle Zeilenfilter, IDAT-Splitting, 32-KiB-Fenster, Skalierung, Alphakanal,
Fehlereingaben und die RGB565-Pixel aller 480000 Pixel des Ersatzbildes.
Die bisherige Regressionstest-Suite laeuft ebenfalls. Native ELF-i386-Builds
mit GCC und Clang/LLD bleiben in den vorhandenen 64-KiB-/128-KiB-Grenzen.
NASM, xorriso und QEMU fehlen in der aktuellen Testumgebung: echter
Loader-/Kernel-/ISO-Build und Gastdarstellung sind nicht bestaetigt.
