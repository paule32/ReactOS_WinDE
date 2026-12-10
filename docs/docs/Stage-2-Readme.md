---
layout: default
title: Stage 2 - Kernel und Physical Memory Manager
---
# Stage 2 – Kernel und Physical Memory Manager

Stage 1 bleibt als eigener Build erhalten. Der unveränderte BIOS-Bootsektor lädt den Loader; dieser liest den Kernel sektorweise per CHS, initialisiert VGA/VESA, E820, A20 und GDT und übergibt die Kontrolle im Protected Mode.

![Stage 2 Architektur](images/stage2-architecture.svg)

## Speicherlayout

| Physische Adresse | Zweck |
|---|---|
| 0x4000 | BootInfo (40 Bytes) |
| 0x5000 | E820, maximal 128 Einträge zu 24 Bytes |
| 0x7C00 | Bootsektor, Stack wächst abwärts |
| 0x8000 | Loader (8 KiB) |
| 0x10000 | Kernel (8 KiB) |
| 0x12000 | PMM Belegungsbitmap (8 KiB) |
| 0x14000 | PMM Eigentümerbitmap (8 KiB) |
| 0x200000–0x10000000 (exklusiv) | Potenziell allokierbare Seiten |

Die Bitmaps werden nur nach Prüfung des E820-Bereichs initialisiert. Der Loader und Kernel nutzen weiterhin konventionellen Speicher. Kein Paging, keine IDT, kein Multitasking.

## BootInfo ABI v1

ESI zeigt beim Kernelstart auf die Struktur; alle Felder sind little-endian DWORDs. Magic 0x32454452, Größe 40. Flache GDT, Interrupts deaktiviert, A20 aktiviert.

| Offset | Feld |
|---:|---|
| 0 | Magic |
| 4 | Größe |
| 8 | E820 Anzahl |
| 12 | E820 Adresse |
| 16 | Video (0 Text, 1 RGB565) |
| 20 | Framebuffer |
| 24 | Pitch in Bytes |
| 28 | Breite (Zeichen/Pixel) |
| 32 | Höhe (Zeichen/Pixel) |
| 36 | BIOS-Laufwerk |

## PMM API

`pmm_init`: CF=1 bei Fehler. `alloc_page`: EAX=physische 4-KiB-Adresse, CF=1 bei Erschöpfung. `free_page`: EAX=Adresse, CF=1 bei ungültiger, reservierter oder bereits freigegebener Seite. Aufruf nur im Kernel ohne konkurrierende Zugriffe. Initialisierung gibt vollständige nutzbare E820-Seiten frei und reserviert danach alle überlappenden nicht nutzbaren Seiten, die ersten 2 MiB und den Framebuffer. `pmm_total` und `pmm_free` zählen verwaltete nutzbare bzw. aktuell freie Seiten. Keine Nullinitialisierung bei Allokation.

![PMM Bitmap](images/pmm-bitmap.svg)

Der Kernel prüft zwei unterschiedliche Allokationen, Schreib-/Lesezugriff, Freigabe, doppelte Freigabe, Freigabe einer Kerneladresse, Wiederverwendung und Wiederherstellung des Seitenzählers. Textmodus zeigt Erfolg und freie Seiten in Hex; Grafikmodus zeigt Grün bei Erfolg und Rot bei Fehler. Debug-Port E9 meldet Video-Modus und Testergebnis.

## Build und Test

```sh
python build.py
python build_iso.py
python test_boot.py dist/reactos-de-stage2.iso
qemu-system-i386 -m 64 -vga std -cdrom dist/reactos-de-stage2.iso -boot d -no-reboot -no-shutdown
```

MSYS2 MINGW32: alternativ `/ucrt64/bin/qemu-system-i386.exe` verwenden; für den Test `--qemu /ucrt64/bin/qemu-system-i386.exe` angeben. NASM und xorriso müssen im PATH liegen.

Stage 1: `python build.py --stage 1` und `python build_iso.py --stage 1`. ISO-Layout: LBA 0 Boot, 1–16 Loader, 17–32 Kernel (nur Stage 2). GitHub CI erstellt beide ISOs und prüft Stage 2 in QEMU vor Veröffentlichung unter `#build_N`. Der bestehende Workflow-Dateiname bleibt zur Kontinuität erhalten.

## Grenzen und nächste Schritte

80386+, Legacy-BIOS, E820 erforderlich; 256 MiB Verwaltungsobergrenze, 1,44-MiB-Diskettenemulation, RGB565-LFB erforderlich für Grafik. Keine Windows-Treiberkompatibilität bisher. Stage 3: IDT und CPU-Exceptions. Lokale NASM-, ISO- und QEMU-Tests bei Erstellung nicht möglich (Werkzeuge fehlen); CI-Test ist vorbereitet, nicht ausgeführt.
