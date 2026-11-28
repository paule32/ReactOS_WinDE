---
layout: default
title: Stage 9 – PE32-Loader
---

# Stage 9 – PE32-Loader

Auf Basis von Stage 8. Der experimentelle Loader lädt eigene, vertrauenswürdige IA-32-PE32-Testmodule aus dem FAT12-RAM-Datenträger. Alle älteren Buildziele bleiben erhalten. Es handelt sich ausdrücklich nicht um einen allgemeinen Windows-Programm- oder Treiber-Loader.

![PE32-Ladepfad](images/stage9-pe.svg)

## Module

| Datei | Aufgabe |
| --- | --- |
| `src/include/pe32.inc` | Größenlimits und Dateipuffer |
| `src/kernel/ldr/pe32.asm` | Headerprüfung, Image-Allokation, Lade- und Freigabeoperationen |
| `src/kernel/ldr/sections.asm` | Kopieren von Headern und Sektionen, nullinitialisierter Rest |
| `src/kernel/ldr/reloc.asm` | Basisrelokationen ABSOLUTE und HIGHLOW |
| `src/kernel/ldr/imports.asm` | Ein benannter Import, statische Allowlist |
| `src/kernel/ldr/exports.asm` | Ein benannter Export auf validierten Einstiegspunkt |
| `src/kernel/ldr/petest.asm` | Kernel-Selbsttest |
| `src/tests/pe_demo.asm` | NASM-Maschinencode für DEMO.DLL |
| `make_pe.py` | Reproduzierbarer PE32-Fixture-Generator |
| `test_pe.py` | Host-Tests für PE-Struktur, Relokationen und FAT-Einbettung |

## Bootmedium

Das El-Torito-Diskettenemulationsabbild bleibt 1.474.560 Bytes groß. Nur Stage 9 vergrößert den Kernel auf 24 KiB; Stage 8 und ältere behalten ihre bisherigen Sektoren.

| LBA | Inhalt |
| --- | --- |
| 0 | BIOS-Bootsektor |
| 1–16 | Bootloader, 8 KiB |
| 17–64 | Kernel, 24 KiB |
| 65–128 | FAT12-RAM-Volume, 32 KiB |
| ab 129 | Frei |

| Physische Adresse | Zweck |
| --- | --- |
| 0x10000–0x15FFF | Kernel |
| 0x16000–0x17FFF | PMM-Belegungs-Bitmap |
| 0x18000–0x19FFF | PMM-Eigentümer-Bitmap |
| 0x20000–0x27FFF | FAT12-Volume |
| 0x28000–0x285FF | FAT-Puffer |
| 0x28800–0x28ABB | FAT-Dateiselbsttest |
| 0x29000–0x29FFF | PE-Dateipuffer |

Der Kernel endet unmittelbar vor der ersten Bitmap; die PMM-Implementierung muss dafür nicht verändert werden. Die PE-Image-Allokation erfolgt über den 64-KiB-Kernel-Heap. Es wird ein zusätzlicher Ausrichtungsbereich von 4.095 Bytes reserviert; der Image-Zeiger wird auf eine 4-KiB-Grenze aufgerundet. Beim Entladen wird der ursprüngliche Heap-Zeiger freigegeben.

## Unterstütztes PE-Profil

| Eigenschaft | Stage 9 |
| --- | --- |
| CPU / Format | i386 (`0x014C`), PE32 (`0x010B`) |
| Maximaler Dateipuffer | 4 KiB |
| Image-Größe | 8–16 KiB, Vielfaches von 4 KiB |
| Anzahl Sektionen | 1–8, aufsteigend, ohne virtuelle Überlappungen |
| SectionAlignment / FileAlignment | 4096 / 512 |
| Optional Header | 224 Bytes, 16 Data Directories |
| Relokationen | ABSOLUTE (0), HIGHLOW (3) |
| Imports | Optional ein Deskriptor mit einem Namen; keine Ordinals |
| Import-Allowlist | `ntoskrnl.exe!DemoAddOne` (synthetische Testfunktion) |
| Exports | Optional ein Name, der auf den validierten Einstiegspunkt verweist |
| Parallele Images | Eines |
| Ausführung | Ring 0, nur eigener Testcode, keine Isolation |

Nicht verwendete Data Directories müssen null sein. Ressourcen, TLS, Delay Imports, Forwarder, Import-Ordinals und PE32+ werden nicht unterstützt. Importnamen werden exakt verglichen. Die Section-Daten werden anhand der Dateioffsets kopiert, uninitialisierte Image-Bereiche bleiben null. Die Speicherbereiche sind momentan schreibbare Supervisor-Seiten, keine getrennten Section-Schutzrechte. Der Parser besitzt Bereichsprüfungen, ist aber keine gehärtete Sicherheitsgrenze für fremde Binärdateien.

## Schnittstellen

Interne Registerkonvention, CF=1 bei Fehlern. Soweit nicht ausdrücklich anders angegeben sind GPR flüchtig. Eingabe- und Ausgabepuffer müssen gültig sein. Die statischen Loader-Daten sind nicht reentrant; Aufrufe müssen serialisiert erfolgen. Der ursprüngliche PE-Dateipuffer muss bis zum Entladen unverändert und erreichbar bleiben. `pe_validate` dient primär der internen Ladevorbereitung und darf nicht bei bereits geladenem Image verwendet werden.

| Funktion | Parameter / Ergebnis |
| --- | --- |
| `pe_validate` | ESI=Datei, ECX=Länge |
| `pe_load` | ESI=Datei, ECX=Länge; EAX=Einstiegspunkt |
| `pe_map_sections` | Interner Kopiervorgang nach Prüfung und Allokation |
| `pe_relocate` | Interner Relokationsschritt |
| `pe_resolve_imports` | Interne Import-Auflösung |
| `pe_find_export` | ESI=ASCIIZ-Name; EAX=Adresse |
| `pe_get_entrypoint` | EAX=Adresse des Einstiegspunkts |
| `pe_unload` | Gibt Image-Allokation frei; gespeicherte Funktionszeiger sind danach ungültig |

Beispiel für das eigene, vertrauenswürdige Testmodul:

```nasm
mov esi, PE_FILE
mov ecx, [pe_test_len]
call pe_load
jc error
mov esi, pe_export_name
call pe_find_export
jc unload_error
call eax
cmp eax, 42
jne unload_error
call pe_unload
jc error
```

## DEMO.DLL

Die Datei enthält zwei Sektionen, `.text` und `.data`. Die bevorzugte ImageBase lautet 0x00400000, die Entry-RVA 0x1000 und SizeOfImage 0x3000. Der Loader verschiebt absolute 32-Bit-Operanden um die Differenz zwischen tatsächlicher und bevorzugter Basis. Die Import Address Table wird auf die interne synthetische `stdcall`-Funktion `DemoAddOne` gesetzt.

```nasm
bits 32
org 0x401000
mov eax,[0x402000]
push eax
call [0x402050]
ret
```

Die Daten enthalten die Zahl 41; die Testfunktion erhöht sie auf 42. Das Modul wird als PE32-DLL verpackt, aber sein privater Einstiegspunkt ist **kein DllMain**. Die Dateiendung bedeutet nicht, dass die Windows-DLL-ABI bereits implementiert ist.

## Selbsttests

Der Kernel liest DEMO.DLL aus dem eingebetteten FAT12-Volume nach dem bisherigen Dateisystemtest. Er weist einen abgeschnittenen Header, eine ungültige MZ-Signatur, einen unbekannten Import und einen unzulässigen Relokationstyp ab. Anschließend lädt er das unveränderte Image, sucht einen fehlenden und den vorhandenen Export, ruft den privaten Test-Einstieg auf und prüft EAX=42. Abschließend werden die Image-Allokation freigegeben, die Heap-Struktur validiert und vier Heap-Statistikwerte vor und nach dem Test verglichen.

Erwartete Debug-Ausgabe (kein gemessener Gastlauf):

```text
IDT SELFTEST OK
VIDEO=TEXT VMM SELFTEST OK
HEAP SELFTEST OK
IRQ0 SELFTEST OK
SCHED SELFTEST OK
RAM FAT12 OK
FS SELFTEST OK
PE SELFTEST OK
ReactOS DE Stage 9: PMM SELFTEST OK
```

Der Grafikmodus behält die bisherige grüne Statusanzeige bei Erfolg, rot bei Initialisierungsfehlern und blau bei fatalen CPU-Ausnahmen.

## Bauen und starten

```sh
python build.py --stage 9
python build_iso.py --stage 9
```

Stage 9 ist auch ohne `--stage` das Standardziel. `build.py` assembliert zusätzlich `src/tests/pe_demo.asm`, prüft dessen erwartete Instruktionsbytes und baut das PE-Fixture in die FAT12-Datei ein. Für einen unabhängigen Host-Test kann `make_pe.py` die Referenzbytes verwenden; dieser Weg ersetzt keinen NASM-Test.

```sh
python test_fat.py
python test_pe.py
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 64 -vga std \
  -cdrom dist/reactos-de-stage9.iso -boot d -no-reboot -no-shutdown -debugcon stdio
python test_boot.py --stage 9 dist/reactos-de-stage9.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

Die absichtlich fehlerhaften Varianten `--test-fault` und `--test-pagefault` bleiben verfügbar; `test_boot.py` unterstützt die zugehörigen `--expect-fault` und `--expect-pagefault`-Optionen. Diese Fehler treten vor der PE-Initialisierung auf.

## GitHub und Prüfstatus

Der bisherige Release-Workflow erzeugt Stage 1–9, testet Stage 9 in beiden Videomodi und veröffentlicht die regulären ISO-Abbilder erst nach den vorgesehenen Tests. Tags bleiben `#build_<nummer>` auf Basis der bestehenden Workflow-Run-Nummer. Fehlerabbilder werden nicht veröffentlicht. GitHub Pages enthält diese Seite und die zugehörige SVG-Datei.

Host-Prüfungen: Python-FAT- und PE-Tests erfolgreich, `file` und `objdump` erkennen die erzeugte PE32-Datei. NASM, QEMU und xorriso standen bei der Erstellung nicht zur Verfügung. Gast-Kompilierung, ISO-Build und Laufzeittests sind deshalb noch offen. Das Image darf nur mit eigenen vertrauenswürdigen Modulen verwendet werden; kein Laden fremder EXE-, DLL- oder SYS-Dateien.

## Ausblick auf Stage 10

Ausbau der Hardware Abstraction Layer: einheitliche Port-I/O-Funktionen, PCI-Konfigurationsraum, Geräteerkennung, Hardware-Ressourcen und weitere NT-artige HAL-Schnittstellen. Später folgen Object Manager, I/O Manager, DriverEntry, DRIVER_OBJECT, DEVICE_OBJECT und IRPs. Erst mit diesen Komponenten lässt sich die Kompatibilität zu ausgewählten Windows-XP-Treibern schrittweise untersuchen.
