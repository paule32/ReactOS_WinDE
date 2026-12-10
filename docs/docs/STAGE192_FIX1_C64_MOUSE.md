# Stage 192 Fix 1 – C64-Maus im logischen VIC-II-Pixelraster

Basis: `ReactOS_DE_Stage192_Shared_USB_HID8.zip`.

## Bitmapmodus und Farbblöcke

`POKE 53272,24:POKE 53265,59` aktiviert den hochauflösenden Bitmapmodus
mit Bildschirmmatrix bei $0400 (1024) und Bitmap bei $2000 (8192), sofern
VIC-Bank 0 aktiv ist und das Multicolor-Bit von $D016 gelöscht ist.
In diesem Modus enthält jedes Byte der Bildschirmmatrix zwei Farbnibbles
für eine 8x8-Pixel-Zelle. Bei leerer Bitmap (Nullbits) wird das untere
Nibble angezeigt. Der vorherige BASIC-Text wird daher als Farbblöcke
sichtbar. Das ist kein Fehler der Skalierung. Ein automatisches Löschen
von RAM beim Moduswechsel wäre mit dem POKE-Registermodell unvereinbar.

## Mausposition und Raster

- Logische Mauskoordinaten X=0..319, Y=0..199; Start (160,100).
- Host-Framebuffer 800x600 RGB565; C64-Inhalt X=80..719, Y=100..499.
- Abbildung: `hostX = 80 + 2*x`, `hostY = 100 + 2*y`.
- Ein relativer HID-Schritt entspricht einem logischen VIC-Pixel (zwei
  Hostpixel). Keine halben logischen Pixel.
- Bestehende 12x16-Maske einschließlich Kontur auf 24x32 Hostpixel
  skaliert. Das ist eine gewählte Cursorgröße; kein emuliertes VIC-Sprite.
- Dirty-Rectangles in physischen Koordinaten; alte und neue Rechtecke
  werden bei Überlappung vereinigt und an der C64-Fläche abgeschnitten.
- Ein horizontaler logischer Pixelschritt: höchstens 26x32=832 Hostpixel
  bzw. 1664 Bytes RGB565. Zwei disjunkte Rechtecke: höchstens 1536
  Hostpixel bzw. 3072 Bytes. Kein neuer Vollbildpuffer.
- Dirty-Bitmapzellen werden direkt mit dem Pointer zusammengesetzt,
  sodass beim Zeichnen unter dem Cursor kein kurzzeitiges Löschen nötig ist.
- Textcursor unverändert: 40x25 Zeichen, 16x16 Hostpixel pro Zeichen.
- Keine Änderungen am gemeinsamen USB-HID-Treiber oder den übrigen UIs.

## BASIC-Beispiel (nach frischem C64-Start)

```basic
10 POKE 53272,24:POKE 53265,59
20 FOR I=1024 TO 2023:POKE I,22:NEXT I
30 FOR I=8192 TO 8199:POKE I,255:NEXT I
40 GET A$:IF A$="" THEN 40
50 POKE 53265,27:POKE 53272,20
60 PRINT CHR$(147)
```

`22 = 16*1+6`: Weiß für gesetzte Bits, Blau für gelöschte Bits.
Das Beispiel setzt eine anfangs leere Bitmap voraus. Die ersten acht
Bitmapbytes erzeugen ein weißes 8x8-Quadrat oben links (16x16 Hostpixel).
Beim Füllen werden vorhandene Textcodes überschrieben; die Rückkehr
in den Textmodus löscht den Textbildschirm. Der Programmspeicher bleibt
unverändert. Während des Wartens in Zeile 40 kann die Maus getestet werden.
Eine beliebige Taste beendet die Demo. Dieser BASIC-Demoablauf wurde
nicht im QEMU-Gast getestet.

## Build und Tests

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
python -m unittest -v test_c64_mouse192.Mouse192 test_c64_mouse191.Mouse191 test_hid192.SharedHID192 test_c64186.C64Stage186
```

22 gezielte Hosttests bestanden; drei neue Tests umfassen logische
Koordinaten, 2x2-Raster, Clipping, dirty cell compositing und RAM-Semantik.
Ein bisheriger Maus-Regressionstest wurde an den neuen Maßstab angepasst.
Nativer i386-Build erfolgreich: 121740/196608 Bytes Code, 241052/262144
Bytes BSS. Linker meldet wie im Basisstand ein RWX-LOAD-Segment.
NASM, QEMU und xorriso sind hier nicht verfügbar; vollständiger BIOS/ISO-
Build und die Darstellung im Gast sind nicht verifiziert.
