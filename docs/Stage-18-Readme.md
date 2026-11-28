---
layout: default
title: Stage 18 - Prozessadressraeume
---
# Stage 18: Prozessadressräume und User-Threads

Basis: Stage 16 Fix 1. Stage 17 (vollständige Build- und QEMU-Stabilisierung) wurde nicht abgeschlossen und ist kein Buildziel. Stage 1–16 bleiben erhalten.

![Zwei Adressräume](images/stage18-process.svg)

## Implementierung

`src/kernel/ps/process.asm` definiert zwei interne 20-Byte-Prozessdeskriptoren mit CR3, PID, TID, Zustand und Exitcode. `ps_create` reserviert eine Page Directory und kopiert die Supervisor-PDEs des Bootstrap-Adressraums. `ps_switch` aktualisiert `page_directory` und CR3. `ps_destroy` gibt nur eine nicht aktive Directory ohne User-PDE frei. Die gemeinsamen Kernel-Page-Tables werden nicht freigegeben.

`src/kernel/ps/userthread.asm` erzeugt zwei Adressräume, bildet für jeden private User-Seiten ab und schreibt unterschiedliche DWORDs an dieselbe virtuelle Stack-Adresse 0x60003000. Durch CR3-Wechsel werden beide Werte erneut gelesen. Beide User-Mappings werden anschließend freigegeben. Danach führt `ps_run` den unveränderten HELLO.EXE-Test in jedem Prozess nacheinander aus. Der Kernel-Scheduler bleibt während des User-Tests deaktiviert; es gibt keine präemptive User-Thread-Umschaltung. Die TSS wird vor dem erneuten LTR auf den verfügbaren Typ zurückgesetzt, die Testzähler werden je Lauf zurückgesetzt.

Nach beiden Exitcodes 42 wird das Bootstrap-CR3 wiederhergestellt, beide privaten Directories werden freigegeben und der PMM-Freizähler muss dem Ausgangswert entsprechen. Bei einem Fehler wird der Bootstrap-Adressraum wiederhergestellt und der Bootvorgang angehalten; vollständiges Rollback ist nicht implementiert.

## Grenzen

Zwei statische interne Deskriptoren, keine NT-EPROCESS/ETHREAD-ABI, keine Object-Manager-Integration, keine dynamischen Prozess-Handles, keine allgemeine Prozess-Erzeugung, keine konkurrierende Änderung geteilter Kernel-PDEs. Nur vertrauenswürdige Testanwendungen. Ring-3-Fehlerbehandlung und private Systemdienste aus Stage 16 bleiben bestehen. Die Isolationsprobe erfolgt im Kernel mittels CR3-Wechsel, die beiden Ring-3-Läufe prüfen zusätzlich den bisherigen CPU-Speicherschutz. Es gibt noch keine gleichzeitige Ausführung zweier User-Threads.

Das 32-KiB-Kernelbudget, Bootlayout und die sichtbaren Testdateien aus Fix 1 bleiben unverändert.

## Build und Test

```sh
python build.py --stage 18
python build_iso.py --stage 18
python test_boot.py --stage 18 dist/reactos-de-stage18.iso
python -m unittest test_fat test_pe test_sys test_exe test_export_fixtures
```

Erwartet: zweimal `USER SELFTEST OK`, danach `PS SELFTEST OK` und `ReactOS DE Stage 18: PMM SELFTEST OK`. QEMU prüft Text und VESA sowie die bisherigen GP/PF-Testvarianten. NASM, QEMU und xorriso waren beim Erstellen nicht verfügbar; Gasttests und Kernelbudget sind unbestätigt.
