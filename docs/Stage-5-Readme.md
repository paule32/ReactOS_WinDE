---
layout: default
title: Stage 5 – Virtual Memory Manager
---

# Stage 5 – Virtual Memory Manager

Basis: Stage 4. NASM, IA-32 ab 80386, klassisches BIOS. Der Kernel bleibt bei 0x10000 und 8 KiB. Der PMM bleibt unverändert; die neuen Paging-Strukturen werden aus seinen freien Seiten allokiert.

![Paging-Architektur](images/stage5-paging.svg)

## Adressübersetzung

32-Bit-Paging ohne PAE oder PSE: 1024 PDEs, je 1024 PTEs, 4 KiB pro Seite. CR3 enthält die physische Adresse des Page Directory; CR0.PG aktiviert die Übersetzung. Alle Einträge sind supervisor-only und schreibbar. CR3-Neuladen leert den TLB auch auf 80386.

| Virtueller Bereich | Verwendung |
|---|---|
| 0x00000000–0x00000FFF | Nicht präsent (Nullseite) |
| 0x00001000–0x0FFFFFFF | Identity Mapping einschließlich Kernel, Stack, VGA, PMM und Tabellen |
| 0x40000000 | Temporärer Alias für den Selbsttest, danach nicht präsent |
| VESA-LFB | Zusätzlich vollständiges Identity Mapping oberhalb 256 MiB, falls nötig |

Die Identity Map bildet auch physische Lücken ab; nur E820/PMM entscheidet über tatsächlich nutzbaren RAM. Keine Zugriffe auf solche Lücken. Eine Kollision des Testalias mit einem bestehenden Mapping wird als Initialisierungsfehler behandelt. 64 Seitentabellen für die Identity Map plus Verzeichnis benötigen 260 KiB; zusätzliche Tabellen für VESA und Testalias kommen hinzu.

## Funktionen

- `vmm_init`: Verzeichnis und Tabellen allokieren, Framebuffer abbilden, Paging aktivieren.
- `map_page`: EAX = ausgerichtete virtuelle Adresse, EDX = physische Adresse; CF bei Fehler; keine Überschreibung vorhandener Einträge.
- `unmap_page`: EAX = virtuelle Adresse; EDX = physische Seite bei Erfolg; CF bei Fehler. Keine automatische physische Freigabe.
- `paging_flush`: CR3 erneut laden.
- `vmm_selftest`: Alias in beiden Richtungen prüfen, Mapping entfernen, Datenseite freigeben, realen #PF auslösen und kontrolliert zurückkehren.
- `pagefault_probe_handler`: nur den exakt erwarteten Testzugriff (EIP, CR2, Fehlercode und Armed-Flag) fortsetzen. Sonstige #PF führen zur STOP-Anzeige.

Die Routinen setzen serialisierte Aufrufe voraus. Die Bootstrap-Identity-Map und der Framebuffer dürfen nicht entfernt werden. Leere Seitentabellen werden noch nicht zurückgegeben. Es gibt keinen User Mode, keine Prozessadressräume, keine Nachfrageallokation, keinen Seitentausch und keine NT-Speicherschutz-API. Teilweise fehlgeschlagene Initialisierungen halten das System an; Rollback fehlt.

## Bauen und testen

```sh
python build.py --stage 5
python build_iso.py --stage 5
python test_boot.py --stage 5 dist/reactos-de-stage5.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

Separater fataler Page-Fault-Test:

```sh
python build.py --stage 5 --test-pagefault
python build_iso.py --stage 5 --test-pagefault
python test_boot.py --stage 5 --expect-pagefault dist/reactos-de-stage5-pagefault.iso --qemu /ucrt64/bin/qemu-system-i386.exe
```

Erwartet: `VMM SELFTEST OK`, danach im Fehlerabbild `STOP: VECTOR=0x0000000E ERROR=0x00000000` und `CR2=0x40000000`. Im Normalabbild folgt IRQ0 und der PMM-Erfolgsmarker. Die bisherigen GP-Tests bleiben erhalten. CI testet Text und Grafik, veröffentlicht nur normale ISO-Dateien mit fortlaufenden Build-Tags. Stage 1–4 bleiben auswählbar.

## Status

Quellcode implementiert; NASM, xorriso und QEMU waren lokal nicht verfügbar. Python-Syntax und Archiv werden geprüft. Keine behaupteten Laufzeitergebnisse. Nächste Stage: Kernel Heap mit virtuellen Speicherbereichen.
