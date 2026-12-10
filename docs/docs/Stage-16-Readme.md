---
layout: default
title: Stage 16 – Ring 3 und Win32-Vorstufe
---
# Stage 16 – Ring 3 und Win32-Vorstufe

![User Mode und Kernel Mode](images/stage16-user.svg)

## Umfang

Stage 16 lädt die eigene 32-Bit-Konsolenanwendung HELLO.EXE aus dem eingebetteten FAT12-Volume. Der bestehende PE-Validator prüft Header, Bereiche und Sektionen. Das neue feste Profil erlaubt genau eine nicht beschreibbare Code-Sektion, ImageBase 0x60000000, Entry RVA 0x1000, SizeOfImage 8192, Windows-CUI-Subsystem und keine Data Directories (also keine Imports oder Relokationen). Der Kernel kopiert Header und Code über die supervisor-only Identity-Aliase der neu reservierten physischen Seiten.

Die GDT erhält Ring-3-Code (0x1B), Ring-3-Daten/Stack (0x23) und einen 32-Bit-TSS (0x28). Der TSS liefert SS0=0x10 und ESP0=0x2E000. IOPL bleibt 0; der I/O-Bitmap-Offset liegt jenseits des TSS-Limits, sodass User-Mode-Portzugriffe verboten sind. Der Eintritt erfolgt per IRETD. IRQ0 bleibt aktiviert, die Thread-Umschaltung wird während der einmaligen User-Ausführung ausgesetzt. INT 0x2E erhält vorübergehend ein DPL-3-Interrupt-Gate. IRQ14 ist zu diesem Zeitpunkt maskiert; das frühere Gate wird bei Exit wiederhergestellt. Eine spätere dauerhafte Syscall-Schnittstelle benötigt eine konfliktfreie IRQ-Vektorzuordnung.

## Virtueller Speicher

| Bereich | PTE-Rechte |
|---|---|
| 0x60000000–0x60000FFF | User, read-only (PE-Header) |
| 0x60001000–0x60001FFF | User, read-only (Code und Text) |
| 0x60002000–0x60002FFF | Nicht vorhanden (Guard Gap) |
| 0x60003000–0x60003FFF | User, read/write (Stack) |

Die vier PMM-Allokationen (Seitentabelle und drei Daten-/Code-/Stack-Seiten) werden nach Exit vollständig freigegeben. Der alte Kernel-Adressraum bleibt erhalten; alle bisherigen Kernel-Mappings sind supervisor-only. Keine getrennten Prozess-CR3s und kein NX-Bit auf IA-32 ohne PAE.

## Private Systemaufrufe und User-Bibliothek

| EAX | Dienst | Argumente | Rückgabe |
|---:|---|---|---|
| 1 | Konsolenausgabe | EBX Quelladresse, ECX Länge | EAX Bytes oder 0xC000000D |
| 2 | Tick-Zähler | keine | EAX PIT-Ticks |
| 3 | Exit | EBX Exitcode | Rückkehr zum Kernel, nicht zum User-Code |

Nur Quellpuffer innerhalb der User-Code-Seite und maximal 128 Bytes sind für Ausgabe erlaubt. Ausgabe erfolgt auf QEMU-Debugport 0xE9 und im VGA-Textmodus ab Zeile 10; im VESA-Modus nur Debugport. Keine Windows-Systemdienstnummern. `src/subsystem/win32/kernel32.asm` enthält statisch eingebundene stdcall-Adapter: GetStdHandle (nur stdout), GetTickCount (ungefähr 10 ms pro Tick), WriteFile (synchron, stdout, kein Overlapped, nur Code-Seitenpuffer), ExitProcess. Keine kernel32.dll, ntdll.dll, User-Mode-Importauflösung, LastError, PEB/TEB oder vollständige Prozessverwaltung.

## Schutztest

Die ersten zwei Befehle des eigenen Testprogramms lösen absichtlich #PF aus: Lesen der Kerneladresse 0x10000 (Error 5) und Schreiben auf 0x60001000 (Error 7). Nur die exakt erwarteten EIP/CS/CR2/Error-Kombinationen werden fortgesetzt. Weitere User-Exceptions bleiben fatal. Danach testet das Programm den Stack, die Abweisung eines Kernelzeigers als Syscall-Argument, Tick-Abfrage, GetStdHandle und WriteFile. Es beendet sich mit Exitcode 42. Der Kernel verlangt zwei Schutzfehler, eine erfolgreiche Ausgabe, eine Zeigerabweisung, eine Tick-Abfrage und den unveränderten PMM-Freizähler nach Freigabe. Kein allgemeiner Schutz gegen absichtlich bösartige Programme oder Endlosschleifen; nur eigener vertrauenswürdiger Testcode.

## Bootmedium und physischer Speicher

Kernelbudget Stage 16: 32 KiB (0x10000–0x17FFF), PMM-Bitmaps bei 0x18000 und 0x1A000. Stage 1–15 behalten ihr bisheriges Layout. FAT12 bleibt bei 0x20000; PE-Puffer bei 0x29000; PnP-Tabelle bei 0x2A000. TSS bei 0x2C000, Kernel-Interruptstack bei 0x2D000–0x2DFFF. Diese Low-Memory-Reserven setzen verfügbaren konventionellen RAM voraus. Diskettenlayout: Boot LBA 0, Loader 1–16, Kernel 17–80, FAT12 81–144. HELLO.EXE belegt Cluster 12 und 13. Boot-Sektor bleibt unverändert.

## Build und Test

```sh
python build.py --stage 16
python build_iso.py --stage 16
python -m unittest test_fat test_pe test_sys test_exe
python test_boot.py --stage 16 dist/reactos-de-stage16.iso
```

Die erwartete Gastmeldung ist `Hello from Ring 3!` gefolgt von `USER SELFTEST OK`. Die CI verlangt beide im Text- und Grafikmodus zusätzlich zu allen früheren Markern und prüft die absichtlichen Kernel-GP/PF-Abbilder weiterhin. Hosttests prüfen PE-Header, Schutzprobe-Instruktionen und FAT-Kette; sie beweisen keine CPU-Laufzeitfunktion. NASM, QEMU und xorriso müssen separat verfügbar sein.

### Fix 1: Testdateien exportieren

Der Build exportiert die eingebetteten FAT12-Dateien nach
`dist/reactos-de-stage16/`. Die ISO enthaelt dieselben Dateien auch im
sichtbaren Wurzelverzeichnis. `pe_demo.bin` (13 Bytes) ist nur Rohcode;
`demo.dll` (1536 Bytes) besitzt die PE32-Header. `hello.txt` bleibt das
700 Byte grosse binaere Testmuster des Dateisystemtests.
