# DBASEW 263 · Lange Programme und Strg+Pause

DBASEW.EXE führt Programme und Formulare ohne feste Obergrenze für die Anzahl der ausgeführten Anweisungen aus. Der interne Schrittzähler dient der regelmäßigen Tastaturabfrage. Auch bei einem Überlauf des Zählers läuft das Programm weiter. Die Speichergrenzen aus Projektstand 262 und der separate Textinterpreter DBASEC.EXE bleiben unverändert.

## Bedienung

Im Project Manager mit **F2** oder **Run** starten. Zum Abbrechen **Strg** halten und **Pause/Unterbr** drücken (Ctrl+Break). In QEMU kann man die Kombination auch über den Monitor senden.

```text
sendkey ctrl-pause
```

Der Abbruch beendet den gesamten aktuellen Lauf einschließlich Unterprogrammen, Funktionen und Formularereignissen. Ein fokussiertes, wartendes Formular lässt sich ebenfalls abbrechen. Bis zu zwölf letzte Ausgabezeilen bleiben sichtbar. Die Statusleiste zeigt **Stopped by Ctrl+Break**. Mit **Run again** beginnt eine neue Ausführung.

Der Interpreter behandelt den Abbruch als Benutzeraktion. Er führt keine weiteren CATCH- oder FINALLY-Anweisungen des Programms aus. Bereits vorgenommene Änderungen bleiben bestehen. Die Abfrage erfolgt spätestens nach jeweils 512 Interpreter-Schritten und zusätzlich beim Einlesen und Übersetzen. Einzelne Systemoperationen können den Abbruch verzögern. Schreibvorgänge werden nicht unterbrochen.

## Build

Basis ist ReactOS_DE_Stage254_Project262_Source.zip. Bei einer frischen Installation wie bisher ReactOS_DE_Stage243_Resources.zip in denselben übergeordneten Ordner entpacken. Im Ordner reactos-de den Kernel, die Bibliotheken und die Programme gemeinsam neu bauen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Der reguläre Stage-30-Shell-Build verwendet standardmäßig Deflate, weil der Kernel mit LZSS den reservierten BIOS-Ladebereich überschreitet. Eine ausdrückliche Angabe von --pack-kernel hat Vorrang.

## Nachvollziehbarer Test

Die Dateien aus examples/break263 gemeinsam in einen eigenen, leeren Projektordner auf dem FAT32-Laufwerk kopieren. Über Add die beiden Startprogramme unter Programs und das Formular unter Forms hinzufügen. CHILD.PRG wird über DO geladen.

| Startdatei | Erwartetes Ergebnis |
| --- | --- |
| DEMO.PRG | Die Ausgabe endet mit 600000 und Program finished. |
| PROGRAM1.PRG | Nach dem Start Strg+Pause drücken. Loop running in CHILD.PRG bleibt sichtbar. Keine Zeile beginnt mit Unexpected. |
| FORM1.WFM | Einmal im wartenden Formular abbrechen. Erneut starten, Start loop anklicken und Strg+Pause drücken. Event loop started bleibt sichtbar. |

Die Beispiele wurden in QEMU mit 128 MiB getestet. Für die automatisierten Tests unter Linux mit GCC und GNU Assembler im Projektverzeichnis ausführen.

```sh
python -m unittest -v tests.test_stage263 tests.test_input194 tests.test_hid192 tests.test_stage250 tests.test_stage262 tests.test_stage248
```
