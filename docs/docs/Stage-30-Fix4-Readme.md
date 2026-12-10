# Stage 30 Fix 4: Laengere Resize-Cursor

Basis: `reactos-de-stage30-fix3.zip`. Die beiden geraden Resize-Cursor werden in ihrer Ziehrichtung verlaengert, nicht proportional skaliert. Pfeilspitzen, Strichstaerke, Farbe, schwarze Kontur und alle Resize-Hittest-Zonen bleiben unveraendert.

![Originale Pixelmasken vorher und nachher](images/stage30-fix4-cursors.svg)

| Cursor | Vorher (Bitmap) | Nachher (Bitmap) | Hotspot |
|---|---|---|---|
| SIZEWE (links/rechts) | 15 x 19 | 19 x 19 | (9,9) |
| SIZENS (oben/unten) | 15 x 19 | 15 x 22 | (7,10) |
| SIZENWSE / SIZENESW | 15 x 19 | 15 x 19 | (7,9) |
| ARROW | 15 x 19 | 15 x 19 | (0,0) |

Die angegebenen Erweiterungen sind die gesamte Laengenzunahme (4 Pixel horizontal, 3 vertikal). Bei der geraden vertikalen Bitmaphoehe 22 liegt der Hotspot auf der oberen mittleren Zeile. Die logischen Mauskoordinaten aendern sich beim Formwechsel nicht.

`cursor30.asm` nutzt pro Form Breite, Hoehe und Hotspot. Die horizontale Maske wird als 32-Bit-Zeilen gespeichert, die anderen behalten 16-Bit-Zeilen. Die Ausgabe testet die Bits entsprechend der tatsaechlichen Breite und clippt gegen den Bildschirm. `compositor.asm` speichert die Hoehe des zuletzt dargestellten Cursors und prueft beim reinen Cursor-Update die alten und neuen Zeilenbereiche getrennt. Dadurch bleiben beim Wechsel vom 22-Pixel-Cursor zum kuerzeren Cursor keine Pixel zurueck. Stages bis 29 bleiben unveraendert.

## Build

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Das bisherige QEMU-Kommando, das FAT32-Abbild und die 64-KiB-Kernelaufteilung bleiben unveraendert.

## Verifikation

`python -m unittest discover -v`: 58 Tests, davon 57 bestanden, ein NASM-Test uebersprungen. Die x86-Hosttests pruefen die tatsaechlichen Breiten und Hoehen, Hotspots, den Formwechsel bei stationaerer Maus, die Entfernung zusaetzlicher alter Pixel, Clipping und Guard-Werte. Die Boot-Selbstpruefung wurde um die letzte Zeile der vertikalen Maske erweitert. Native i386-C-Verlinkung mit GCC/LD erfolgreich. NASM, QEMU und xorriso fehlen in der Testumgebung; ein echter NASM-/ISO-Build und die grafische Gastdarstellung sind nicht bestaetigt.
