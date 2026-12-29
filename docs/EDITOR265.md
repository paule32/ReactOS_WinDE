# Project 265 – Inaktive Bereiche im dBASE-Editor

Ab Project 266 berücksichtigen beide Editoren externe und verschachtelte Includes. Siehe EDITOR266.md für den aktuellen Stand.

Die PRG- und WFM-Editoren des Project Managers und der dBASE-Textumgebung zeigen inaktive Zweige in Grau. Im Project Manager mit F5 öffnen. Berechnungsgrundlage sind WIN32 in der GUI und DOS32 im Texteditor. F2 führt das Programm aus.

## Beispiel

Die Datei examples/env265/NESTED.PRG im jeweiligen Editor öffnen.

| Zeile | ReactOS DE GUI | dBASE Text |
| --- | --- | --- |
| 2 | aktiv | grau |
| 4 | grau | grau |
| 6 | aktiv | grau |
| 9 und 11 | grau | aktiv |
| 13 | grau | grau |
| 16 | aktiv | aktiv |

Ein inneres #else bleibt inaktiv, solange sein umgebender Block inaktiv ist. Die zugehörigen #ifdef-, #else- und #endif-Zeilen behalten die Farbe der äußeren Ebene. Aktive Schlüsselwörter und Kommentare behalten ihre bisherigen Farben. Eine Textauswahl bleibt sichtbar. Die Darstellung ändert den gespeicherten Quelltext nicht.

## Auswertung im Editor

- Bis zu 32 verschachtelte Ebenen wie im Interpreter. Die Stapeloperationen für Beginn, Zweigwechsel und Ende werden mit dem Präprozessor geteilt.
- #ifdef und #ifndef berücksichtigen die Umgebung, die vordefinierten Namen __LINE__, __DATE__, __TIME__ sowie vorhergehende aktive #define und #undef im aktuellen Dokument. Groß- und Kleinschreibung spielen keine Rolle. Auch ein mit 0 definiertes Makro gilt bei #ifdef als definiert.
- Direktiven in Kommentarblöcken und Zeichenketten verändern die Farbgebung der Folgezeilen nicht.
- Einfache #if-Tests mit defined(NAME), WIN32, DOS32, 0 oder 1 und optionalem ! werden erkannt. Bei unvollständigen oder komplexeren #if-Ausdrücken bleiben beide Zweige der betreffenden Ebene sichtbar.
- Die Farbvorschau liest keine externen #include-Dateien ein. Makros, deren Definition ausschließlich in einer solchen Datei steht, können daher beim Ausführen anders ausgewertet werden.

## Build und Test

Basis ist Project 264. Bei einer frischen Installation wie bisher das Ressourcenarchiv aus Stage 243 in denselben übergeordneten Ordner entpacken. Im Ordner reactos-de neu bauen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Tests für beide Editoren und die Präprozessoren unter Linux mit GCC und Clang ausführen.

```sh
python -m unittest -v tests.test_stage265 tests.test_stage264 tests.test_stage243 tests.test_editor143 tests.test_stage218
```
