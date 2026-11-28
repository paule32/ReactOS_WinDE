---
layout: default
title: Stage 1
---

# ReactOS DE – Stage 1

**BIOS-Bootsektor, Bootloader, VGA/VESA und physische Speicherverwaltung**  
Stand: 28. November 2026 · Architektur: IA-32 · Sprache: NASM

## Inhaltsverzeichnis

1. [Projektziel](#1-projektziel)
2. [Architektur und technische Eckdaten](#2-architektur-und-technische-eckdaten)
3. [Projektstruktur](#3-projektstruktur)
4. [Boot-Sektor](#4-boot-sektor)
5. [Boot-Loader](#5-boot-loader)
6. [Speicheraufteilung](#6-speicheraufteilung)
7. [Memory Manager](#7-memory-manager)
8. [Kompilieren](#8-kompilieren)
9. [Starten mit QEMU](#9-starten-mit-qemu)
10. [Roadmap](#10-roadmap)
11. [Entwicklungsstand und Einschränkungen](#11-entwicklungsstand-und-einschränkungen)

## 1. Projektziel

ReactOS DE soll ein eigenständiges, ReactOS-artiges Betriebssystem werden, das sich langfristig an Windows NT 5.1 (Windows XP) orientiert und die Ausführung kompatibler Windows-XP-Treiber ermöglicht. Die erste Entwicklungsstufe verwendet ausschließlich NASM für den Betriebssystemcode, ohne DOS, Windows, GRUB oder UEFI. Python dient als Buildwerkzeug auf dem Host.

Als CPU-Basis dient der Intel 80386. Das ist eine Architekturentscheidung, keine Garantie für alle historischen Rechner: Das BIOS muss die benötigten Funktionen bereitstellen.

## 2. Architektur und technische Eckdaten

![Bootarchitektur](images/boot-architecture.svg)

| Eigenschaft | Implementierung |
|---|---|
| Assembler | NASM |
| CPU | Intel 80386 oder neuer |
| Architektur | IA-32 / x86 |
| Firmware | Legacy-BIOS |
| Bootmedium | 1,44-MB-Rohdiskettenabbild |
| Boot-Sektor | 512 Bytes |
| Zugriff | INT 13h, CHS |
| Textmodus | VGA 03h, 80 × 25 |
| Grafikmodus | VESA 114h, 800 × 600 × 16 Bit |
| Farben | 65.536 |
| Speichererkennung | INT 15h / E820h |
| Speicherverwaltung | Physische 4-KiB-Seiten |
| CPU-Modus | Real Mode → Protected Mode |

Die Grafikkarte wird im Real Mode konfiguriert. Danach werden E820-Speicherkarte und A20-Leitung vorbereitet und der Protected Mode aktiviert. BIOS-Aufrufe stehen dort nicht mehr unmittelbar zur Verfügung.

**Begriffe:** Projekt-Stage 1 umfasst sowohl den Bootsektor (Boot-Stufe 1) als auch den Loader (Boot-Stufe 2).

## 3. Projektstruktur

```text
reactos-de/
├── src/
│   ├── boot.asm
│   └── loader.asm
├── build.py
├── README.md
└── docs/
    ├── Stage-1-Readme.md
    └── images/
        ├── boot-architecture.svg
        ├── boot-menu.svg
        ├── graphics-mode.svg
        ├── memory-map.svg
        └── pmm-bitmap.svg
```

## 4. Boot-Sektor

`src/boot.asm` initialisiert Segmentregister und Stack, sichert die BIOS-Laufwerksnummer in `drive`, liest 16 Sektoren ab CHS 0/0/2 mit bis zu drei Versuchen und springt zum Loader. Bei einem Fehler erscheint `Boot read error`. Die Bootsignatur ist `0xAA55` (Bytes 55 AA).

```nasm
mov dl, [drive]
jmp 0x0000:0x8000
```

Das BIOS lädt den Boot-Sektor nach `0000:7C00h`. Der Loader liegt ab `0000:8000h`. Die 16 Sektoren passen auf die erste Spur einer 1,44-MB-Diskette.

## 5. Boot-Loader

![Startmenü – schematische Vorschau](images/boot-menu.svg)

### Textmodus

Taste `1` aktiviert den VGA-Textmodus:

```nasm
mov ax, 0x0003
int 0x10
```

Der Bildschirmspeicher beginnt bei `0x000B8000`. Die 2.000 Zeichenpositionen bestehen jeweils aus ASCII-Zeichen und Farbattribut (je ein Byte). Nach erfolgreicher Initialisierung erscheint:

```text
ReactOS DE: physical memory manager ready.
```

### Grafikmodus

Taste `2` prüft den VESA-Modus 114h mit INT 10h / AX=4F01h: Modusattribute, Auflösung, 16 Bit pro Pixel, Direct Color, Framebuffer-Adresse und Mindest-Zeilenlänge. Danach:

```nasm
mov ax, 0x4F02
mov bx, 0x4114
int 0x10
cmp ax, 0x004F
jne fallback
```

Bit 14 (`0x4000`) fordert den Linear Framebuffer an. Bei fehlender Unterstützung erfolgt ein Rückfall in den Textmodus mit `VESA unavailable; text fallback.`

![Grafikmodus – schematische Vorschau](images/graphics-mode.svg)

RGB565 besitzt 5 Rot-, 6 Grün- und 5 Blau-Bits. Der sichtbare Speicher benötigt mindestens `800 × 600 × 2 = 960.000 Bytes`. Der Code berücksichtigt den gemeldeten Pitch und füllt den Bildschirm mit `0x07E0` nach erfolgreichem PMM-Selbsttest. RGB565 wird dabei angenommen, aber die Farbmasken werden noch nicht explizit geprüft. Eine grafische Benutzeroberfläche ist noch nicht implementiert.

### A20 und Protected Mode

Die A20-Leitung wird über Port 92h und ersatzweise BIOS INT 15h / AX=2401h aktiviert und durch einen Alias-Test geprüft. Eine GDT mit flachen Code- und Datensegmenten wird geladen, CR0.PE gesetzt und per Far Jump in 32-Bit-Code gewechselt. Interrupts bleiben deaktiviert.

## 6. Speicheraufteilung

![Physische Speicherkarte – nicht maßstabsgetreu](images/memory-map.svg)

| Adresse | Verwendung |
|---|---|
| `0x00000000` | Interrupt Vector Table |
| `0x00000400` | BIOS Data Area |
| `0x00005000` | E820-Karte, maximal 128 × 24 Bytes |
| `0x00007C00` | Boot-Sektor; Stack wächst ab hier abwärts |
| `0x00008000` | Boot-Loader, 8 KiB |
| `0x000A0000` | VGA-Grafikspeicher |
| `0x000B8000` | VGA-Textspeicher |
| `0x00100000` | PMM-Bitmap, 8 KiB |
| `0x00200000` | Beginn potenziell allokierbaren Speichers |
| `0x10000000` | Exklusive Verwaltungsobergrenze |

Der Bereich unter 2 MiB bleibt grundsätzlich reserviert. Der Loader prüft, ob die Bitmap vollständig in nutzbarem RAM liegt und keine reservierten E820-Bereiche überlappt.

## 7. Memory Manager

Der Physical Memory Manager (PMM) verwaltet physische Seiten zu 4.096 Bytes mittels Bitmap. Zunächst sind alle Seiten belegt. Ein erster Durchlauf gibt vollständige nutzbare E820-Seiten frei; ein zweiter reserviert wieder Seiten, die nicht nutzbare Bereiche überlappen.

![Bitmap-Beispiel](images/pmm-bitmap.svg)

| RAM (MiB) | Seiten | Bitmap (KiB) |
|---:|---:|---:|
| 16 | 4.096 | 0,5 |
| 32 | 8.192 | 1 |
| 64 | 16.384 | 2 |
| 128 | 32.768 | 4 |
| 256 | 65.536 | 8 |
| 512 | 131.072 | 16 |
| 1.024 | 262.144 | 32 |
| 4.096 | 1.048.576 | 128 |

Die Tabelle ist theoretisch. Stage 1 verwendet immer eine 8-KiB-Bitmap für maximal 256 MiB; nicht vorhandener oder reservierter RAM bleibt belegt.

| Routine | Aufgabe |
|---|---|
| `map_pass` | E820-Bereiche auswerten |
| `alloc_page` | Freie 4-KiB-Seite reservieren, Adresse in EAX |
| `free_page` | Zuvor reservierte Seite freigeben, Adresse in EAX |
| `a20_test` | A20-Adressleitung überprüfen |

```nasm
call alloc_page
jc memory_error
mov edi, eax
; Seite verwenden ...
mov eax, edi
call free_page
jc memory_error
```

Carry Flag signalisiert Fehler. `free_page` darf nur einmal pro erfolgreich allokierter Seite aufgerufen werden. Der Loader führt selbst einen Allokations-/Freigabeversuch durch. Eine separate Belegungsprüfung gegen dauerhaft reservierte Seiten, Mehrprozessor-Synchronisation, Paging und ein Programm-Heap fehlen noch.

## 8. Kompilieren

Unter Windows mit MSYS2 (UCRT64):

```bash
pacman -S mingw-w64-ucrt-x86_64-nasm
pacman -S mingw-w64-ucrt-x86_64-qemu
python build.py --stage 1
```

Alternativ manuell assemblieren:

```bash
nasm -f bin src/boot.asm -o boot.bin
nasm -f bin src/stage1/loader.asm -o loader.bin
```

`build.py` prüft die Größen und die Bootsignatur und erstellt das Rohabbild. Erwartete Dateien:

| Datei | Größe (Bytes) |
|---|---:|
| boot.bin | 512 |
| loader.bin | 8.192 |
| reactos-de-stage1.img | 1.474.560 |

| Sektor (nullbasiert) | Inhalt |
|---|---|
| 0 | Boot-Sektor |
| 1–16 | Boot-Loader |
| 17–2879 | Nullgefüllter Bereich |

Das Abbild enthält noch kein FAT-Dateisystem und keine Partitionstabelle.

## 9. Starten mit QEMU

```bash
qemu-system-i386 -machine pc -cpu pentium -m 64 -vga std -drive file=reactos-de-stage1.img,format=raw,if=floppy -boot a
```

Test mit 16 MiB:

```bash
qemu-system-i386 -m 16 -drive file=reactos-de-stage1.img,format=raw,if=floppy -boot a
```

Erwartete Tests: Startmenü, Textmeldung nach Taste 1, grüner Bildschirm nach Taste 2, Rückfall bei fehlendem VESA-Modus. Diese Erwartungen sind keine bestätigten Laufzeitergebnisse.

## 10. Roadmap

| Stage | Implementierung |
|---|---|
| 1 | BIOS-Bootloader, VGA, VESA, PMM |
| 2 | Separater Kernel und Boot-Information-Block |
| 3 | IDT und CPU-Exception-Handler |
| 4 | PIC 8259, PIT 8253/8254 |
| 5 | Virtueller Speichermanager und Paging |
| 6 | Kernel-Heap: kmalloc / kfree |
| 7 | Multitasking und Thread-Scheduler |
| 8 | FAT12, FAT16 und FAT32 |
| 9 | PE32-EXE-, DLL- und SYS-Loader |
| 10 | Hardware Abstraction Layer (HAL) |
| 11 | NT Object Manager |
| 12 | NT I/O Manager und IRP-Verarbeitung |
| 13 | ntoskrnl.exe-Exports |
| 14 | Windows Driver Model (WDM) |
| 15 | Plug & Play und Power Management |
| 16 | Win32-Subsystem |

Zielstruktur (geplant):

```text
ReactOS-DE/
├── src/
│   ├── boot/
│   ├── loader/
│   ├── kernel/
│   │   ├── ke/
│   │   ├── mm/
│   │   ├── io/
│   │   ├── ob/
│   │   ├── ps/
│   │   └── ex/
│   ├── hal/
│   ├── drivers/
│   ├── filesystem/
│   ├── include/
│   ├── sdk/
│   └── win32/
└── build.py
```

XP-Treiberkompatibilität erfordert neben PE32 insbesondere passende Kernel-ABI, NT-Exports, IRQL, Synchronisation, I/O-Manager, HAL und WDM. Sie ist noch nicht gegeben.

## 11. Entwicklungsstand und Einschränkungen

| Komponente | Status |
|---|---|
| BIOS-Boot-Sektor | Quellcode erstellt |
| Boot-Loader | Quellcode erstellt |
| Startmenü / VGA / VESA | Im Quellcode implementiert |
| A20 / GDT / Protected Mode | Im Quellcode implementiert |
| E820 / PMM | Im Quellcode implementiert |
| NASM-Buildtest | Ausstehend |
| QEMU-Laufzeittest | Ausstehend |
| Virtuelle Speicherverwaltung | Geplant |
| Windows-XP-Treiber | Geplant |

Vorläufige Architekturentscheidungen: 80386 als CPU-Basis, Rohdiskettenabbild und maximal 256 MiB verwalteter Speicher. BIOS ohne E820 werden nicht unterstützt. Eine alternative A20-Aktivierung über den Tastaturcontroller, abgesicherte Speicherfreigabe und eigene Exception-Handler fehlen. Bei einem PMM-Fehler im Grafikmodus hält der Loader ohne sichtbare Fehlermeldung an. VESA-Farbmasken und der gegebenenfalls abweichende VBE-3-Linear-Pitch sind noch nicht gesondert berücksichtigt.

**Nächster Meilenstein:** PMM aus `src/loader.asm` in `src/kernel/mm/pmm.asm` auslagern und einen eigenständigen Kernel mit definierter Boot-Informationsstruktur etablieren.

Alle Abbildungen sind neu erstellte schematische SVG-Diagramme, keine Emulator-Screenshots. Die Assembler- und Build-Dateien wurden für diese Dokumentationsfassung nicht verändert; es wurden keine neuen Build- oder Laufzeittests durchgeführt.
