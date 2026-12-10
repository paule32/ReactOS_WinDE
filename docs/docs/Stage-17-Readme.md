---
layout: default
title: Stage 17 - Stabilisierung
---
# Stage 17 – Build-Stabilisierung

Nachgeholt auf Basis von Stage 18, ohne dessen Prozessverwaltung zu entfernen. Stage 17 verwendet funktional den Stage-16-Kernel mit Testdateiexport. Stage 18 bleibt Standard.

![Regressionstest](images/stage17-regression.svg)

## Tests

`python regression.py --host-only` führt die Python-Tests aus. `python regression.py` benötigt NASM, xorriso und QEMU. `--stages 17 18` beschränkt die Matrix, `--qemu /ucrt64/bin/qemu-system-i386.exe` wählt QEMU unter MSYS2. Die Matrix enthält Normalstarts aller Stages, GP ab Stage 3, PF ab Stage 5 sowie FAT12/16/32-ATA-Tests in Stage 8. Jeder Gasttest prüft Text und VESA. Stage 1 hat hierfür einen neuen Debugmarker.

Build-, ISO- und Bootprotokolle sowie JSON-Ergebnisse werden in `dist/regression/` gespeichert. Fehlende Werkzeuge führen zu Exitcode 2, Fehler zu Exitcode 1. Host-only ist keine Gastvalidierung. Der Release-Workflow verlangt die Matrix und archiviert Diagnosen auch bei Fehlern. Nur reguläre Release-ISOs werden in SHA256SUMS.txt aufgenommen.

## Grenzen

In der Entwicklungsumgebung fehlen NASM, QEMU und xorriso. Kein bestätigter Kernelbuild, ISO-Build oder Gaststart. Stage 17 ist daher eine Testinfrastruktur und keine abgeschlossene Stabilisierung. Die bisherige Windows-Kompatibilität ändert sich nicht.
