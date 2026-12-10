# Stage 30 Fix 2: NASM-Kernelbudget und Bootlayout

Basis: `reactos-de-stage30-fix1.zip`. Der gemeldete NASM-Fehler `TIMES value -2192 is negative` entspricht einem 51.344 Byte grossen Kernel bei 49.152 Byte reserviertem Platz. Die neuen Fensterfunktionen bleiben unveraendert. Ab Stage 30 wird das Flat Binary auf 65.536 Byte (128 Sektoren) gepolstert. Stages 1–29 behalten ihre bisherigen Layouts.

## Sektoraufteilung des 1,44-MiB-Bootabbilds

| Inhalt | Stage 30 Fix 1 | Stage 30 Fix 2 |
|---|---:|---:|
| Bootsektor | 0 | 0 |
| Loader | 1–16 | 1–16 |
| NASM-Kernel | 17–112 | 17–144 |
| FAT12-RAM-Disk | 113–176 | 145–208 |
| Native C-Module | 177–304 | 209–336 |
| Frei | 305–2879 | 337–2879 |

Der BIOS-Loader liest weiterhin sektorenweise; der letzte Kernel-Sektor wird bei ES:BX=1000:FE00 geladen. Danach endet die Schleife anhand des LBA und der Offset wird vor der naechsten Komponente auf Null gesetzt. Es erfolgt kein BIOS-Lesezugriff ueber die 64-KiB-Grenze hinaus.

## Physische Speicherbereiche (Ende exklusiv)

| Komponente | Start | Ende |
|---|---|---|
| NASM-Kernel | 0x10000 | 0x20000 |
| FAT12-RAM-Disk | 0x20000 | 0x28000 |
| Bisherige Scratch-, PnP- und Usermode-Bereiche | 0x28000 | 0x30000 |
| Registry-Tabellen | 0x30000 | 0x31280 |
| PMM-Belegungsbitmap | 0x32000 | 0x34000 |
| PMM-Ownership-Bitmap | 0x34000 | 0x36000 |
| Native C-Module | 0x40000 | 0x50000 |
| Native BSS | 0x50000 | 0x70000 |
| Nativer Aufrufstack | 0x70000 | 0x78000 |

Die Bitmaps liegen in einem zuvor unbenutzten Bereich unterhalb 2 MiB. `pmm_init` prueft weiterhin die BIOS-E820-Karte und reserviert die ersten 2 MiB. Die nativen Ladeadressen, das FAT32-Festplattenabbild und die persistente Registry bleiben unveraendert.

## Build

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Das bisherige Stage-30-Bootabbild muss neu erzeugt werden; `build_iso.py` weist das alte Stage-30-Layout ab. Die persistente Datei `reactos-de-hdd.img` nicht loeschen oder neu formatieren. QEMU-Parameter sowie die Clang/LLD-Konfiguration bleiben unveraendert.

`src/include/bootlayout.inc` buendelt die NASM-Grenzen, `boot_layout.py` die Python-Grenzen. `export_fixtures.py` verwendet die neue FAT12-Position; die frueheren Stages werden weiterhin an ihrer urspruenglichen Position extrahiert.

## Teststatus

55 Hosttests bestanden; ein zusaetzlicher NASM-Test wurde mangels NASM uebersprungen. Dieser Test prueft die echten NASM-Konstanten und assembliert Loader und Kernel fuer Stage 28, 29 und 30 sowie die Stage-30-Fault-Varianten, wenn NASM installiert ist. Die C-i386-Verlinkung ist erfolgreich (27.993 Byte Text, 124.732 Byte BSS). QEMU und xorriso fehlen ebenfalls. Die Behebung des gemeldeten Assemblerfehlers ist durch die vergroesserten Grenzen begruendet, der tatsaechliche NASM-/ISO-/Gastbuild ist hier nicht bestaetigt.
