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
| 12 | I/O Manager und IRPs | [Stage 12 öffnen](Stage-12-Readme.html) |
| 13 | NT Kernel API und Import-Registry | [Stage 13 öffnen](Stage-13-Readme.html) |
| 14 | SYS-Testtreiber und mehrere Imports | [Stage 14 öffnen](Stage-14-Readme.html) |
| 15 | Plug & Play und logische Power-Zustaende | [Stage 15 öffnen](Stage-15-Readme.html) |
| 16 | Ring 3, Systemaufrufe und Win32-Vorstufe | [Stage 16 öffnen](Stage-16-Readme.html) |
| 17 | Build-Stabilisierung und Regressionstests | [Stage 17 öffnen](Stage-17-Readme.html) |
| 18 | Prozessadressraeume und User-Threads | [Stage 18 öffnen](Stage-18-Readme.html) |
| 19 | SSDT und NTDLL-Stubs | [Stage 19 öffnen](Stage-19-Readme.html) |
| 20 | KERNEL32.DLL und NTDLL.DLL | [Stage 20 öffnen](Stage-20-Readme.html) |
| 21 | Registry und Konfigurationsverwaltung | [Stage 21 öffnen](Stage-21-Readme.html) |
| 22 | Erweiterte Kernel-ABI und WDM-Brücke | [Stage 22 öffnen](Stage-22-Readme.html) |
| 23 | RAM FAT12 Schreibzugriff | [Stage 23 öffnen](Stage-23-Readme.html) |
| 24 | PS/2 Tastatur und Maus | [Stage 24 öffnen](Stage-24-Readme.html) |

Weitere Stages werden hier ergänzt, sobald sie implementiert sind.

[ISO-Downloads und Releases]({{ site.github.repository_url }}/releases)

| 25 | VESA-Grafik und GDI-Grundlagen | [Stage 25 öffnen](Stage-25-Readme.html) |
| 26 | Window Manager | [Stage 26 öffnen](Stage-26-Readme.html) |
| 27 | Dialoge und Controls | [Stage 27 öffnen](Stage-27-Readme.html) |
| 28 | Desktop und Taskleiste | [Stage 28 öffnen](Stage-28-Readme.html) |

[Stage 28 Fix 1 - Windows-95-Stil und Compositor](Stage-28-Fix1-Readme.html)

[Stage 28 Fix 2 - Cursor-Compositing und Startmenue](Stage-28-Fix2-Readme.html)

[Stage 28 Fix 3 - Fenstergrenzen, Cursor, Hover und Host-Fontvorschau](Stage-28-Fix3-Readme.html)

[Stage 28 Fix 4 – native Kernel-Integration (Gasttest offen)](Stage-28-Fix4-Kernel-Readme.html)

- [Stage 28 Fix 5](Stage-28-Fix5-Readme.md)

- [Stage 28 Fix 6 – Font Viewer startup](Stage-28-Fix6-Readme.md)

- [Stage 28 Fix 7 - Font Viewer diagnostics](Stage-28-Fix7-Readme.md)

- [Stage 28 Fix 8 - Font switching and preview performance](Stage-28-Fix8-Readme.md)

[Stage 29 - Explorer](Stage-29-Readme.html)

[Stage 30 - Netzwerk und IPv4](Stage-30-Readme.html)

[Stage 30 Fix 1 - Fensterrahmen und dynamische Geometrie](Stage-30-Fix1-Readme.html)

[Stage 30 Fix 2 - Kernelbudget und Bootlayout](Stage-30-Fix2-Readme.html)

[Stage 30 Fix 3 - Resize-Cursor an Fensterraendern](Stage-30-Fix3-Readme.html)

[Stage 30 Fix 4 - Laengere Resize-Cursor](Stage-30-Fix4-Readme.html)

[Stage 30 Fix 5 - USB-HID und Eingabeaufforderung](Stage-30-Fix5-Readme.html)

[Stage 30 Fix 6 - Netzwerkkommandos, Clipboard und Eingabehistorie](Stage-30-Fix6-Readme.html)

[Stage 30 Fix 7 - Move-Cache und PING.EXE](Stage-30-Fix7-Readme.html)

[Stage 30 Fix 8 - Verdeckter Grafikstart und erster Desktop-Frame](Stage-30-Fix8-Readme.html)

[Stage 30 Fix 9 - Bootloader-Menue](Stage-30-Fix9-Readme.html)

[Stage 30 Fix 10 - Bootmenue-Buildkorrektur](Stage-30-Fix10-Readme.html)

### Stage 30 Fix 11

[Originales Boot2-Menue als verbindliche Grundlage](Stage-30-Fix11-Readme.html).

### Stage 30 Fix 12

[Nativer PNG-Reader und Amiga-Startbild](Stage-30-Fix12-Readme.html).

### Stage 30 Fix 13

[Amiga Workbench und Windows-Menüleisten](Stage-30-Fix13-Readme.html).

### Stage 30 Fix 14

[Referenznahe Amiga-Workbench](Stage-30-Fix14-Readme.html).

### Stage 30 Fix 15

[C64-Zeichen-ROM, interaktive Amiga-Workbench und native USB-Boot-Maus](Stage-30-Fix15-Readme.html).

### Stage 30 Fix 16

[Kernel-Relokation und 192 KiB Ladebudget](Stage-30-Fix16-Readme.html).

### Stage 30 Fix 17

[Protected Mode fuer C64 und Amiga Workbench](Stage-30-Fix17-Readme.html).

### Stage 30 Fix 18

[Registry-Speicherung und ATA-Wiederanlauf](Stage-30-Fix18-Readme.html).

### Stage 30 Fix 19

[Arial-Systemfont und deutsche Konsolenzeichen](Stage-30-Fix19-Readme.html).

### Stage 30 Fix 20

[Interaktive dBASE-Textumgebung](Stage-30-Fix20-Readme.html).

### Stage 30 Fix 21

[FAT32-Spiegelprüfung und sichere Offline-Reparatur](Stage-30-Fix21-Readme.html).

### Stage 30 Fix 22

[dBASE-Editor: Scrollbars, grauer Mauszeiger und Fensterschatten](Stage-30-Fix22-Readme.html).

### Stage 30 Fix 23

[dBASE-Editor: 32 Fenster, Kontextmenü, Mausrad und Message-Dialoge](Stage-30-Fix23-Readme.html).

### Stage 30 Fix 24

[GNU-MO-Hilfe, Topic-/Anker-Navigation und Button-Capture](Stage-30-Fix24-Readme.html).

### Stage 30 Fix 24a

[Feinjustierung der Button-Schatten](Stage-30-Fix24a-Readme.html).

### Stage 30 Fix 25

[dBASE DOS-Konsole und FAT32-Formatierung](Stage-30-Fix25-Readme.html).

### Stage 30 Fix 26

[FORMAT C: ATA-PIO-Timing und Fehlerdiagnose](Stage-30-Fix26-Readme.html).

### Stage 30 Fix 27

[DIR-Dateiinformationen, Speicherplatz und aktuelles Verzeichnis](Stage-30-Fix27-Readme.html).

### Stage 30 Fix 28

[Fortlaufender DOS-Prompt, ESC, CLS und 32-zeilige Historie](Stage-30-Fix28-Readme.html).
