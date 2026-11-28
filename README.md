# ReactOS DE

Experimentelles IA-32-Betriebssystem in NASM mit langfristigem Ziel der Windows-XP-Treiberkompatibilität.

## Dokumentation

- [GitHub Pages – veröffentlichte Website öffnen](../../deployments/github-pages) (im Deployment auf **View deployment** klicken)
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
qemu-system-i386 -m 64 -vga std -cdrom dist/reactos-de-stage3.iso -boot d
```

## Buildnummern

Der Release-Workflow verwendet `github.run_number` (beginnend bei 1 für diesen Workflow). Tags: `#build_1`, `#build_2`, … . Fehlgeschlagene Läufe können Nummernlücken erzeugen. Wiederholungen desselben Laufs behalten ihre Nummer; vorhandene Releases werden nicht überschrieben.

Stage 1 bleibt mit `python build.py --stage 1` und `python build_iso.py --stage 1` baubar. Stage 2 bleibt mit `--stage 2` baubar. Stage 3 ist Standard. CI testet Stage 2 und 3 in QEMU; echte Hardware bleibt gesondert zu prüfen.
