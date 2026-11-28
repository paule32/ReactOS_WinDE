---
layout: default
title: Stage 13 - NT Kernel API
---
# Stage 13 - NT Kernel API

![NT API](images/stage13-nt.svg)

Statische Import-Registry fuer eigene vertrauenswuerdige PE32-Module. Die Namen `ntoskrnl.exe` und `hal.dll` sind logische Module, keine separaten PE-Dateien. Der Resolver prueft beide Namen exakt und verweigert unbekannte Kombinationen. Das bisherige Profil (ein Importdeskriptor, ein benannter Import, keine Ordinals) bleibt bestehen.

| Modul | Funktionen |
|---|---|
| ntoskrnl.exe | DemoAddOne, ExAllocatePoolWithTag, ExFreePoolWithTag, ExFreePool, ZwClose, ObfDereferenceObject, RtlCompareMemory, RtlInitAnsiString, RtlInitUnicodeString, KeQueryTickCount |
| hal.dll | HalGetBusData, READ_PORT_UCHAR/USHORT/ULONG, WRITE_PORT_UCHAR/USHORT/ULONG |

Die Adapter verwenden x86 stdcall, ausser ObfDereferenceObject (fastcall, ECX). ANSI_STRING und UNICODE_STRING besitzen 8 Bytes: Length und MaximumLength (je USHORT in Bytes), Buffer (DWORD). Initialisierung kopiert keine Zeichen. Ueberlange Namen werden begrenzt; nur gueltige Kernelzeiger sind erlaubt. KeQueryTickCount liefert einen 64-Bit-Zaehler in den uebergebenen Puffer. Pool- und Objekt-Adapter besitzen weiterhin eingeschraenkte Semantik. Kein User Mode, keine Security Checks oder IRQL-Verwaltung.

Der Gasttest prueft String-Initialisierung, Speichervergleich, ungueltiges Handle, Pool-Allokation/Freigabe, Tick-Abfrage und einen ueber die PE-IAT aufgeloesten HAL-Portlesezugriff. Das bestehende DEMO.DLL-Testimage wird nach dem bisherigen PE-Test im RAM fuer den HAL-Test angepasst. Keine Schreibzugriffe auf Hardwareports im neuen Test.

```sh
python build.py --stage 13
python build_iso.py --stage 13
python test_boot.py --stage 13 dist/reactos-de-stage13.iso
```

Erwarteter Marker: `NT SELFTEST OK`. Kernelbudget bleibt 24 KiB; NASM und QEMU muessen den Build und Gasttest bestaetigen. Keine binaerkompatiblen WDM-Strukturen oder Io*-Adapter; keine fremden Windows-Treiber ausfuehren. Stage 14 soll das DriverEntry-Profil und die I/O-ABI erweitern.
