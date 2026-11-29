# Stage 30 Fix 17 – Protected Mode fuer C64 und Amiga Workbench

Basis: Stage 30 Fix 16. Beide Retro-Oberflaechen liefen bereits als Teil
unseres 32-Bit-Kernels. Fix 17 macht diese Architektur zu einer expliziten
Laufzeitbedingung und erweitert die Regressionstests. Es gibt keinen neuen
Real-Mode-Renderer und keine Rueckkehr in den BIOS-Real-Mode.

## Ablauf

1. BIOS-Bootloader (16 Bit): Bootmenue, BIOS-Datentraegerzugriffe, E820,
   VESA 800x600 RGB565; C64-ROM oder Amiga-PNG je nach Bootziel laden.
2. A20 aktivieren und pruefen, GDT laden, CR0.PE setzen, Far Jump nach
   Selektor 0x08 (32-Bit-Code).
3. Kernel auf 0x100000 kopieren, FAT12-RAM-Disk wiederherstellen und
   per Far Jump in den Kernel wechseln. Der Kernel aktiviert Paging
   und richtet IDT, Timer, PMM, USB-/PS2-Eingabe und Treiber ein.
4. Beim Startziel 3 oder 4 prueft `retro_pm32_start` vor dem jeweiligen
   Renderer die tatsaechlichen CPU-Register und Segmentattribute.
5. Ziel 3: C64-ROM-Ausgabe. Ziel 4: PNG, 300 PIT-Ticks Wartezeit und
   native interaktive Workbench. Weitere Eingaben erfolgen im Kernel-Idle.

Die GDT-/Paging-Pruefung in `src/kernel/wm/retro_pm32.asm` verlangt:

- CR0.PE und CR0.PG gesetzt;
- EFLAGS.VM nicht gesetzt;
- CS = 0x08, DS/ES/SS = 0x10;
- LAR auf CS und SS erfolgreich, D/B = 1, L = 0, Ring 0,
  praesent, lesbares nicht-konformes Codesegment bzw. beschreibbares
  nicht-expandierendes Datensegment.

Bei einem Fehler wird `RETRO PM32 ERROR` ausgegeben und der vorhandene
Fatal-Pfad aufgerufen. Es wird nicht auf einen Real-Mode-Pfad gewechselt.
Bei Erfolg erscheint vor der Bildausgabe genau der zielbezogene Marker:

```
C64 PM32 PAGING OK
C64 ROM DISPLAY OK
```

bzw.

```
AMIGA PM32 PAGING OK
AMIGA PNG DISPLAY OK
AMIGA WORKBENCH DISPLAY OK
```

Die nativen C-Renderer behalten das freistehende i386-ELF-Format. Eine
Compile-Time-Pruefung verhindert versehentliche 64-Bit-Gast-Builds; der
Host-Testmodus bleibt davon unberuehrt. Originales Bootmenue, C64-ROM,
PNG, Workbench-Maus, FAT32, Windows-Desktop, 192-KiB-NASM-Budget und
alle Ladeadressen bleiben erhalten. Die QEMU-Gasttests verlangen jetzt
auch die Reihenfolge der PM32-Marker vor der jeweiligen Bildausgabe.
Die Regression fuehrt beide Retro-Ziele sowie den Amiga-USB-Maustest aus.

## Build und Test

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
python test_boot.py dist/reactos-de-stage30.iso --stage 30 --c64-rom --qemu /ucrt64/bin/qemu-system-i386.exe
python test_boot.py dist/reactos-de-stage30.iso --stage 30 --amiga-usb-mouse --qemu /ucrt64/bin/qemu-system-i386.exe
```

Hosttests: 104 insgesamt, 103 bestanden, 1 uebersprungen (NASM fehlt).
Der GNU-x86-Hosttest fuehrt die Validierungsinstruktionen mit 18 gueltigen
und ungueltigen synthetischen Register-Snapshots aus. Das ist keine
Messung des realen Gast-CR0 und kein BIOS-/GDT-Transitionstest.
GCC und Clang/LLD erzeugen weiterhin ELF32 Intel 80386. Clang meldet
63288 Bytes Code/Konstanten und 124932 Bytes BSS; die bisherigen Budgets
bleiben eingehalten. NASM, QEMU und xorriso fehlen hier, deshalb sind der
vollstaendige NASM-Build, die realen Registerwerte und Gast-Ausgabe offen.

Die C64-ROM-Demo ist noch kein 6510-/BASIC-Emulator. Die Workbench ist
weiterhin eine native Nachbildung, keine 68000-/AmigaOS-Emulation.
