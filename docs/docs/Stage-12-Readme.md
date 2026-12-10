---
layout: default
title: Stage 12 - I/O Manager
---
# Stage 12 - I/O Manager

![I/O Manager](images/stage12-io.svg)

Private IA-32-Kernel-ABI, kein binaerkompatibles WDM. Der Object Manager verwaltet die Namen `\Driver\DemoDriver` und `\Device\DemoDevice`. Der I/O Manager haelt eigene Referenzen und verwaltet je acht Treiber, Geraete und IRPs. Die Rueckgabe CF signalisiert API-Fehler, EAX das Ergebnis. Alle anderen allgemeinen Register bleiben erhalten.

| Routine | Eingabe | Ergebnis |
|---|---|---|
| io_create_driver | ESI Name, EDX Callback | EAX Treiber |
| io_create_device | EAX Treiber, ESI Name | EAX Geraet |
| io_delete_driver | EAX Treiber | CF |
| io_delete_device | EAX Geraet | CF |
| io_allocate_irp | EAX Major, EDI Puffer, ECX Laenge | EAX IRP |
| io_call_driver | EAX Geraet, EDX IRP | EAX NTSTATUS |
| io_complete_request | EAX IRP, EDX Status, EBX Byteanzahl | CF |
| io_free_irp | EAX IRP | CF |

Der Callback erhaelt EAX Geraet und EDX IRP. Er muss synchron abschliessen und darf nicht blockieren. Der I/O Manager arbeitet mit deaktivierten maskierbaren Interrupts und stellt den vorherigen Zustand wieder her. Kein Pending, keine verschachtelten Aufrufe, keine Filtertreiber. Der Puffer muss vom vertrauenswuerdigen Kernelaufrufer bereitgestellt werden. Manager-Objekte duerfen nicht direkt ueber ob_unlink oder ob_dereference entfernt werden; die Erzeugungsroutinen liefern geliehene Manager-Zeiger. Zusaetzliche explizit erworbene Objektreferenzen sind wie gewohnt freizugeben. IRP-Zeiger sind nur bis zur Freigabe gueltig; keine Generationspruefung fuer rohe Zeiger.

Der virtuelle Treiber unterstuetzt CREATE, CLOSE, CLEANUP und READ (DWORD 0x12345678). WRITE und andere Anforderungen liefern STATUS_INVALID_DEVICE_REQUEST. Zu kleine Lesepuffer liefern STATUS_BUFFER_TOO_SMALL. Der Starttest prueft Namensaufloesung, Treiberloeschsperre, Lesen, Byteanzahl, doppelte Completion, doppelte IRP-Freigabe, Fehlerstatus, Objektanzahl und Heap-Integritaet. Bei Fehler stoppt der Kernel; kein allgemeines Rollback des Selbsttests.

```sh
python build.py --stage 12
python build_iso.py --stage 12
python test_boot.py --stage 12 dist/reactos-de-stage12.iso
```

Erwartet: `IO SELFTEST OK`. NASM-/QEMU-Ausfuehrung ist noch zu bestaetigen. Kernelbudget weiterhin 24 KiB. Stage 1-11 bleiben separat baubar. Naechster Schritt: NT-ABI und Export-Registry, dann PE-Treiberintegration.
