---
layout: default
title: Stage 8 - Datenträger und FAT
---

# Stage 8 – Datenträger und Dateisysteme

Auf Basis von Stage 7. NASM, IA-32, Legacy BIOS, Protected Mode und Paging bleiben erhalten. Stage 8 ergänzt einen lesenden Blockgeräte-Layer und ein kleines VFS für FAT12, FAT16 und FAT32.

![Blockgeräte- und Dateisystemarchitektur](images/stage8-fat.svg)

## Bootmedium und Speicherlayout

Das El-Torito-ISO enthält weiterhin ein 1,44-MiB-Rohabbild, **kein vollständig FAT-formatiertes Bootmedium**. Der Loader lädt zusätzlich ein kleines FAT12-Volume in den RAM, bevor er den Protected Mode aktiviert. Dadurch funktioniert das ISO auch ohne zusätzliche Festplatte und ohne BIOS-Aufrufe aus dem Kernel.

| LBA (512 Bytes) | Inhalt |
| --- | --- |
| 0 | BIOS-Bootsektor |
| 1–16 | Loader (8 KiB) |
| 17–48 | Kernel (16 KiB) |
| 49–112 | FAT12-Volume (32 KiB) |
| ab 113 | frei |

| Physische Adresse | Zweck |
| --- | --- |
| 0x20000–0x27FFF | RAM-Volume |
| 0x28000–0x283FF | FAT-Sektor und Folgesektor |
| 0x28400–0x285FF | Daten-/Verzeichnissektor |
| 0x28800–0x28ABB | 700-Byte-Testpuffer |

Alle Bereiche liegen im bisherigen reservierten unteren Speicher und im Identity Mapping. Wie in Stage 7 wird ausreichend konventioneller RAM vorausgesetzt.

## Module und Schnittstellen

| Modul | Aufgabe |
| --- | --- |
| `src/drivers/storage/ata.asm` | Primärer Master, ATA PIO LBA28, Polling, 512 Byte |
| `src/kernel/io/blockdevice.asm` | RAM- oder ATA-Sektor lesen |
| `src/filesystem/fat.asm` | BPB, FAT-Typ, Root-Verzeichnis und Clusterketten |
| `src/filesystem/vfs.asm` | VFS-Einstiegspunkte |
| `src/filesystem/fstest.asm` | Kernel-Selbsttest |
| `make_fat.py` | Reproduzierbare FAT-Testabbilder |
| `test_fat.py` | Unabhängige Host-Prüfung der Testabbilder |

Interne Registerkonvention, CF=1 bei Fehlern. `block_read`: EAX=LBA, EDI=Ziel (512 Bytes), GPR erhalten. `vfs_mount`: mountet das in `block_device` ausgewählte Volume (0=RAM, 1=ATA). `vfs_open`: ESI zeigt auf einen exakt 11 Byte langen, großgeschriebenen 8.3-Namen. `vfs_read`: EDI=Ziel, ECX=Kapazität, EAX=Dateigröße bei Erfolg; liest die ganze Datei, nicht sequenziell. `vfs_close` invalidiert die offene Datei. VFS-Routinen dürfen andere GPR verändern. Bei E/A-Fehler kann der Zielpuffer teilweise beschrieben sein.

```nasm
mov byte [block_device],0
call vfs_mount
jc error
mov esi,name83
call vfs_open
jc error
mov edi,buffer
mov ecx,700
call vfs_read
jc error
call vfs_close
; ...
name83 db 'HELLO   TXT'
```

FAT-Typ wird anhand der Anzahl der Datencluster bestimmt (<4085 FAT12, <65525 FAT16, sonst FAT32). FAT12-Einträge sind 12 Bit breit und können Sektorgrenzen überschreiten; FAT16-Einträge sind 16 Bit, FAT32 verwendet die unteren 28 Bit eines DWORD. FAT12/16 verwenden ein festes Root-Verzeichnis, FAT32 verfolgt dessen Clusterkette. BPB-Werte, Kapazität, Clustergrenzen und Kettenende werden geprüft. Die Root-Suche besitzt eine feste Obergrenze von 4095 Sektoren; Dateien sind auf 64 KiB begrenzt. Es gibt keine vollständige Dateisystem-Integritätsprüfung.

## Bauen und starten

```sh
python build.py --stage 8
python build_iso.py --stage 8
qemu-system-i386 -m 64 -vga std -cdrom dist/reactos-de-stage8.iso -boot d -debugcon stdio -no-reboot -no-shutdown
```

Unter MSYS2 MINGW32 ggf. `/ucrt64/bin/qemu-system-i386.exe` verwenden. Der relative xorriso-Pfadfix bleibt erhalten. Stage 1–7 bleiben als Buildziele verfügbar.

## Testvolumes und ATA

```sh
python make_fat.py
python test_fat.py
python test_boot.py --stage 8 dist/reactos-de-stage8.iso
python test_boot.py --stage 8 dist/reactos-de-stage8.iso --disk dist/fat12.img --fat-kind 12
python test_boot.py --stage 8 dist/reactos-de-stage8.iso --disk dist/fat16.img --fat-kind 16
python test_boot.py --stage 8 dist/reactos-de-stage8.iso --disk dist/fat32.img --fat-kind 32
```

Die Testvolumes sind unpartitionierte FAT-Abbilder (Superfloppy), mit einer 700-Byte-Datei `HELLO.TXT` in den nicht benachbarten Clustern 3 und 5. Der Kernel prüft alle Bytes, fehlende Datei, zu kleinen Puffer und Lesen nach Close. ATA wird beim Start auf dem primären Master lesend geprüft. Nur Testvolumes mit OEM-ID `REACTOSD` werden automatisch weiter getestet. Für Tests bitte ausschließlich die generierten Images in QEMU anschließen; keine realen Laufwerke. ATA nutzt keine IRQs, nur Polling mit Schleifenlimit. Für normale CD-Starts ohne ATA-Testdisk wird der ATA-Test übersprungen.

Erwartete Debug-Ausgabe (nicht gemessen):

```text
SCHED SELFTEST OK
RAM FAT12 OK
ATA FAT32 OK
FS SELFTEST OK
ReactOS DE Stage 8: PMM SELFTEST OK
```

Die ATA-Zeile hängt vom optionalen Testvolume ab. CI testet beide Videomodi, alle drei FAT-Typen und die vorhandenen GP/PF-Fehlerabbilder. Der bisherige Workflow und `#build_<nummer>` bleiben bestehen; das reguläre Stage-8-ISO wird nach erfolgreichen Tests veröffentlicht.

## Grenzen und nächste Schritte

Nur Lesezugriffe, keine Schreiboperationen, keine MBR/GPT-Partitionen, keine Unterverzeichnisse, LFN, Seek, Handles, parallelen Mounts, Dateisperren oder vollständige Fehlerdiagnostik. Kein eigenständiger Floppy-, ATAPI-, SATA/AHCI- oder USB-Treiber. Die RAM-Kopie ist kein Live-Zugriff auf das Bootmedium. FAT32 mit nicht gespiegelter aktiver FAT wird abgelehnt. Gemeinsame globale Puffer sind nicht reentrant; Aufrufe müssen serialisiert erfolgen. Keine Windows-XP-Treiberkompatibilität. NASM, xorriso und QEMU waren lokal nicht verfügbar; der Kernel-Build und Laufzeittests bleiben offen. Stage 9 soll den PE32-Loader vorbereiten.
