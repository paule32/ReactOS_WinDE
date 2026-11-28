---
layout: default
title: Stage 24 – PS/2 Eingabegeräte
---
# Stage 24 – PS/2 Tastatur und Maus

Basis: Stage 23 Fix 1. Kernelbudget 40 KiB, FAT12 ab LBA 97, unveränderte PMM-Bitmaps.

![Eingabepfad](images/stage24-input.svg)

Der 8042 wird nach den bisherigen Selbsttests initialisiert. Tastatur-Set 2 mit Controller-Übersetzung nach Set 1, Maus im Standardmodus mit drei Bytes. Polling ist begrenzt; bei Fehler bleiben die Eingabe-IRQs maskiert. IRQ1 und IRQ12 werden über den bestehenden PIC-Handler bestätigt; die AUX-Statuskennung unterscheidet die Quellen.

`input_pop`: EDI = Kernelpuffer (16 Bytes), CF=1 bei leerem Puffer, Register bleiben erhalten. Ring mit 32 Slots (31 nutzbar), verworfene Ereignisse werden gezählt. Typ 1: Scancode ohne Break-Bit, ASCII, Flags (Bit 0 Release, Bit 1 E0). Typ 2: dx, dy (Bildschirmrichtung), drei Tastenbits. Einfache QWERTZ-ASCII-Belegung mit Shift, keine vollständigen deutschen Sonderzeichen, AltGr, E1/Pause oder Caps Lock. Mausüberlaufpakete werden verworfen. Keine absolute Mausposition, kein Cursor und keine User-API. Idle konsumiert Ereignisse und schreibt Zeichen auf Debugport 0xE9.

`INPUT SELFTEST OK` prüft synthetische Z-/Shift-Z- und Mausdaten. `PS2 INIT OK` meldet erfolgreiche Initialisierung. Der QEMU-Test sendet nach dem Boot `sendkey y` (physische US-Y-Taste, deutsches Z) und `mouse_move 12 8` und verlangt beide Eingabemarker. Kein Gasttest wurde in der Erstellungsumgebung ausgeführt.

```bash
python build.py --stage 24
python build_iso.py --stage 24
python regression.py --stages 24 --qemu /ucrt64/bin/qemu-system-i386.exe
```
