# Stage 239 - 32-Bit Calculator und Taskleisten-Dirty-Rectangles

Verbindliche Basis: ReactOS_DE_Stage238.zip. Aenderungen am Windows-GUI-Modus;
keine gezielten Aenderungen an dBASE, Amiga oder C64.

## Calculator (CALC.EXE)

- Vorzeichenbehafteter 32-Bit-Wertebereich: -2147483648 bis +2147483647.
  Vier Nachkommastellen bleiben innerhalb dieser Grenzen erhalten. Der
  interne Festkomma-Akkumulator und die Speicherregister sind jetzt 64 Bit.
  Kein Unsigned-Modus; kein Wraparound bei Ueberlauf.
- Addition, Subtraktion, Multiplikation, Division, Prozent, Wurzel,
  Vorzeichenwechsel und Speicheroperationen benutzen gepruefte Arithmetik.
  Multiplikation zerlegt grosse Operanden vor dem Skalieren, damit auch
  Zwischenprodukte nicht ueberlaufen. Division benoetigt keine externe
  64-Bit-Divisions-Runtime; kleine Operanden verwenden die 32-Bit-Division.
- Negativer Minimalwert ist z.B. ueber C, +/-, 2147483648 oder die Rechnung
  0-2147483647-1 erreichbar. Division durch Null und Ergebnisse ausserhalb
  der Grenzen zeigen wie bisher Arithmetic error.
- Bei MouseDown/Abbruch wird nur die betroffene 36x24-Schaltflaeche
  gezeichnet. MouseUp kann Tasten- und Anzeigeinvalidierung zusammenfassen.
  Tastaturaktionen zeichnen Anzeige und Speicherindikator ohne Tastenraster.
  Der Supervisor liefert fuer Paint-Auftraege den vorhandenen Snapshot,
  ohne erneuten Aufruf der Ring-3-Berechnung.
- Fensterhoehe initial 260 statt 252 Pixel, damit unterste Tastenreihe und
  Statusleiste nicht ueberlappen. Das Aussehen bleibt ansonsten erhalten.

## Taskleiste

- Separater Painter fuer Taskbuttons und Uhr. Seitennavigation aktualisiert
  nur den Bereich x=92..689, y=571..594; eine Uhrzeitaenderung nur x=698..795,
  y=571..594. Klicks ohne Aktion loesen keinen Full-Paint aus.
- Die bestehende RGB565-Backbuffer-/Shadow-Struktur wird wiederverwendet.
  Die Dirty-Rectangle-Publikation vergleicht nur den betroffenen Bereich und
  schreibt tatsaechlich geaenderte Pixelspannen in den Framebuffer. Alte und
  neue Cursorzeilen behalten ihre bestehende sichere Behandlung.
- Calculator-/Taskleisten-Paints werden vor dem kooperativen Hintergrund-
  Prozess-Slice abgearbeitet, ohne diesen ausfallen zu lassen.
- Fokuswechsel, Minimieren/Wiederherstellen, Fenstergeometrie, Menues und
  konkurrierende Invalidierungen duerfen weiter voll komponieren, um
  Fensterueberdeckungen und Cursor korrekt zu erhalten. Vorhandene
  Fensteroberflaechen-Caches werden weiterhin verwendet.

## Tests

33 gezielte Hosttests erfolgreich:

```
python -m unittest test_desktop155 test_desktop158 test_desktop168 test_stage237 test_stage238 test_stage239 -q
```

Die PE-Testbilder wurden zuvor mit `python tools/build_shell54.py --pack-pe`
gebaut (CALC.EXE: 5632 Bytes nach Packen). Der Host-Pixeltest fuehrt die
realen Zeichen- und Publisher-Instruktionen ueber die bestehende GNU-AS-
Bridge aus. Er prueft u.a. Tasten-, Anzeige-, Uhr- und Taskleisten-Rechtecke,
den gesamten Backbuffer/Shadow/Framebuffer-Abgleich und den Full-Paint-
Fallback bei Menues/konkurrierenden Invalidierungen. Der Arithmetiktest
prueft den gesamten signed-32-Bit-Bereich sowie Ueberlauf, Speicher,
Nachkommastellen, Wurzel und Division.

Kein NASM oder QEMU in der Testumgebung: kein vollstaendiger Kernel-/ISO-Build,
kein Gast-Laufzeittest und keine gemessenen Latenz-/FPS-Werte.

```sh
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
```
