# Stage 30 Fix 14 – Referenznahe Amiga-Workbench mit Amiga-Mauscursor

Basis: **Stage 30 Fix 13**.

Der bestehende Bootpfad für Ziel **Amiga** bleibt erhalten: zuerst das
Amiga-Bootbild, danach eine Wartezeit von **300 PIT-Ticks (100 Hz ≈ 3 Sekunden)**,
anschließend die Darstellung der Workbench.

## Änderungen

### 1. Workbench näher am Referenzbild

Die Workbench-Zeichnung in `src/kernel/wm/workbench30.asm` wurde auf Basis des
hochgeladenen Referenzbilds überarbeitet:

- blauer Amiga-Hintergrund
- weiße obere Statusleiste mit klassischer Speicheranzeige
- rechte Desktop-Icons für **RAM DISK** und **Workbench 1.3**
- geöffnetes Fenster **Workbench 1.3**
- darunter das Fenster **Prefs**
- Drawer-/Prefs-/Trashcan-Anordnung näher an der Vorlage
- weiße, schwarze und orange Akzentfarben im Workbench-1.3-Stil

Als Dokumentationsreferenz wurde das Nutzerbild zusätzlich unter
`docs/images/stage30-fix14-workbench-reference.png` abgelegt.

### 2. Eigener Amiga-WorkBench-Mauscursor

Für die Workbench wurde ein **separater Amiga-inspirierter Softwarecursor**
implementiert. Er verwendet:

- schwarze Kontur
- orange Füllung
- eigenes Save/Restore des Hintergrunds
- eigene Anzeige nur im Amiga-Bootziel

Wichtiger Punkt: der Cursor verwendet **denselben Maus-Hotspot und dieselben
Mauskoordinaten wie der allgemeine Grafik-Eingabepfad**, wird aber im
Amiga-Modus **nicht** über den Windows-Compositor dargestellt, sondern über die
neue Workbench-spezifische Cursor-Ausgabe.

### 3. Maus an USB-/QEMU-Eingabe angebunden

`src/drivers/input/inputtest.asm` wurde so erweitert, dass Mausereignisse im
Bootziel `BOOT_TARGET_AMIGA` gesondert behandelt werden:

- Mausbewegung läuft weiterhin über den vorhandenen Eingabepfad
  (`gfx_mouse_event` aktualisiert die Koordinaten)
- im Amiga-Modus wird danach **`wb_cursor_present`** aufgerufen
- der normale Windows-/Compositor-Cursor wird in diesem Pfad nicht gezeichnet
- im Desktop-Modus bleibt das bisherige Verhalten unverändert

Damit folgt der Workbench-Cursor der Maus des PC-/QEMU-Systems, also dem
vorhandenen USB-/PS2-Mauspfad des Projekts.

## Technische Dateien

Geändert wurden insbesondere:

- `src/kernel/wm/workbench30.asm`
- `src/drivers/input/inputtest.asm`
- `src/tests/workbench_menu30_host.S`
- `test_workbench_menu30.py`

Neu hinzugefügt:

- `docs/Stage-30-Fix14-Readme.md`
- `docs/images/stage30-fix14-workbench-reference.png`

## Verhalten

Ablauf im Amiga-Ziel jetzt:

1. Amiga-Bootbild anzeigen
2. 3 Sekunden warten
3. referenznahe Workbench zeichnen
4. Amiga-Cursor einblenden
5. Mausbewegung des Host-/QEMU-Systems direkt in der Workbench anzeigen

Die Workbench bleibt weiterhin eine **grafische Vorschau / Shell-Darstellung**
und **keine vollständige Emulation** von AmigaOS/Workbench.

## Testhinweise

Die Python-/Hosttests wurden auf die neue Workbench-Struktur erweitert,
insbesondere auf:

- Workbench-Cursorpfad
- AMIGA-Zielprüfung im Idle-Eingabepfad
- aktualisierte Workbench-Pixel-/Textmarker im Hosttest

Nicht geprüft sind hier mangels lokal verfügbarer Toolchain/Emulation:

- vollständiger NASM-Gesamtbuild
- QEMU-Gastdarstellung unter realem Boot
- visuelle Endabnahme der Cursorform im Emulatorfenster
