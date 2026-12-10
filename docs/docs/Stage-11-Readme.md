---
layout: default
title: Stage 11 – Object Manager
---

# Stage 11 – Object Manager

Basis: Stage 10. Der Object Manager verwaltet typisierte Kernelobjekte, Referenzen, Handles und einen hierarchischen ASCII-Namensraum. Alle älteren Buildziele bleiben erhalten.

![Object Manager](images/stage11-object.svg)

## Module

| Datei | Aufgabe |
| --- | --- |
| `src/include/object.inc` | Private Objekt- und Handle-Strukturen |
| `src/kernel/ob/object.asm` | Erzeugung, Referenzzählung und Freigabe |
| `src/kernel/ob/handle.asm` | Handle-Tabelle mit Generationen |
| `src/kernel/ob/directory.asm` | Verzeichniseinträge, Link und Unlink |
| `src/kernel/ob/namespace.asm` | Absolute Pfade und Initialisierung |
| `src/kernel/ob/obtest.asm` | Kernel-Selbsttest |

## Aufrufkonvention

Alle öffentlichen `ob_*`-Routinen erhalten ihre Argumente in Registern, bewahren alle allgemeinen Register außer EAX und liefern CF=1 bei Fehler (EAX=0). CF=0 signalisiert Erfolg. Zeigerargumente müssen aus vertrauenswürdigem Kernelcode stammen. Die Operationen sind durch CLI/POPFD auf einer CPU gegen maskierbare Interrupts geschützt.

| Routine | Eingabe | Ausgabe bei Erfolg |
| --- | --- | --- |
| `ob_create` | EAX Typ (1 Directory, 2 Event, 3 Device, 4 Driver) | EAX eigene Referenz |
| `ob_reference` | EAX Objekt | EAX zusätzliche eigene Referenz |
| `ob_dereference` | EAX eigene Referenz | EAX 0 |
| `ob_insert` | EAX Objekt | EAX Handle mit eigener Referenz |
| `ob_reference_handle` | EAX Handle, EDX Typ (0 beliebig) | EAX eigene Referenz |
| `ob_close` | EAX Handle | EAX 0 |
| `ob_link` | EAX Objekt, EDX Elternverzeichnis, ESI Name | EAX Objekt, keine neue Caller-Referenz |
| `ob_unlink` | EAX Objekt | EAX 0, entfernt Namensreferenz |
| `ob_lookup_name` | ESI absoluter Pfad | EAX eigene Referenz |
| `ob_open_name` | ESI absoluter Pfad | EAX Handle |
| `ob_init` | keine | EAX 0 |

## Lebensdauer und Struktur

Ein 48-Byte-Objekt enthält Typ (Offset 0), Referenzzähler (4), Handle-Zähler (8), Elternzeiger (12) und einen 32-Byte-Namenspuffer (16). Maximal 32 Objekte inklusive Wurzel und vier Startverzeichnissen, maximal 64 Handles. Der Heap liefert die Objektblöcke; eine statische Registry prüft Objektzeiger. Referenzen gehören dem Erzeuger, jedem offenen Handle und jedem Namenseintrag separat. Der Aufrufer muss seine Referenzen korrekt abgeben. Ein Handle kodiert in den oberen 24 Bit die Generation, unten den Slot plus eins. Bei Generationserschöpfung wird der Slot stillgelegt. Rohe Objektzeiger haben keinen solchen Schutz gegen Wiederverwendung.

Der Namensraum beginnt mit `\\`, `\\Device`, `\\Driver`, `\\DosDevices` und `\\KernelObjects`. Namen sind case-sensitive, maximal 31 ASCII-Zeichen je Komponente, keine Leerzeichen oder Schrägstriche; nichtleere Verzeichnisse können nicht entfernt werden. Root bleibt permanent. Keine symbolischen Links oder Unicode-Namen.

## Beispiel

```nasm
mov eax,OB_EVENT
call ob_create
jc error
mov ebx,eax
call ob_insert
jc release_object
mov edi,eax
mov eax,ebx
call ob_dereference
mov eax,edi
mov edx,OB_EVENT
call ob_reference_handle
jc close_handle
call ob_dereference
close_handle:
mov eax,edi
call ob_close
```

Das Event ist nur ein typisierter Platzhalter, kein synchronisierbares Dispatcher-Objekt. Die private ABI entspricht nicht den Windows-NT-Objektstrukturen oder den tatsächlichen Ob*/Nt*-Funktionssignaturen.

## Build und Test

```sh
python build.py --stage 11
python build_iso.py --stage 11
python test_boot.py --stage 11 dist/reactos-de-stage11.iso
```

Erwartet: `OB SELFTEST OK` vor dem finalen Stage-11-Bootmarker. Der Selbsttest prüft Namenskollision, nichtleere Verzeichnisse, Typprüfung, Handle-Schließen, veraltete Handles, Unlink, Objektfreigabe und Heap-Integrität. Bei Fehler wird `OB SELFTEST ERROR` ausgegeben. Initialisierungsfehler sind fatal und werden nicht zurückgerollt. Keine User-Mode-Handles, Zugriffsmasken, ACLs, SMP, Objekt-Destruktoren oder vollständige NT-ABI. Kernelabbild unverändert 24 KiB; Größenprüfung erfolgt beim NASM-Build. Gasttests sind noch auszuführen.
