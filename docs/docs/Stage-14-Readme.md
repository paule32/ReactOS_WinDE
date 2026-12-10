---
layout: default
title: Stage 14 - SYS-Testtreiber
---
# Stage 14 - Vorstufe des Windows Driver Model

Basis: Stage 13 Fix 1; die zentrale Definition von `vmm_error` bleibt erhalten.

![SYS-Ladepfad](images/stage14-wdm.svg)

Der FAT12-RAM-Datentraeger enthaelt nun HELLO.TXT, DEMO.DLL und DEMO.SYS. Der neue Treiber wird separat aus NASM-Code erzeugt und als PE32-Datei verpackt. Er hat zwei Importdeskriptoren und drei benannte Importe (DemoAddOne, RedeCompleteIrp, READ_PORT_UCHAR). Die private Completion-Bruecke verwendet stdcall und ruft die vorhandene interne IRP-Routine auf.

Der Loader akzeptiert maximal acht nichtleere Deskriptoren und 32 benannte Imports pro Deskriptor, mit separaten ILT/IAT und Nullterminierung. Ordinals, gebundene Imports und beliebige DLL-Abhaengigkeiten fehlen. Nur die bekannten vertrauenswuerdigen Fixtures sind vorgesehen.

## Ablauf

- DEMO.SYS laden, Sections kopieren und fuenf HIGHLOW-Fixups anwenden.
- DriverEntry(context, RegistryPath) aufrufen; privater Kontext enthaelt Dispatch- und Unload-Zeiger. RegistryPath ist ein leerer Stringdeskriptor.
- Kernel registriert WdmDemo und WdmDemo0, sendet ein READ-IRP und prueft 0x57444D31 und vier uebertragene Bytes.
- IRP freigeben, Geraet und Treiber entfernen, DriverUnload aufrufen, Image freigeben und Heap-/Objektstatistik vergleichen.

Die privaten Strukturen sind NICHT die originalen Windows-XP DRIVER_OBJECT-, DEVICE_OBJECT- oder IRP-Strukturen. Es gibt noch keine WDM-Binaerkompatibilitaet, keine asynchronen Anforderungen, keine PnP-/Power-IRPs. Fehler im Boot-Selbsttest fuehren zum Halt; kein vollstaendiges Rollback. Das Kernelbudget bleibt 24 KiB; der NASM-Build muss es bestaetigen.

## Build und Test

```sh
python build.py --stage 14
python build_iso.py --stage 14
python -m unittest test_fat test_pe test_sys
python test_boot.py --stage 14 dist/reactos-de-stage14.iso
```

Erwarteter zusaetzlicher Debug-Marker: `WDM SELFTEST OK`. NASM/QEMU/xorriso waren bei der Erstellung nicht verfuegbar. Hosttests pruefen nur die Abbildstruktur, nicht die Ausfuehrung des Kernels. GitHub CI prueft Text- und Grafikmodus sowie Fehlerabbilder vor dem Release.
