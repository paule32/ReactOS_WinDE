# Stage 28 Fix 2 - Cursor-Compositing und Startmenue

Basis: Stage 28 Fix 1. Buildziel bleibt `python build.py --stage 28`.

## Cursor

* 13 x 17 Pixel, schwarze Ein-Pixel-Kontur, gelbgruene Fuellung (RGB565 0x9E66).
* Die aeussere Maske entsteht durch Erweiterung der inneren Maske um einen Pixel in alle acht Richtungen.
* `COMP_DESK` bleibt frei vom Cursor. `COMP_SHADOW` enthaelt nun den letzten veroeffentlichten Frame inklusive Cursor.
* `comp_present_cursor` prueft nur die Zeilen der alten und neuen Cursorposition. Fuer jede neue Cursorzeile wird der Hintergrund in `COMP_CURSOR_ROW` kopiert und die Maske angewendet. Nur abweichende fertige Zeilen werden in den Hardware-Framebuffer und den Shadow-Puffer kopiert. Kein separates Loeschen oder Zeichnen auf der sichtbaren Flaeche nach Compositor-Initialisierung.
* Der alte Save/Restore-Code bleibt fuer Stage 25-27 und die Grafikinitialisierung erhalten. Kein Hardware-Cursor, kein VSync; Tearing bleibt moeglich.

## Startmenue

* Menue: x=4, y=454, 190 x 112 Pixel; 2-Pixel-3D-Rahmen.
* Linker Streifen: x=6, y=456, 24 x 108 Pixel, Navy (0x0010).
* Schriftzug `ReactOS DE 2026` in Gelb (0xFFE0), um 90 Grad gegen den Uhrzeigersinn gedreht, von unten nach oben lesbar. Horizontale Text-Surface 90 x 7 Pixel wird in die Streifen-Surface rotiert. Die fehlenden Kleinbuchstaben e,a,c,t sind ab Stage 28 im Bitmapfont vorhanden.
* Menueaktionen bleiben rechts vom Streifen. Klicks auf den Streifen loesen keine Fensteraktion aus.

## Puffer und Tests

Die neuen Slots liegen innerhalb der bisherigen 4 MiB Surface-Region; Kernelbudget 48 KiB unveraendert. Hosttests pruefen Masken, Slotgrenzen, Rotationsmodell und Cursor-Publikationsmodell. Der erweiterte `comp_selftest` prueft im Gast alte/neue Cursorpositionen und Menuefarben. NASM/QEMU/xorriso sind hier nicht verfuegbar; Build und visuelle Laufzeitpruefung stehen aus.

[Zurueck](../README.md)
