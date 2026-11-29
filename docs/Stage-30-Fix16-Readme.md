# Stage 30 Fix 16 - Kernel-Relokation und 192 KiB Ladebudget

Basis: `reactos-de-stage30-fix15.zip`. Keine bisherigen Dateien werden entfernt.

## Anlass

Der gemeldete NASM-Fehler `TIMES value -2442 is negative` entspricht einem
Kernel von 67.978 Bytes bei einem bisherigen Budget von 65.536 Bytes.
Nur die TIMES-Konstante zu vergroessern waere nicht ausreichend: Der
bisherige Kernel endet direkt vor der FAT12-RAM-Disk, und ein BIOS-Leseoffset
mit 16 Bit wuerde bei 64 KiB umbrechen.

## Bootpfad

Stage 30 reserviert jetzt 384 Sektoren (196.608 Bytes) fuer den NASM-Kernel.
Der BIOS-Loader liest jeden Sektor in ein eigenes ES:0000-Fenster und
berechnet das Segment aus der LBA. Der letzte Sektor endet bei 0x40000.
Das BIOS meldet vor den Ladevorgaengen mindestens 352 KiB konventionellen
Speicher; fuer das native Modul und die Retro-Assets gelten weiterhin die
bisherigen separaten Speicherpruefungen.

Die E820-Pruefung verlangt eine aktivierte, nutzbare Speicherregion, welche
den gesamten Zielbereich 0x100000 bis 0x12ffff umfasst, und weist alle
ueberlappenden reservierten Eintraege zurueck. Nach verifizierter A20-Aktivierung
und Eintritt in den Protected Mode kopiert der Loader den vollstaendigen
Kernel an 0x100000, leert den alten Staging-Bereich und kopiert erst dann
die FAT12-RAM-Disk an ihre bisherige Adresse. Der temporare FAT12-Puffer
wird ebenfalls geloescht. Der Kernel wird mit ORG KERNEL assembliert und
der Start erfolgt ueber den 32-Bit-Far-Jump an dieselbe Adresse.

Der PMM reserviert bereits die ersten 2 MiB. Registry, PMM-Bitmaps, nativer
C-Code, C-BSS, FAT12, PNG-/C64-Asset-Fenster und DMA-Adressen bleiben im
laufenden Kernel unveraendert. Das VESA-LFB muss bei Stage 30 oberhalb
bzw. bei 2 MiB beginnen; die bisherige Bereichsueberlaufpruefung bleibt.
Stages 1 bis 29 behalten ihre bisherige Ladegeometrie.

## Layout

| Bereich | Physisch (Ende exklusiv) |
| --- | --- |
| Kernel-Staging, nur beim Booten | 0x10000 - 0x40000 |
| Native C-Module | 0x40000 - 0x50000 |
| FAT12-Staging, nur beim Booten | 0x50000 - 0x58000 |
| FAT12 nach Relokation | 0x20000 - 0x28000 |
| Native BSS nach Initialisierung | 0x50000 - 0x70000 |
| Amiga-PNG / C64-ROM (alternativ) | 0x78000 - 0x98000 |
| Kernel nach Relokation | 0x100000 - 0x130000 |
| RTL8139-/UHCI-DMA | 0x180000 - 0x194000 |

Staging und Laufzeitbereiche sind verschiedene Lebensphasen; die
ueberlappenden Bereiche werden erst nach dem Kopieren wiederverwendet.

| Bootabbild | LBA inklusive |
| --- | --- |
| Bootsektor | 0 |
| Loader | 1-16 |
| NASM-Kernel | 17-400 |
| FAT12 | 401-464 |
| Native C-Module | 465-592 |
| PNG-Slot | 593-848 |
| C64-ROM-Slot | 849-857 |

`boot_layout.py` und `src/include/bootlayout.inc` spiegeln dieselbe Geometrie.
`build_iso.py`, die Fixture-Extraktion und die Asset-Packung verwenden die
abgeleiteten Sektorpositionen. Alte Stage-30-Bootabbilder werden von
`build_iso.py` anhand der fehlenden Signatur am neuen Native-LBA abgewiesen.
Das externe FAT32-Festplattenabbild bleibt unveraendert verwendbar.

## Build

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Fuer Stage 30 assembliert `build.py` den Kernel zuerst ohne TIMES-Padding,
misst die tatsaechliche Groesse und fuellt ihn auf die konfigurierte
Laenge auf. Es meldet belegte Bytes und verbleibende Reserve. Ist das
Budget zu klein, wird eine ausdrueckliche Ueberschreitungsdiagnose erzeugt.
Direkte NASM-Builds ohne `KERNEL_UNPADDED` behalten den TIMES-Guard.

## Tests

- 102 Hosttests: 101 bestanden, 1 uebersprungen (NASM nicht installiert).
- Neue x86-64-GNU-Hostbruecke: tatsaechliche uebersetzte Loader-Instruktionen
  fuer die E820-Pruefung, alle 384 Sektor-Zieladressen, die vollstaendige
  Kernelkopie, FAT12-Wiederherstellung und Bereinigung der Staging-Puffer.
  BIOS, Segmentregister und A20 werden dabei nicht emuliert.
- GCC/GNU ld und Clang/LLD: native i386-Module erfolgreich gelinkt.
  Clang: 63.288 Bytes Code/Konstanten, 124.932 Bytes BSS; die separaten
  64-/128-KiB-Grenzen der nativen C-Module bleiben unveraendert.
- NASM-Gesamtbuild, ISO-Erzeugung und QEMU-Gaststart offen; die Werkzeuge
  fehlen in der Testumgebung. Die 67.978 Bytes stammen aus dem gemeldeten
  Fix-15-Fehler, nicht aus einer neuen NASM-Messung.
