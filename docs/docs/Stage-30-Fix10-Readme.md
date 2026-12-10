# Stage 30 Fix 10 - Bootmenue Buildkorrektur

Basis: `reactos-de-stage30-fix9.zip`. Buildziel bleibt Stage 30.

## Fehlerkorrekturen

- `menu_up` und `menu_down` verwenden die gemeinsame globale Sprungmarke
  `menu_redraw`. Der Verweis auf das nicht existierende lokale Label
  `menu_down.redraw` ist entfernt. Pfeil hoch/runter bleibt zyklisch (0..3).
- Vor VBE-Funktion 4F01h wird ES wieder auf DS gesetzt. Der BIOS-Puffer
  `modeinfo` liegt im Loader, nicht im VGA-Textspeicher B800h.
- Uhrabfrage erhaelt DS, ES und DI; ohne Tasteneingabe wartet der Loader
  auf den naechsten Interrupt statt kontinuierlich das BIOS aufzurufen.
  Eine versehentlich doppelt gezeichnete erste Menuezeile entfaellt.
- RTL8139 und UHCI akzeptieren den erweiterten 44-Byte-Boot-Info-Header
  sowie den bisherigen 40-Byte-Header. Der E820-/DMA-Bereichsschutz bleibt
  unveraendert. Die gemeinsamen C-Konstanten liegen in `src/include/bootinfo.h`.
- Die vier Startziele und die erweiterte Boot-Info-Struktur werden nur
  ab Stage 30 assembliert. Stage 2 bis 29 verwenden weiterhin den alten
  Zweipunkt-Loader und den 40-Byte-Header. Die C64-/Amiga-Vorschau ist statisch;
  sie aktiviert keinen Window Manager ohne initialisierte Compositor-Surfaces.

## Bauen

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Das bisherige FAT32-Abbild und die Toolchain-Konfiguration bleiben erhalten.

## Testnachweis

- `python -m unittest discover -v`: 82 Tests, 81 bestanden, 1 uebersprungen
  (NASM nicht installiert).
- Neu: statische Pruefung der NASM-Sprungmarken in allen Loader-Varianten
  von Stage 2 bis 30, VESA-Segmentpruefung und Boot-Info-Konstanten.
- UHCI-Register-/DMA-Modell: Enumeration mit Headergroessen 40 und 44;
  ungueltige Groesse 42 wird abgewiesen.
- Freestanding-i386-Build mit GCC/GNU LD sowie Clang/LLD erfolgreich.
- Vollstaendige NASM-Assemblierung, ISO-Build und QEMU-Gasttest weiterhin
  offen: NASM, xorriso und QEMU fehlen in der Testumgebung.
