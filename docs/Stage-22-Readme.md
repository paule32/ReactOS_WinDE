---
layout: default
title: Stage 22 - Kernel ABI and WDM bridge
---
# Stage 22 – Erweiterte Kernel-ABI und WDM-Brücke

Basis: Stage 21. Alle bisherigen Buildziele bleiben erhalten. Stage 22 ist Standard. Diese Stage ist eine weitere Vorstufe der Windows-XP-Kompatibilität, keine vollständige NT-Treiber-ABI.

![Stage 22 ABI](images/stage22-abi.svg)

## Kernel-Export-Registry

14 zusätzliche logische `ntoskrnl.exe`-Exporte (insgesamt 32 einschließlich HAL und privater Testfunktionen). `RtlCopyMemory`, `RtlMoveMemory`, `RtlZeroMemory`, `RtlFillMemory` sind stdcall-Routinen für vertrauenswürdige Kernelpuffer. Copy verlangt nicht überlappende Bereiche; Move unterstützt Überlappung. Die tatsächliche Exportverfügbarkeit und Aufrufkonvention von WDK-Makros ist nicht garantiert. `RedeDebugString` gibt einen nullterminierten Literalstring von maximal 255 Bytes aus, ohne printf-Formatierung.

## Private Treiberschnittstelle

![PE32 System Treiber](images/driver.svg)

Alle Funktionen verwenden x86 stdcall; Device/Driver/IRP sind undurchsichtige Zeiger der bisherigen internen Verwaltung, keine XP-Strukturen. Nur vertrauenswürdiger Ring-0-Code. Keine asynchronen Anforderungen, keine verschachtelte Dispatch-Verarbeitung. Der Callback wird mit deaktivierten maskierbaren Interrupts ausgeführt und darf nicht blockieren. Private Treiber ausschließlich über die entsprechenden RedeIo-Routinen löschen, nicht über die internen Registerfunktionen. Die Verwaltung ist auf acht Treiber, acht Geräte, acht IRPs beschränkt; Zeiger besitzen keinen Generationenschutz. Die Registrierung und Entfernung des Callback-Sidecars sind IRQ-geschützt.

| Funktion | Argumente in C-Reihenfolge | Ergebnis |
| --- | --- | --- |
| RedeIoCreateDriver | Name, stdcall-Callback(Device,Irp) | Treiber oder NULL |
| RedeIoDeleteDriver | Treiber | NTSTATUS |
| RedeIoCreateDevice | Treiber, Name | Gerät oder NULL |
| RedeIoDeleteDevice | Gerät | NTSTATUS |
| RedeIoAllocateIrp | Major, Buffer, Length | IRP oder NULL |
| RedeIoFreeIrp | IRP | NTSTATUS |
| RedeIoCallDriver | Gerät, IRP | NTSTATUS |
| RedeIoGetRequest | aktives IRP, Ausgabe (12 Bytes) | NTSTATUS |
| RedeIoCompleteRequest | IRP, Status, Information | NTSTATUS |

`RedeIoGetRequest` kopiert Major, Buffer und Length (je DWORD) in einen vom Treiber bereitgestellten Puffer. Kein Zugriff auf interne Layouts nötig. Statuswerte: Erfolg 0, ungültige private API-Argumente 0xC000000D, Treiberstatus aus der Dispatch-Routine. Der Stage-14-SYS-Test bleibt unverändert. Kein echtes `IoCreateDevice`, `IofCallDriver`, `IoAllocateIrp`, IRQL-Management, `DbgPrint`-Formatierer oder Zw-Registry-Handle-API; diese Schnittstellen dürfen nicht mit inkompatiblen Strukturen exportiert werden.

## Registry-Anbindung

Der Selbsttest erzeugt unter Services den Schlüssel Abi22Driver, speichert Start als REG_DWORD 3 und liest den Wert vor Registrierung wieder. Nach dem Test werden Testwert und Testschlüssel entfernt. Das ist noch keine automatische Dienstverwaltung.

## Tests

`abi22test.asm` prüft Speicherfunktionen (inklusive überlappender Move-Operationen in beiden Richtungen), Registry-Abfrage, stdcall-Dispatch, gültige und ungültige IRP-Operationen, Löschreihenfolge und Objektzählung. Ein erneut aus FAT geladener DEMO.DLL-Test wird im RAM so angepasst, dass er RedeIoFreeIrp per PE-IAT importiert und einen ungültigen Zeiger übergibt. Erwartet: `ABI22 SELFTEST OK`. Bei Fehler hält der Kernel wie bisher an, keine vollständige Rollback-Behandlung. Die 17 Hosttests betreffen die bisherigen Dateigeneratoren und Regressionstest-Infrastruktur; NASM, QEMU und xorriso fehlen hier. Das 32-KiB-Kernelbudget und die Gastlaufzeit bleiben unbestätigt.

```sh
python build.py --stage 22
python build_iso.py --stage 22
python regression.py --stages 22 --qemu /ucrt64/bin/qemu-system-i386.exe
```

Die 63 Szenarien der gesamten Matrix entsprechen 126 vorgesehenen Gaststarts. Alle bisherigen Testdateien bleiben erhalten.

## Light-Mode-Diagramme

Die vier bereitgestellten SVG-Dateien wurden als Vektorgrafiken mit weißem Hintergrund und dunklen Beschriftungen/Rahmen umgefärbt. Texte und Positionen bleiben unverändert.

![Virtueller Adressraum](images/virtualaddr-light.svg)

![Configuration Manager](images/configman-light.svg)

![Registry-Schlüsselstruktur](images/keystruct-light.svg)

![Registry-Wertstruktur](images/regkeyval-light.svg)
