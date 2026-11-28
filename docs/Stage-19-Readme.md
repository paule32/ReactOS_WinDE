---
layout: default
title: Stage 19 - SSDT und NTDLL
---
# Stage 19: NT-artige Systemdienste

![Systemaufruf](images/stage19-ssdt.svg)

Basis: Stage 17 mit erhaltener Stage 18. Die feste private ABI benutzt INT 2Eh,
EAX als Dienstnummer und EBX/ECX/EDX als Argumente. Rueckgabe: NTSTATUS in EAX.
Die Nummern und Signaturen sind nicht Windows-XP-kompatibel.

| Nummer | Stub | Argumente |
| --- | --- | --- |
| 0 | NtWriteFile | EBX Quellpuffer, ECX Laenge, EDX Ausgabepointer |
| 1 | NtQueryTickCount | EBX Ausgabepointer (4 Bytes) |
| 2 | NtTerminateProcess | EBX Exitcode, nur aktueller Prozess |
| 3 | NtQueryInformationProcess | EBX Ausgabepuffer (PID/TID, 8 Bytes) |
| 4 | NtClose | EBX Handle, stets STATUS_INVALID_HANDLE |

Die Tabelle akzeptiert keine unbekannten Nummern. Schreibziele muessen komplett
in der privaten Stack-Seite liegen, Ausgabequellen in der Code-Seite (max. 128
Bytes). Kernel-Handles werden nicht freigegeben. Die Stubs sind statisch in
HELLO.EXE eingebunden; keine eigenstaendige NTDLL.DLL, keine echten Zw-Dienste.

Beide Prozesse fuehren den Test aus; erwartet werden zweimal SSDT SELFTEST OK,
zweimal USER SELFTEST OK und PS SELFTEST OK. Der Test prueft auch Fehlerstatus,
Speicherschutz, PID/TID-Abfrage und den Exitcode 42. Stage 1-18 bleiben erhalten.

```sh
python build.py --stage 19
python build_iso.py --stage 19
python regression.py --stages 19 --qemu /ucrt64/bin/qemu-system-i386.exe
```

Hosttests sind keine Gastvalidierung. NASM, QEMU, xorriso und das 32-KiB-Kernelbudget
sind lokal noch zu pruefen. Die bisherige Beschraenkung auf vertrauenswuerdige
Testanwendungen und maskierten IRQ14 bleibt bestehen.
