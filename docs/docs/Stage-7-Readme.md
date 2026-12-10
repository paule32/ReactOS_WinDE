---
layout: default
title: Stage 7 - Praeemptives Multitasking
---
# Stage 7 – Präemptives Multitasking

Basis: Stage 6. Alle bisherigen Buildziele bleiben erhalten. Stage 7 verwendet den bestehenden 100-Hz-PIT, PIC, IDT, PMM, VMM und Kernel-Heap.

![Scheduler und Kontextwechsel](images/stage7-scheduler.svg)

## Architektur

Ein Prozessor, Ring 0, ein gemeinsames Page Directory. Acht statische Thread-Slots (einschließlich Boot/Idle-Thread), je 4 KiB Heap-Stack für bis zu sieben zusätzliche Threads. Round Robin mit einem Tick pro Zeitscheibe (ca. 10 ms). Der Idle-Thread nimmt ebenfalls an der Rotation teil. Keine FPU/SSE-Kontextverwaltung, keine separaten Prozesse, kein User Mode.

## Module

- `src/kernel/ke/scheduler.asm`: Thread-Tabelle, Auswahl und Kontextwechsel.
- `src/kernel/ke/thread.asm`: Erzeugung, Sleep, Yield, Exit und Stack-Reaping.
- `src/kernel/ke/schedtest.asm`: zwei Worker und Selbsttest.
- `src/kernel/ke/irq.asm`: IRQ0 bestätigt den PIC vor dem Wechsel des Stacks.

## Kontext

| Offset | Inhalt |
|---:|---|
| 0–28 | EDI, ESI, EBP, PUSHAD-ESP, EBX, EDX, ECX, EAX |
| 32 | IRQ-Nummer |
| 36 | EIP |
| 40 | CS |
| 44 | EFLAGS |
| 48 | Rückkehradresse (nur beim künstlichen Startframe) |

Der IRQ-Handler speichert den aktuellen ESP, wählt den nächsten lauffähigen Thread und lädt dessen ESP. POPAD, Stackbereinigung und IRETD stellen dessen Kontext wieder her. Alle Threads nutzen dieselben Segmentregister und CR3. Der synthetische Startframe aktiviert IF und führt bei RET zu thread_exit.

## Schnittstellen

| Routine | Vertrag |
|---|---|
| scheduler_init | Einmalig mit IF=0, vor Thread-Erzeugung |
| thread_create | EAX=Einstiegspunkt ohne Parameter; EAX=Slot 1–7, CF bei Fehler |
| thread_sleep | EAX=1 bis 0x7fffffff Ticks; nur Worker-Kontext mit IF=1; CF bei ungültigem Argument |
| thread_yield | HLT bis zum nächsten IRQ0; nur Thread-Kontext mit IF=1 |
| thread_exit | Kein Rücksprung; nur Worker |
| thread_reap | Boot/Idle-Thread gibt beendete Stacks nach dem Wechsel frei |
| context_switch | Intern, EAX=IRQ-Frame; IF=0; EAX=neuer IRQ-Frame |

Thread-Zustände: 0=frei, 1=READY (auch aktuell laufend), 2=SLEEP, 3=DEAD. Schlafzeiten werden mit modularer Tick-Arithmetik ausgewertet. Slot 0 kann nicht schlafen oder beendet werden.

## Selbsttest

Worker A läuft ohne Yield, bis Worker B ausgeführt wird. Beide überprüfen Register über Kontextwechsel, schlafen und kehren zurück. Der Boot-Thread überprüft die DEAD-Zustände, gibt die Stacks frei und prüft den Heap. Mindestens vier Kontextwechsel sind erforderlich. `SCHED SELFTEST OK` ist der Erfolgsmelder, `SCHED SELFTEST ERROR` der Fehlermelder. Danach bleiben keine Demo-Worker aktiv; der Timer läuft weiter. Im Textmodus werden Tick- und Kontextwechselzähler angezeigt.

## Build und Test

```sh
python build.py --stage 7
python build_iso.py --stage 7
python test_boot.py --stage 7 dist/reactos-de-stage7.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

```sh
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 64 -vga std -cdrom dist/reactos-de-stage7.iso -boot d -no-reboot -no-shutdown -debugcon stdio
```

CI erstellt ISO-Dateien für Stage 1–7, testet normale Starts sowie die vorhandenen GP/PF-Fehlerabbilder und veröffentlicht reguläre ISOs mit SHA-256 unter `#build_<nummer>`. Die Fehlerabbilder testen weiterhin Fehler vor der Scheduler-Initialisierung.

## Grenzen und Teststatus

Kein SMP, kein IRQL, keine Guard Pages, keine Stacküberlauf-Erkennung, keine Prioritäten oder Prozessisolation, keine NT-Thread-ABI. Thread-Stacks werden im festen 64-KiB-Heap reserviert. Der Scheduler setzt voraus, dass nur IRQ0 freigegeben ist; Sleep/Yield sind nicht für ISR-Aufrufe vorgesehen. Die Selbsttest-Wartezeit ist eine unkalibrierte Schleifengrenze. NASM, QEMU und xorriso fehlen in der Erstellungsumgebung; Kompilierung und Laufzeit sind nicht bestätigt. Nächster Schritt: Prozessobjekte, getrennte Adressräume und später Dateisysteme.
