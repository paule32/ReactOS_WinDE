---
layout: default
title: ReactOS DE – Dokumentation
---

# ReactOS DE

Ein experimentelles BIOS-basiertes IA-32-Betriebssystem in NASM mit langfristigem Ziel der Windows-XP-Treiberkompatibilität.

![Bootarchitektur](images/boot-architecture.svg)

## Entwicklungsstufen

| Stage | Inhalt | Dokumentation |
| --- | --- | --- |
| 1 | BIOS-Bootsektor, Bootloader, VGA/VESA, physischer Speichermanager | [Stage 1 öffnen](Stage-1-Readme.html) |
| 2 | Separater Kernel, BootInfo, abgesicherter PMM | [Stage 2 öffnen](Stage-2-Readme.html) |
| 3 | IDT, CPU-Ausnahmen und STOP-Anzeige | [Stage 3 öffnen](Stage-3-Readme.html) |
| 4 | PIC, PIT, IRQ0 und Systemtimer | [Stage 4 öffnen](Stage-4-Readme.html) |
| 5 | Paging, VMM und Page Fault | [Stage 5 öffnen](Stage-5-Readme.html) |
| 6 | Kernel-Heap und Speicherpools | [Stage 6 öffnen](Stage-6-Readme.html) |
| 7 | Praeemptives Multitasking | [Stage 7 öffnen](Stage-7-Readme.html) |
| 8 | Blockgeraete, ATA und FAT12/16/32 | [Stage 8 öffnen](Stage-8-Readme.html) |
| 9 | PE32-Loader, Relokationen, Imports und Exports | [Stage 9 öffnen](Stage-9-Readme.html) |
| 10 | Hardware Abstraction Layer, PCI, RTC und Port-I/O | [Stage 10 öffnen](Stage-10-Readme.html) |

| 11 | Object Manager, Handles und Namensraum | [Stage 11 öffnen](Stage-11-Readme.html) |

Weitere Stages werden hier ergänzt, sobald sie implementiert sind.

[ISO-Downloads und Releases]({{ site.github.repository_url }}/releases)
