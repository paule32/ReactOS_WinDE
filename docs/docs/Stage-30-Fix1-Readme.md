# Stage 30 Fix 1: Fensterrahmen und dynamische Geometrie

Basis: `reactos-de-stage30.zip`. Die Netzwerk-, FAT32-, Registry-, Explorer- und Font-Viewer-Funktionen bleiben erhalten. Alle bisherigen Stages bleiben separat baubar; die neue Fenstergeometrie ist ab Stage 30 aktiv.

![Schematische Fensterrahmen und Resize-Zonen](images/stage30-fix1-frame.svg)

## Bedienung

- Rechts in der Titelleiste: Minimieren, Maximieren/Wiederherstellen, Schliessen (je 14 x 14 Pixel, mit zwei Pixel Abstand).
- Minimierte Fenster behalten Inhalt, Position und Groesse. Ueber den Taskleistenknopf oder das Startmenue werden sie wieder aktiviert. Maximierte Fenster bleiben beim Minimieren maximiert.
- Maximieren nutzt die 800 x 566 Pixel grosse Desktop-Arbeitsflaeche. Die Taskleiste bleibt sichtbar. Ein erneuter Klick stellt die exakt zuvor gespeicherte Geometrie wieder her.
- Mit gedrueckter linker Maustaste am Rahmen ziehen: links, rechts, oben, unten sowie alle vier Ecken. Die Randzone ist fuenf Pixel breit, die Eckzone erstreckt sich zwoelf Pixel entlang des Randes. Die gegenueberliegende Kante bleibt beim Ziehen fest.
- Maximierte Fenster lassen sich erst nach Wiederherstellung verschieben oder skalieren. Normale Titelleistendrag-Funktion sowie die 21-Pixel-Sichtbarkeitsregel bleiben erhalten.
- Mindestgroesse Fenster 1 (Explorer/Font Viewer): 300 x 260; Fenster 2 (Settings): 220 x 172. Damit bleiben die bisherigen fest positionierten Controls, Menuepunkte und Listen bedienbar. Beim Font Viewer bleibt die Vorschau in ihren bisherigen Schriftgroessen, bei schmaleren Fenstern wird sie geclippt; keine neue Rasterisierung bei jedem Resize.
- Die Pointer-Spitze erreicht jetzt auch x=799 und y=599, die Cursor-Maske wird an der Bildschirmgrenze geclippt.

## Implementierung

`src/kernel/wm/frame30.asm` enthaelt Hit-Testing, Resize-Capture, Maximize-State, gespeicherte Restore-Rechtecke und die beiden neuen Caption-Buttons. `desktop.asm` integriert diese in den vorhandenen PS/2-Maus-Dispatch. Die Groesse wird aus dem urspruenglichen Rechteck und dem Mausdelta ermittelt; beim Loslassen endet der Capture-Zustand. Die Aenderungen invalidieren die betroffene Window-Surface; reine Positionsaenderungen verwenden weiterhin deren Cache.

Der Compositor behielt seine alten Kontroll-/Font-Surfaces und erweitert ab Stage 30 die beiden Fenster-Surfaces auf je 1 MiB. Bei 800 x 566 RGB565 sind jeweils 905600 Bytes erforderlich. Die neue Zuordnung ist:

| Virtueller Bereich | Funktion |
|---|---|
| 0x54000000 - 0x540FFFFF | Desktop |
| 0x54100000 - 0x541FFFFF | Shadow |
| 0x54200000 - 0x542FFFFF | Fenster 1 |
| 0x54300000 - 0x543FFFFF | Controls und Font-Cache |
| 0x54400000 - 0x544FFFFF | Fenster 2 |

Der PMM stellt die Seiten bereit. Gesamtbereich: 5 MiB plus Paging-Overhead. Die vorherigen Stages behalten 4 MiB und 512 KiB je Fensterslot. Die neuen Caption-Buttons besitzen eigene kleine Surfaces; bestehende Control-Adressen sind unveraendert. Das Bootlayout und der native C-Bereich sind unveraendert. Die 48-KiB-NASM-Kernelgrenze wurde nicht verschoben; der Gesamtbuild muss deren Einhaltung bestaetigen.

## Build

```sh
python build.py --stage 30
python build_iso.py --stage 30
```

Das bisherige FAT32-Abbild und die Clang/LLD-Konfiguration bleiben unveraendert. Das QEMU-Startkommando aus Stage 30 gilt weiterhin.

## Tests

```sh
python -m unittest discover -v
python test_boot.py --stage 30 dist/reactos-de-stage30.iso
```

`test_window_frame.py` prueft die Speichergrenzen und die tatsaechlichen Geometrie-Instruktionen in einem isolierten GNU-as-Host-Harness mit Shell-Stubs. Falls der Host keine ELF32-Ausfuehrung erlaubt, verwendet der Harness x86-64 mit 32-Bit-Geometrieoperanden und angepassten Register-Saves. Das ist kein vollstaendiger NASM-Kerneltest. `frametest30.asm` ist ein Gast-Selbsttest, der reale `wm_input`-Dispatch-Aufrufe fuer alle acht Resize-Richtungen, Minimieren, Taskleisten-Restore, Maximieren, Restore und beide grossen Surfaces prueft. Er meldet `WM FRAME SELFTEST OK` und setzt die Startgeometrien wieder zurueck. `test_boot.py` und CI erwarten diese Meldung im Grafikmodus.

In der Entwicklungsumgebung sind NASM, QEMU und xorriso nicht vorhanden. Der NASM-Gesamtbuild, die Ausfuehrung des Gast-Selbsttests und die praktische Darstellung sind nicht bestaetigt. Die 53 Hosttests und der unveraenderte native i386-C-Build wurden erfolgreich ausgefuehrt. Zwei feste Fenster-Slots bleiben bestehen; noch keine allgemeine Control-Layout-Engine, kein Doppelklick-Maximize und keine speziellen Resize-Cursor.
