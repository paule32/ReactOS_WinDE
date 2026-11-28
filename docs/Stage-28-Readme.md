# Stage 28 - Desktop und Taskleiste

Basis: Stage 27. Private Kernel-Shell auf dem RGB565-Framebuffer.

![Desktop](images/stage28-shell.svg)

- Türkiser Desktop, Taskleiste ab Y=566, Startmenü mit zwei Fensteraktionen und Minimieren.
- Klick auf aktive Task-Schaltfläche minimiert, Klick auf andere stellt wieder her bzw. aktiviert. Geschlossene Fenster werden nicht neu erzeugt.
- Versteckte Fenster sind weder sichtbar noch per Hit-Testing oder Tab erreichbar. Fokus fällt auf das andere sichtbare Fenster zurück.
- Shell wird oberhalb der Fenster gezeichnet; Mauszeiger wird beim Neuzeichnen gesichert und wiederhergestellt.
- Keine neue User-Mode-DLL, kein Explorer, keine Uhr, keine Maximierung, keine Programmstarts.

## Speicher

Ab Stage 28: Kernel 48 KiB bei 0x10000–0x1BFFF, PMM-Bitmaps bei 0x1C000 und 0x1E000 (je 8 KiB), FAT12 unverändert bei 0x20000. Kernel LBA 17–112, FAT12 LBA 113–176. Frühere Stages unverändert.

## Test

`python build.py --stage 28` und `python build_iso.py --stage 28`.

`python regression.py --stages 28`

SHELL SELFTEST OK prüft Minimierung, Hit-Testing, Wiederherstellung und Menüaktionen. SHELL DESKTOP OK markiert den abgeschlossenen Zeichenvorgang im Grafikmodus. Kein Screenshot-Nachweis. NASM/QEMU/xorriso fehlen in der Entwicklungsumgebung; der gemeldete grüne Bildschirm aus Stage 25 bleibt unbestätigt behoben.

## Aktualisierung: Fix 1
Der Anwender hat den erfolgreichen Build und den sichtbaren Desktop der vorherigen Fassung bestaetigt. Siehe [Stage 28 Fix 1](Stage-28-Fix1-Readme.md) fuer die Ueberarbeitung von Cursor, Windows-95-Stil und gepufferter Ausgabe.
