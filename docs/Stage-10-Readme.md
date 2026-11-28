---
layout: default
title: Stage 10 – Hardware Abstraction Layer
---

# Stage 10 – Hardware Abstraction Layer (HAL)

Basis: Stage 9. Ziel: Hardwareerkennung im 32-Bit-Kernel als Vorstufe einer NT-artigen HAL. Der Bootsektor, PMM, VMM, Heap, Scheduler, FAT- und PE-Loader bleiben unverändert. Stage 1–9 bleiben Buildziele.

![HAL-Architektur](images/stage10-hal.svg)

## Module

| Datei | Aufgabe |
| --- | --- |
| `src/hal/hal.asm` | Initialisierung und Selbsttest |
| `src/hal/pci.asm` | PCI-Konfigurationsmechanismus 1, Inventar |
| `src/hal/resources.asm` | BAR-Rohwerte, HalGetBusData-Teilimplementierung |
| `src/hal/portio.asm` | 8-, 16- und 32-Bit-Port-I/O-Adapter |
| `src/hal/cmos.asm` | CMOS-Register lesen |
| `src/hal/rtc.asm` | Stabilen RTC-Rohdaten-Snapshot ermitteln |
| `src/include/pci.inc`, `hal.inc` | Konstanten und Feld-Offsets |

## PCI-Konfigurationszugriff

Adresse für Port `0xCF8`: Bit 31 gesetzt; Bus in Bits 23–16, Device in 15–11, Funktion in 10–8, DWORD-Registeroffset in 7–2. Datenport `0xCFC`. Die CF8/CFC-Transaktion wird gegen maskierbare Interrupts auf einer CPU geschützt, der vorherige CF8-Wert wiederhergestellt. Es werden keine PCI-Konfigurationsdaten geschrieben. Die Erkennung prüft Funktion 0 jedes Gerätes auf allen 256 Bussen und scannt weitere Funktionen nur bei gesetztem Multifunktionsbit. Ein nicht vorhandener Mechanismus oder keine Geräte sind auf älterer Hardware kein Bootfehler.

```nasm
; Bus 0, Device 0, Function 0, Register 0:
xor eax,eax
call pci_read32
jc invalid_address
; AX = Vendor ID, EAX >> 16 = Device ID
```

`pci_read8/16/32`: EAX = BDF und Registeroffset ohne Enable-Bit, Ergebnis EAX, CF bei ungültiger Adresse. WORD- und DWORD-Zugriffe müssen ausgerichtet sein. Fehlende Geräte liefern typischerweise Vendor-ID FFFFh. `pci_find_device` sucht anhand des kombinierten Vendor/Device-DWORD und gibt die erste passende BDF-Adresse zurück. Inventar maximal 64 Einträge; weitere werden in `pci_overflow` gezählt.

| Offset | PCI-Inventareintrag (20 Bytes) |
| --- | --- |
| 0 | BDF-Adresse (Registeroffset 0) |
| 4 | Vendor/Device-ID |
| 8 | Class/Subclass/Programming Interface/Revision |
| 12 | DWORD ab Register 0Ch (u.a. Header Type) |
| 16 | DWORD ab Register 3Ch (u.a. Interrupt Line/Pin) |

`pci_get_bar`: EAX = BDF, ECX = BAR-Index, Ergebnis EAX = BAR-Rohwert, CF bei ungültigem Index oder Header. Typ 0: 6 BARs, Typ 1: 2 BARs. I/O-BARs haben Bit 0 gesetzt; Memory-BARs haben Bit 0 gelöscht. 64-Bit-BARs müssen aus zwei DWORDs zusammengesetzt werden. Keine Größenbestimmung durch All-Ones-Schreibprobe, keine Ressourcenzuweisung und kein MMIO-Mapping.

## NT-artige Schnittstellen

`READ_PORT_UCHAR/USHORT/ULONG` und `WRITE_PORT_UCHAR/USHORT/ULONG` verwenden x86-stdcall. Der Port ist ein 32-Bit-Stackargument, die unteren 16 Bits werden verwendet. Die Schreibadapter sind implementiert, aber der Selbsttest verwendet ausschließlich Lesezugriffe. Diese Funktionen sind noch keine PE-Exports und dürfen nur aus vertrauenswürdigem Ring-0-Code verwendet werden.

`HalGetBusData` unterstützt ausschließlich `PCIConfiguration` (4), Busnummer 0–255, SlotNumber mit Device Bits 0–4 und Function Bits 5–7, sowie einen gültigen Zielpuffer. Die Rückgabe ist die Anzahl kopierter Bytes (maximal 256) oder null bei nicht unterstützter Anfrage/fehlendem Gerät. Keine vollständige Windows-ABI- oder Verhaltenskompatibilität, keine automatische PCI-Brücken-Konfiguration.

## CMOS / RTC

Die RTC liefert einen sieben Byte langen Rohdatensatz: Sekunden, Minuten, Stunden, Tag, Monat, Jahr (zweistellig), Statusregister B. Zwei identische Snapshots außerhalb des Update-in-progress-Fensters werden akzeptiert. Register A Bit 7 wird mit begrenzter Warteschleife geprüft. Status B Bit 2 bestimmt BCD/Binärformat, Bit 1 das 12/24-Stunden-Format. Noch keine Umrechnung in Kalenderzeit, kein Jahrhundertregister, keine Zeitzone. Der CMOS-Zugriff setzt NMI-Disable nicht; NMI bleibt aktiviert. Eine fehlende/instabile RTC ist kein Bootfehler auf realer Hardware.

## Build und Test

```sh
python build.py --stage 10
python build_iso.py --stage 10
python test_boot.py --stage 10 dist/reactos-de-stage10.iso
```

MSYS2 MINGW32 mit QEMU aus UCRT64:

```sh
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 64 -vga std -cdrom dist/reactos-de-stage10.iso -boot d -no-reboot -no-shutdown -debugcon stdio
```

```sh
python test_boot.py --stage 10 dist/reactos-de-stage10.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

Erwartete zusätzliche Debug-Marker in QEMU (keine gemessene Ausgabe):

```text
HAL PCI OK
HAL RTC OK
HAL SELFTEST OK
ReactOS DE Stage 10: PMM SELFTEST OK
```

Der PCI-Selbsttest vergleicht DWORD-, WORD- und BYTE-Lesezugriffe, die Gerätesuche, HalGetBusData, BAR-Rohwerte (bei unterstütztem Header) sowie die PIC-Maske über den Port-I/O-Adapter. Der RTC-Test prüft die Snapshot-Stabilität, nicht die absolute Uhrzeit. QEMU-Tests verlangen beide Hardware-Marker in Text- und Grafikmodus. Im Textmodus wird die Anzahl inventarisierter PCI-Funktionen angezeigt.

## Releases und Status

Der bestehende Workflow erzeugt ISO-Abbilder für Stage 1–10, führt die vorgesehenen Selbsttests aus und veröffentlicht reguläre Abbilder mit `#build_<nummer>` und SHA-256-Prüfsummen. Kein Release wurde in dieser Umgebung tatsächlich veröffentlicht.

Die vier bestehenden Python-Hosttests (FAT/PE) wurden erfolgreich ausgeführt. NASM, xorriso und QEMU sind in der Arbeitsumgebung nicht vorhanden: Kernelgröße (weiterhin 24 KiB), ISO-Erstellung und Gasttests sind noch zu bestätigen. PCI-Ressourcengrößen, ACPI, APIC, SMP, PnP, echte Treiberbindung und vollständige NT-Exports fehlen. Stage 11: Object Manager und Handles.
