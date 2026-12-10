# Stage 115: ATA/FAT32-Diagnose

Basis: ReactOS_WinDE_stage114.zip. Keine automatische Formatierung oder Reparatur.

## Gasttest

Mit dem bestehenden Stage-30-Bootlayout gemeinsam Kernel, Module und Programme neu bauen:

```
python build.py --stage 30 --native
python build_iso.py --stage 30 --output dist/reactos-de-stage115.iso
```

Das bisherige Diskimage unveraendert als IDE Primary Slave (index=1) anschliessen. Vor Schreibzugriffen eine Sicherung bei beendetem QEMU erstellen. In der DOS-Konsole zuerst `diskinfo c:`, `diskinfo /dma`, `mount c:`, `dir`, `chkdsk c:` ausfuehren. Nach DNS/Ping wiederholen, zuerst mit einer NIC, dann mit zwei. Kein FORMAT und kein CHKDSK /F.

DISKINFO und CHKDSK sind auch als PE32-Programme vorhanden. Die eingebauten Kommandos funktionieren ohne C:-Mount. Mount prueft ATA, Bootsektor, Kapazitaet, Geometrie, beide FAT-Kopien und Root-Cluster; bei bestimmten ATA-Lesefehlern wird einmal wiederholt. Ein fehlgeschlagener Mount uebernimmt keine alte Geometrie. Unsichere Schreibzustaende und ausstehende FORMAT-Bestaetigungen bleiben geschuetzt. Die Diagnose arbeitet mit einem temporaeren lesenden Kandidaten. CHKDSK prueft FAT-Eintraege, freie Cluster, Root-Verzeichniskette und deren Lesbarkeit; keine vollstaendige Dateiketten-/Crosslink-/Orphan-Pruefung.

DMA-Auditflags (Bitmaske): 1 ungueltiger/fehlender Datensatz, 2 Adressbereich, 4 PMM-Belegung, 8 NIC-Ueberlappung, 16 Paging-/Arena-/Prozessmapping-Ueberlappung, 32 AHCI-Ueberlappung, 64 ungueltiges Mapping. Audit ist keine vollstaendige Pruefung aller DMA-Geraete und kein Nachweis gegen Speicherbeschaedigung.

ATA-Diagnose: command/status/error/reason dezimal. Reason 1 fehlender/ungueltiger Status, 2 Device Fault, 3 ERR, 4 Timeout, 5 ungueltige Kapazitaet/Anforderung. Phase 0 Abschluss, 1 Datenbereit, 2 Auswahl.

Offline bei beendetem QEMU: `python tools/diskinfo115.py dbase-dos.img` prueft das Raw-Image lesend. Bei Bedarf Sicherung separat anlegen. Keine Reparatur ohne Diagnose.

Die konkrete Ursache des gemeldeten Gastfehlers ist offen. NASM, QEMU, xorriso fehlen in der Buildumgebung. Kein vollstaendiger ISO-/Gasttest. Legacy-Recovery-Konsole behaelt teilweise bisherige Meldungen.
