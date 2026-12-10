---
layout: default
title: Stage 4 - Hardware-Interrupts
---
# Stage 4 – Hardware-Interrupts

Basis: Stage 3. Bootsektor, PMM und ISO-Pfadkorrektur bleiben unverändert. Stage 1–3 bleiben als Buildziele erhalten.

![IRQ-Architektur](images/stage4-irq.svg)

## Module

| Datei | Aufgabe |
| --- | --- |
| `src/hal/pic8259.asm` | Initialisierung der beiden PICs, IRQ0 freigeben |
| `src/hal/pit8254.asm` | Kanal 0, Modus 2, Teiler 11932 |
| `src/kernel/ke/irq.asm` | 16 IRQ-Einsprungpunkte, Zähler, EOI, Spurious IRQ7/15 |
| `src/kernel/ke/timer.asm` | Tick-Zähler, `timer_now`, Starttest |

## Initialisierung

1. IDT mit Exception- und IRQ-Gates laden, INT3 testen.
2. PMM initialisieren und testen, weiterhin mit IF=0.
3. PIC auf 0x20–0x2F umstellen; beide PICs zunächst vollständig maskieren.
4. PIT Kanal 0 auf ca. 100 Hz programmieren (1193182 / 11932 Hz).
5. Master-Maske 0xFE, Slave-Maske 0xFF; STI und auf fünf echte IRQ0 warten.
6. Selbsttest meldet `IRQ0 SELFTEST OK`, danach wird die bisherige PMM-Erfolgsmeldung ausgegeben.
7. Idle-Schleife mit STI/HLT; im Textmodus laufender hexadezimaler Tick-Zähler. Grafikmodus bleibt grün.

IRQ0–7 liegen auf 0x20–0x27, IRQ8–15 auf 0x28–0x2F. Nur IRQ0 ist freigegeben. Der gemeinsame Handler sichert allgemeine Register, zählt IRQs, ruft für IRQ0 `timer_tick` auf, sendet EOI (Slave vor Master) und kehrt mit IRETD zurück. Bei Spurious IRQ7 kein EOI; bei Spurious IRQ15 nur Master-EOI.

`timer_now` liefert EAX als 32-Bit-Tick-Zähler (Überlauf nach ca. 497 Tagen). Kein Scheduler, kein APIC, keine Tastatur-IRQ-Verarbeitung und keine SMP-Unterstützung. PMM bleibt nur für nicht nebenläufige Nutzung vorgesehen. Der Starttest hat eine iterationsbasierte, keine kalibrierte Zeitgrenze. Ausnahme-Testabbilder lösen wie bisher einen #GP vor der IRQ-Initialisierung aus.

## Build und Test

```sh
python build.py --stage 4
python build_iso.py --stage 4
python test_boot.py --stage 4 dist/reactos-de-stage4.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

```sh
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 64 -vga std -cdrom dist/reactos-de-stage4.iso -boot d -no-reboot -no-shutdown -debugcon stdio
```

Erwartete Debug-Ausgabe (kein tatsächlicher Testnachweis):

```text
IDT SELFTEST OK
VIDEO=TEXT IRQ0 SELFTEST OK
ReactOS DE Stage 4: PMM SELFTEST OK
```

Grafikmodus entsprechend `VIDEO=GRAPHICS`. Der CI-Workflow baut Stage 1–4 und testet Stage 2–4, einschließlich separater #GP-Testabbilder für Stage 3 und 4. Release-Tags bleiben `#build_<nummer>`. NASM, xorriso und QEMU waren bei Erstellung nicht verfügbar; Kompilierung und Laufzeitprüfung stehen aus. Stage 5: Paging und virtueller Speicher.
