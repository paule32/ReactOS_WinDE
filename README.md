# ReactOS DE

Experimentelles IA-32-Betriebssystem in NASM mit langfristigem Ziel der Windows-XP-Treiberkompatibilität.

## Dokumentation

- [GitHub Pages – veröffentlichte Website öffnen](../../deployments/github-pages) (im Deployment auf **View deployment** klicken)
- [Stage 11 – Object Manager](docs/Stage-11-Readme.md)
- [Stage 10 – Hardware Abstraction Layer](docs/Stage-10-Readme.md)
- [Stage 9 - PE32-Loader](docs/Stage-9-Readme.md)
- [Stage 8 - Datentraeger und FAT](docs/Stage-8-Readme.md)
- [Stage 7 - Praeemptives Multitasking](docs/Stage-7-Readme.md)
- [Stage 6 - Kernel-Heap und Speicherpools](docs/Stage-6-Readme.md)
- [Stage 5 - Virtuelle Speicherverwaltung](docs/Stage-5-Readme.md)
- [Stage 4 - Hardware-Interrupts](docs/Stage-4-Readme.md)
- [Stage 3 - IDT und CPU-Ausnahmen](docs/Stage-3-Readme.md)
- [Stage 2 - Kernel und PMM](docs/Stage-2-Readme.md)
- [Stage 1 – Dokumentation im Repository](docs/Stage-1-Readme.md)
- [Alle Releases](../../releases)
- [Aktuelles Release mit ISO-Download](../../releases/latest)

Die direkte Pages-Adresse wird unter **Settings → Pages** angezeigt und lautet bei einem normalen Projekt `https://OWNER.github.io/REPOSITORY/`. Da der Repository-Name und Eigentümer noch nicht bekannt sind, führt der obere Link relativ zur GitHub-Pages-Deployment-Übersicht.

## GitHub einrichten

1. Dateien einschließlich `.github` in das Repository übernehmen.
2. Unter **Settings → Pages → Build and deployment → Source** die Option **GitHub Actions** wählen.
3. Unter **Actions** die Workflows `GitHub Pages` und `Stage 1 and 2 ISO Release` bei Bedarf manuell ausführen. Beide laufen auch bei Pushes auf den Standardbranch.
4. Unter **Releases** steht nach erfolgreichem Build das ISO samt SHA-256-Prüfsumme bereit.

## Quellcode

Die NASM-Quelldateien liegen unter `src/`: `src/boot.asm`, `src/loader.asm`, `src/kernel/kernel.asm` und `src/kernel/mm/pmm.asm`. Die Buildskripte bleiben im Projektstamm.

## Lokal bauen (Linux / MSYS2 mit NASM und xorriso)

```sh
python build.py
python build_iso.py
```

Das ISO verwendet El-Torito-Diskettenemulation (1,44 MB), damit der bestehende CHS-Bootsektor unverändert funktioniert. Kein UEFI- oder USB-Hybrid-ISO.

```sh
qemu-system-i386 -m 64 -vga std -cdrom dist/reactos-de-stage11.iso -boot d
```

## Buildnummern

Der Release-Workflow verwendet `github.run_number` (beginnend bei 1 für diesen Workflow). Tags: `#build_1`, `#build_2`, … . Fehlgeschlagene Läufe können Nummernlücken erzeugen. Wiederholungen desselben Laufs behalten ihre Nummer; vorhandene Releases werden nicht überschrieben.

Stage 1 bleibt mit `python build.py --stage 1` und `python build_iso.py --stage 1` baubar. Stage 2 bleibt mit `--stage 2` baubar. Stage 3 bleibt mit `--stage 3` baubar. Stage 4 bleibt mit `--stage 4` baubar. Stage 5 bleibt mit `--stage 5` baubar. Stage 6 bleibt mit `--stage 6` baubar. Stage 7 bleibt mit `--stage 7` baubar. Stage 8 bleibt mit `--stage 8` baubar. Stage 9 bleibt mit `--stage 9` baubar. Stage 10 bleibt mit `--stage 10` baubar. Stage 11 ist Standard. CI testet Stage 2 bis 11 in QEMU; echte Hardware bleibt gesondert zu prüfen.

Stage 6: 64-KiB-Kernel-Heap, 16-Byte-Ausrichtung, `kmalloc`, `kfree`, `krealloc`, `kcalloc`, Heap-Pruefung und vorlaeufige NT-Pool-Adapter.

Stage 7: Round-Robin-Scheduler, Kernel-Threads, IRQ0-Kontextwechsel, Sleep und Stack-Reaping.

Stage 8: eingebettetes FAT12-Testvolume, ATA-PIO-Lesezugriff, FAT12/16/32 und VFS. Nur lesend, siehe Stage-8-Dokumentation.

Stage 9: experimenteller PE32-Loader für eigene vertrauenswürdige IA-32-Testmodule, Section-Mapping, HIGHLOW-Basisrelokationen, eingeschränkte Import-/Exportauflösung und PE-Selbsttest. Keine Windows-Treiberkompatibilität oder User-Mode-Ausführung. Siehe [Stage 9](docs/Stage-9-Readme.md).

Stage 10: PCI-Inventar, BAR-Rohwerte, CMOS/RTC, Port-I/O und vorläufiges `HalGetBusData`. Siehe [Stage 10](docs/Stage-10-Readme.md).

Stage 11: typisierte Kernelobjekte, Referenzen, generationengeschützte Handles und ASCII-Namensraum. Siehe [Stage 11](docs/Stage-11-Readme.md).
