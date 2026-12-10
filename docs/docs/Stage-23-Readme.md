---
layout: default
title: Stage 23 - RAM FAT12 write access
---
# Stage 23 – Kontrollierter FAT12-Schreibzugriff

Basis: Stage 22. Alle bisherigen Buildziele bleiben erhalten. Stage 23 ist Standard.

![FAT12 write path](images/stage23-fatwrite.svg)

Der erste Schreibpfad ist auf das eigene 64-Sektoren-RAM-Volume mit 512 Byte je Sektor, einem Sektor je Cluster, zwei einsektorigen FATs und 16 Root-Einträgen beschränkt. Keine Schreibzugriffe auf ATA oder reale Datenträger. Nur vertrauenswürdige Kernelpuffer. Keine parallelen Operationen oder offenen Dateien während einer Mutation.

| Routine | ABI | Verhalten |
|---|---|---|
| block_write | EAX LBA, ESI Quelle (512 Byte) | RAM-Sektor 1..63 schreiben; LBA 0 und ATA abweisen |
| vfs_write / fat_create | ESI 11-Byte-Name, EDI Quelle, ECX Länge | WRITE.TXT neu anlegen, 1..512 Byte, kein Überschreiben |
| vfs_delete / fat_delete | ESI 11-Byte-Name | WRITE.TXT entfernen, einzelnen Cluster freigeben |

Alle öffentlichen Schreibfunktionen erhalten GPRs; CF meldet Fehler. FAT12-Einträge werden unter IRQ-Sperre mit Erhaltung des Nachbarnibbles in beiden Kopien geändert. Der Writer nutzt direkten RAM-Zugriff; block_write ist eine separate Vorbereitung für spätere Blockgeräteintegration. Vor einer Mutation werden Geometrie und Gleichheit der FAT-Kopien geprüft. Keine allgemeine Konsistenzprüfung fremder FAT-Volumes.

Der Gasttest erzeugt WRITE.TXT, prüft doppelte Anlage, liest den Inhalt mit vfs_read, löscht die Datei, prüft fehlgeschlagenes erneutes Löschen und Öffnen, legt sie erneut an und löscht sie. Anschließend wird der bisherige Dateisystemtest wiederholt. Erwarteter Marker: `FAT WRITE SELFTEST OK`. Die Testdatei bleibt nicht erhalten.

```sh
python build.py --stage 23
python build_iso.py --stage 23
python regression.py --stages 23 --qemu /ucrt64/bin/qemu-system-i386.exe
```

Offen: beliebige Dateinamen, mehrclusterige Dateien, Überschreiben, FAT16/32-Schreiben, ATA-Schreiben, Persistenz der Registry, Wiederherstellung nach Stromausfall. Keine allgemeine FAT-Schreibimplementierung. NASM/QEMU/xorriso waren nicht verfügbar; Gasttest unbestätigt. Der gemeldete NASM-Fehler TIMES value -404 is negative zeigt, dass das 32-KiB-Budget überschritten wurde. 17 vorhandene Python-Hosttests bestanden.

## Fix 1: Kernelabbild auf 40 KiB erweitert

Stage 23 verwendet 80 Kernelsektoren (LBA 17–96), FAT12 LBA 97–160. Der Kernel liegt bei 0x10000–0x19FFF, die PMM-Bitmaps bei 0x1A000–0x1BFFF und 0x1C000–0x1DFFF. FAT12 bleibt physisch bei 0x20000. Stage 1–22 behalten ihre bisherigen Layouts. Build und Extraktion wurden synchron angepasst. NASM- und Gastprüfung stehen noch aus.
