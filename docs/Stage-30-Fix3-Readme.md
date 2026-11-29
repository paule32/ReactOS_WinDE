# Stage 30 Fix 3: Resize-Cursor an Fensterraendern

Basis: `reactos-de-stage30-fix2.zip`. Der Cursor hatte bislang eine einzige Pfeilmaske, obwohl die acht Resize-Zonen bereits implementiert waren. Ab Stage 30 stehen vier zusaetzliche 15x19-RGB565-Masken mit gelbgruener Fuellung und schwarzer Kontur bereit.

![Originale Cursorpixelmasken](images/stage30-fix3-cursors.svg)

| Zone | Cursor |
|---|---|
| Linker / rechter Rand | SIZEWE |
| Oberer / unterer Rand | SIZENS |
| Oben links / unten rechts | SIZENWSE |
| Oben rechts / unten links | SIZENESW |
| Clientbereich / Titelleiste / Desktop | ARROW |

Die Cursorform wird beim Hover im Idle-Consumer aktualisiert, ohne Mausklick. `wm_cursor_update` nutzt `wm_hit`, `sh_visible`, `wm_caption_hit` und `wm_edge_hit`, also dieselben sichtbaren Fenster und Hittest-Grenzen wie die Resize- und Titelleistenlogik. Maximierte Fenster, verdeckte Rahmen, Taskleiste, Startmenue und Titelleistenbuttons ergeben den normalen Pfeil. Eine laufende Resize-Capture behaelt ihre Richtung bis zur Freigabe. Ein normales Verschieben des Fensters behaelt den Pfeil.

Die Resize-Masken besitzen den Hotspot (7,9), der Pfeil behaelt (0,0). Die logischen Mauskoordinaten aendern sich beim Formwechsel nicht. `gfx_cursor_origin` berechnet den vorzeichenbehafteten Bitmap-Ursprung. `gfx_cursor_overlay_row` begrenzt die Ausgabe auf die sichtbaren Spalten; die Compositor-Publikation prueft den alten und neuen Zeilenbereich, auch bei negativen Urspruengen. Ein Formwechsel setzt nur `comp_cursor_dirty`; unveraenderte Fenstersurfaces werden wiederverwendet. Der Shadow-Puffer enthaelt den zuletzt ausgegebenen Cursor, die Desktop-Surface bleibt sauber.

Die bestehende 64-KiB-Kernelaufteilung und das FAT32-Abbild bleiben unveraendert. Stages 1-29 behalten ihre bisherige Cursorlogik.

## Build / Test

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest -v test_resize_cursor test_window_frame test_boot_layout
```

Das bisherige QEMU-Startkommando und die Clang/LLD-Konfiguration bleiben unveraendert. Das persistente `reactos-de-hdd.img` nicht loeschen oder neu formatieren. Im Grafikmodus mit der Maus ohne Klick ueber alle vier Raender und vier Ecken fahren; danach beim Ziehen den Cursor ausserhalb des urspruenglichen Randes bewegen und loslassen. Die Debug-Ausgabe soll `WM CURSOR SELFTEST OK` enthalten.

## Verifikation

57 Hosttests bestanden; der zusaetzliche NASM-Layout-/Buildtest wurde mangels NASM uebersprungen. `test_resize_cursor.py` prueft die Masken und fuehrt die aus den NASM-Routinen uebersetzten x86-Instruktionen in einem Linux-Hostharness aus. Der Test umfasst alle acht Resize-Zonen, Z-Order, Titelleistenbuttons, maximale und minimierte Fenster, Capture, Formwechsel ohne Mausbewegung, signed Clipping an allen vier Bildschirm-Ecken, Shadow- und Hardwarepuffer sowie Guard-Werte. Die neue Gast-Selbstpruefung verwendet die tatsaechliche VESA-Ausgabe und wird vom QEMU-Test verlangt. NASM, QEMU und xorriso fehlen hier; der Gesamtbuild, das 64-KiB-Budget im realen NASM-Build und die grafische Bedienung im Gast sind nicht bestaetigt.
