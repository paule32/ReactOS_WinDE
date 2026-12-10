---
layout: default
title: Stage 3 - Interrupt Descriptor Table
---
# Stage 3 – IDT und CPU-Ausnahmen

Basis: Stage 2 mit MSYS2-ISO-Pfadkorrektur. Stage 1 und 2 bleiben baubar. Der PMM bleibt unverändert.

![IDT-Ablauf](images/stage3-idt.svg)

## Architektur

`src/kernel/ke/idt.asm` enthält 256 32-Bit-Interrupt-Gates (2048 Bytes), im Kernelabbild reserviert. Selektor 0x08, Gate-Attribut 0x8E (present, DPL 0, Interrupt-Gate). `lidt` installiert den sechs Byte langen IDTR mit Limit 2047. Die IDT wird nach Prüfung von BootInfo und vor PMM-Initialisierung installiert. Alle externen maskierbaren Interrupts bleiben gesperrt (IF=0). Vektoren 32–255 landen in einem gemeinsamen fatalen Handler mit Kennung 255; IRQ-Verarbeitung folgt in Stage 4.

Die Stubs normalisieren den Stack mit Vektor und Fehlercode. Bei Ausnahmen ohne CPU-Fehlercode wird eine Null ergänzt. `pushad` sichert die Register. Die CPU liefert EIP, CS und EFLAGS (Ring 0). Ein gezielter INT3-Selbsttest kehrt mit `iretd` zurück; alle anderen Ausnahmen halten das System an. Software-INT auf Vektoren mit CPU-Fehlercode ist nicht unterstützt. Moderne reservierte Vektoren werden nur nach den dokumentierten Fehlercode-Konventionen behandelt; es gibt noch keinen User Mode oder TSS.

| Vektor | Ausnahme | CPU-Fehlercode |
|---|---|---|
| 0 | Division Error | Nein |
| 3 | Breakpoint | Nein |
| 6 | Invalid Opcode | Nein |
| 8 | Double Fault | Ja |
| 10–14 | TSS, Segment, Stack, GP, Page Fault | Ja |
| 17 | Alignment Check | Ja |

## STOP-Anzeige

VGA: blauer Bildschirm mit Vektor, Fehlercode, EIP und CR2 (CR2 nur bei Page Fault relevant). VESA: blaue Fläche; vollständige Diagnose über QEMU-Port E9. Noch keine Schrift im Grafikmodus. Kein Windows-kompatibler Bugcheck, kein separater Double-Fault-Stack; bei beschädigtem Stack bleibt Triple Fault möglich.

## Build und Test

```sh
python build.py --stage 3
python build_iso.py --stage 3
python test_boot.py --stage 3 dist/reactos-de-stage3.iso
```

Erwartet: `IDT SELFTEST OK` und `PMM SELFTEST OK` in beiden Videomodi.

Separates Testabbild mit absichtlich ausgelöstem #GP durch Laden des ungültigen Segmentselektors 0x18:

```sh
python build.py --stage 3 --test-fault
python build_iso.py --stage 3 --test-fault
python test_boot.py --stage 3 --expect-fault dist/reactos-de-stage3-fault.iso
```

Erwartet: `STOP: VECTOR=0x0000000D ERROR=0x00000018`, EIP und CR2. Das Fehlerabbild wird nicht veröffentlicht. Der Release-Workflow behält Dateinamen und Build-Tag-Schema bei und veröffentlicht Stage 1–3 erst nach erfolgreichen Tests.

Unter MSYS2 MINGW32 ggf. `--qemu /ucrt64/bin/qemu-system-i386.exe` ergänzen. Der relative xorriso-Pfadfix bleibt erhalten.

## Status

Quellcode implementiert; NASM-/ISO-/QEMU-Tests in der Erstellungsumgebung nicht durchgeführt (Werkzeuge fehlen). Stage 4: PIC, PIT, IRQ-Handler und kontrolliertes Aktivieren von IF.
