---
layout: default
title: Stage 6 – Kernel-Heap und Speicherpools
---

# Stage 6 – Kernel-Heap und Speicherpools

Auf Grundlage von Stage 5 entsteht ein nicht auslagerbarer Kernel-Heap in NASM (IA-32, Ring 0, 80386-Befehlssatz). PMM und VMM bleiben getrennte Schichten. Stage 1–5 bleiben separate Buildziele.

![Kernel-Heap und Speicherverwaltung](images/stage6-heap.svg)

## Speicherlayout

| Bereich | Funktion |
| --- | --- |
| `0x10000–0x13FFF` | Kernelabbild, 16 KiB (nur Stage 6) |
| `0x16000–0x17FFF` | PMM-Belegungsbitmap |
| `0x18000–0x19FFF` | PMM-Eigentümerbitmap |
| `0x50000000–0x5000FFFF` | Virtueller Kernel-Heap, 64 KiB |

Der Bootloader liest für Stage 6 die 32 Kernel-Sektoren LBA 17–48. Die älteren Stages lesen unverändert 16 Kernel-Sektoren. Die PMM-Prüfung validiert die verschobenen Bitmaps anhand der E820-Karte. Der Heap fordert 16 physische Seiten an und bildet sie über den VMM zusammenhängend ab. Physische Kontiguität ist nicht erforderlich. Eine weitere Seitentabelle kann 4 KiB beanspruchen. Der Heap besitzt keine automatische Erweiterung oder Rückgabe leerer Seiten an den PMM. Bei einem Initialisierungsfehler werden bereits abgebildete Nutzseiten zurückgegeben; leere Seitentabellen bleiben wie in Stage 5 bestehen.

## Blockstruktur

Jeder Block beginnt mit einem 16-Byte-Header aus vier DWORDs: Gesamtgröße inklusive Header, Status-Magic (`FREE` oder `USED`), angeforderte Nutzgröße und Pool-Tag. Nutzadressen sind 16-Byte-ausgerichtet. First-fit-Suche, Aufteilung ab 32 Byte Restgröße und Zusammenführung benachbarter freier Blöcke vermindern Fragmentierung. Maximal sind bei leerem Heap 65.520 Nutzbytes in einer einzelnen Allokation möglich.

## Schnittstellen

Interne Register-ABI: CF=1 signalisiert Fehler, CF=0 Erfolg. EAX enthält das Ergebnis bei Allokationen; Fehler liefern EAX=0. Die Allokationsfunktionen und Freigabe erhalten die übrigen allgemeinen Register. `heap_init` muss vor Freigabe von Hardware-IRQs aufgerufen werden. Die anderen Heap-Operationen sichern EFLAGS und sperren maskierbare Interrupts während des Zugriffs.

| Funktion | Eingabe | Ergebnis |
| --- | --- | --- |
| `heap_init` | keine | Initialisierung |
| `kmalloc` | EAX = Bytes | EAX = Zeiger |
| `kfree` | EAX = Zeiger | EAX = 0; NULL erlaubt |
| `kcalloc` | EAX = Anzahl, ECX = Elementgröße | Nullinitialisierter Speicher; Überlauf erkannt |
| `krealloc` | EAX = Zeiger, ECX = neue Größe | EAX = Zeiger; bei OOM bleibt alter Block erhalten |
| `heap_validate` | keine | CF = Integritätsfehler |
| `heap_stats` | EAX = gültiger 16-Byte-Ausgabepuffer | vier DWORDs: freie Nutzbytes, belegte angeforderte Bytes, größter freier Block, Blockanzahl |

Allokationen der Größe null schlagen fehl. `krealloc(NULL,n)` entspricht `kmalloc(n)`; `krealloc(p,0)` gibt einen gültigen Block frei. Verkleinern reduziert die angeforderte Größe, gibt aber keinen Teilblock frei. Vergrößern reserviert einen neuen Block und kopiert die bisherigen Nutzdaten. `kmalloc` garantiert keine Nullinitialisierung; `kcalloc` schon. Die Validierung erkennt strukturelle Inkonsistenzen, ungültige Zeiger und doppelte Freigaben, ist jedoch kein vollständiger Schutz vor beliebiger Speicherbeschädigung.

```nasm
mov eax, 128
call kmalloc
jc memory_error
mov ebx, eax
mov dword [ebx], 0x12345678
mov eax, ebx
call kfree
jc memory_error
```

## NT-artige Pool-Adapter

`pool.asm` implementiert vorläufige x86-stdcall-Einstiegspunkte `ExAllocatePoolWithTag(PoolType, NumberOfBytes, Tag)` und `ExFreePoolWithTag(Pointer, Tag)`. Nur `NonPagedPool = 0` wird akzeptiert. Die Freigabe prüft den Tag exakt. CF ist eine interne Erweiterung, kein Windows-API-Vertrag. Es gibt noch keine PE-Exports, IRQL-Verwaltung, paged pools, Quotas, SMP-Sperren oder vollständige NT-ABI-Kompatibilität. Windows-XP-Treiber können damit noch nicht geladen werden.

```nasm
push dword 0x54736554 ; Tag TesT (Little Endian)
push dword 128
push dword 0
call ExAllocatePoolWithTag
jc memory_error
push dword 0x54736554
push eax
call ExFreePoolWithTag
jc memory_error
```

## Selbsttests und Build

`heaptest.asm` prüft Ausrichtung, getrennte Blöcke, Nullinitialisierung, Datenübernahme beim Vergrößern, Verkleinern, ungültige und doppelte Freigabe, Multiplikationsüberlauf, Pool-Tag-Prüfung, Speichererschöpfung und vollständige Zusammenführung. Erwarteter Marker: `HEAP SELFTEST OK`. Bei Fehler wird `HEAP SELFTEST ERROR` ausgegeben und der Kernel angehalten. Die bisherigen IDT-, PMM-, VMM- und IRQ0-Tests bleiben erhalten.

```sh
python build.py --stage 6
python build_iso.py --stage 6
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 64 -vga std -cdrom dist/reactos-de-stage6.iso -boot d -no-reboot -no-shutdown -debugcon stdio
python test_boot.py --stage 6 dist/reactos-de-stage6.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

Die separaten Fehlerabbilder werden mit `--test-fault` bzw. `--test-pagefault` in beiden Buildskripten erzeugt. `test_boot.py` akzeptiert `--expect-fault` bzw. `--expect-pagefault`. Der Release-Workflow erzeugt Stage 1–6, testet Stage 2–6 und veröffentlicht nur nach Erfolg die regulären ISO-Dateien mit SHA-256-Prüfsummen unter `#build_<nummer>`. Die Workflow-Identität bleibt erhalten. GitHub Pages nutzt weiterhin `docs/`.

## Status und Ausblick

Quellcode implementiert; NASM-, ISO- und QEMU-Tests in der Erstellungsumgebung noch nicht ausgeführt. Die Heap-Operationen sind auf einen Prozessor beschränkt; NMI, SMP und beliebige Aufrufe aus Interrupt-Kontext sind nicht unterstützt. Stage 7 soll Thread-Kontexte, Scheduler, Kernel-Stacks und Kontextwechsel ergänzen. Ein separater, ausreichend großer Kernel-Stack pro Thread und geeignete Synchronisation sind dafür erforderlich.
