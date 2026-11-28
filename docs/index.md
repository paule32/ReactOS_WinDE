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

Weitere Stages werden hier ergänzt, sobald sie implementiert sind.

[ISO-Downloads und Releases]({{ site.github.repository_url }}/releases)
