---
layout: default
title: Stage 20 - User-Mode-DLLs
---
# Stage 20 – KERNEL32.DLL und NTDLL.DLL

Basis: Stage 19. Die bisherigen Buildziele bleiben erhalten. Stage 20 ist Standard.

![User DLL loader](images/stage20-userdll.svg)

## Module und Adressraum

![Virtueller Adressraum (Light Mode)](images/virtualaddr-light.svg)

| Modul | ImageBase | Code | Dateigröße |
|---|---|---|---|
| HELLO.EXE | 0x60000000 | 0x60001000 | 1536 Bytes |
| NTDLL.DLL | 0x60010000 | 0x60011000 | 1536 Bytes |
| KERNEL32.DLL | 0x60020000 | 0x60021000 | 1536 Bytes |

Die drei PE32-Images besitzen je zwei private 4-KiB-Seiten (Header und Code mit eingebetteten Tabellen). Der bestehende User-Stack liegt bei 0x60003000, die Schutzseite bei 0x60002000 bleibt ungemappt. Die vorhandene private Page Table wird für die zusätzlichen DLL-Seiten verwendet. Insgesamt acht physische Seiten pro aktivem Anwendungsimage einschließlich Stack und Page Table, zusätzlich zur Prozess-Page-Directory. Nach Rückkehr werden die Mappings entfernt und alle Seiten wieder freigegeben.

## Importauflösung

- NTDLL exportiert fünf private NT-Stubs: NtWriteFile, NtQueryTickCount, NtTerminateProcess, NtQueryInformationProcess, NtClose.
- KERNEL32 exportiert GetStdHandle, WriteFile, GetTickCount, ExitProcess. Es importiert drei NTDLL-Funktionen.
- HELLO importiert vier KERNEL32-Funktionen und drei NTDLL-Funktionen.
- Der Loader liest FAT12-Dateien, prüft die PE-Header mit dem vorhandenen Validator, prüft die Tabellen gegen eine generierte Metadaten-Allowlist und löst zehn benannte Imports anhand der echten Exportnamen, Ordinalindizes und Funktions-RVAs auf. Die IAT wird über die physische Supervisor-Aliasadresse gepatcht; User-Seiten bleiben read-only. Alle Zieladressen liegen in User-DLL-Codebereichen.
- KERNEL32 stellt synchrone Standardausgabe bereit; die NTDLL-Stubs verwenden weiterhin die private Stage-19-SSDT über INT 0x2E.

Die DLLs besitzen feste Basen, keine Relokationen, kein DllMain und keine allgemeine Modulverwaltung. Der Loader ist auf genau diese drei eigenen, vertrauenswürdigen Images beschränkt. Keine fremden Windows-DLLs, keine originalen NT-Systemdienstnummern, keine vollständige Win32-Kompatibilität. Die Codebytes sind nicht gegen bösartige Änderungen abgesichert.

## Build und Test

```sh
python build.py --stage 20
python build_iso.py --stage 20
python regression.py --stages 20 --qemu /ucrt64/bin/qemu-system-i386.exe
```

Das FAT12-Volume und das sichtbare ISO-Dateisystem enthalten HELLO.TXT, DEMO.DLL, DEMO.SYS, HELLO.EXE, NTDLL.DLL und KERNEL32.DLL. Export nach `dist/reactos-de-stage20/`. Das Kernelbudget bleibt 32 KiB.

Der Gasttest führt HELLO.EXE in beiden Stage-18-Prozessen sequenziell aus, prüft die zehn gebundenen IAT-Einträge je Lauf, die bisherigen Schutz- und SSDT-Tests, Exitcode 42 sowie die Wiederherstellung der PMM-Freizähler. Erwartete zusätzliche Meldung: `USER DLL SELFTEST OK` zweimal.

Hosttests: `python -m unittest discover -v`. Der Generator kann Referenzmodule unabhängig von NASM erzeugen: `python make_user20.py`. Bei Änderungen an Import- oder Exporttabellen die Metadaten mit `python make_user20.py --profile src/include/user20_profile.inc` regenerieren. Regulärer Build assembliert die drei NASM-Quellen separat; der Generator verpackt deren Rohcode.

Hosttests bestanden. NASM, QEMU und xorriso waren bei Erstellung nicht vorhanden; Kernelgröße, ISO-Build und Gastlaufzeit bleiben zu bestätigen.
