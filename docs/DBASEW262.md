# DBASEW 262 · Große Formulare und Programme

Die GUI-Anwendung DBASEW.EXE lädt PRG- und WFM-Dateien anhand ihrer tatsächlichen Größe. Der Project Manager startet sie weiterhin mit F2 oder Run. Programme mit DO und Dateien mit #include verwenden dieselbe Größenprüfung. Ein Lesefehler oder eine unvollständige Übertragung bricht die Übersetzung ab.

Der Präprozessor liefert dem Lexer jeweils eine logische Zeile. Aufeinanderfolgende Quellzeilen fasst er für die Fehleranzeige zu Bereichen zusammen. Anweisungen, Zeichenketten und Gültigkeitsbereiche liegen in Speicherblöcken, die beim Nachladen eines Moduls ihre Adresse behalten. Nach der Übersetzung gibt DBASEW den Quellpuffer frei. Für Klick-Ereignisse und das Fortsetzen eines modalen Formulars bleiben die übersetzten Anweisungen erhalten.

## Grenzen

- Der freie Arbeitsspeicher, die Speicherverwaltung im Gast und der PE32-Adressraum begrenzen die nutzbare Größe. Bei verschachtelten Includes können mehrere Eingabedateien gleichzeitig im Speicher liegen. Für mehrere große geöffnete Editoren und die gleichzeitige Ausführung empfiehlt sich mehr Gast-RAM.
- Eine logische Codezeile kann weiterhin bis zu 32.767 Bytes enthalten. Für Zeichenkettenliterale gelten bis zu 255 Bytes. Ab Projektstand 263 entfällt das Schrittlimit in DBASEW. Strg+Pause bricht das Programm ab (siehe DBASEW263.md). Bis zu 64 Programmmodule einschließlich Hauptprogramm sind möglich.
- Die PRJ-Datei enthält Verweise. Sie lädt die Quellen erst beim Öffnen oder Ausführen. Das Projektformat sowie das separate DBASEC.EXE der Textumgebung bleiben unverändert.

## Build und Test

Die Quellbasis ist ReactOS_DE_Stage254_Project261_Source.zip. Bei einer frischen Installation wie bisher ReactOS_DE_Stage243_Resources.zip in denselben übergeordneten Ordner entpacken. Im Ordner reactos-de ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Der Build aktiviert REDE_DBASEW262 für die drei zusammengehörigen Übersetzungseinheiten von DBASEW. Den Parser und den Präprozessor immer zusammen mit dem GUI-Client neu kompilieren.

```sh
python -m unittest -v tests.test_stage240 tests.test_stage248 tests.test_stage262
python tools/examples262.py TEST262
```

Der Hosttest benötigt Linux und GCC. Der Beispielgenerator erzeugt rund 101 MiB Quelldaten in einem neuen Ordner und überschreibt keine vorhandenen Dateien. Alle vier Dateien gemeinsam in einen eigenen Ordner auf dem FAT32-Laufwerk des Gasts übertragen. Über **New Project** dort eine PRJ-Datei anlegen. Mit **Add** MAIN262.PRG unter Programs und FORM262.WFM unter Forms hinzufügen und jeweils F2 drücken. CHILD.PRG und FORM.INC werden relativ zu den aufrufenden Dateien gefunden.

| Datei | Bytes | Prüfergebnis in QEMU mit 128 MiB |
| --- | ---: | --- |
| MAIN262.PRG | 35.140.123 | 140.000 Zuweisungen, Zeile 140004, Aufruf des Unterprogramms und Rückkehr bis Done |
| CHILD.PRG | 34.000.041 | DO WITH übergibt den Wert 140000 |
| FORM262.WFM | 35.280.446 | Modales Formular, Say hello und Fortsetzung nach Close |
| FORM.INC | 1.190.016 | Einbindung in das Formular |

Im Gasttest wurden die beiden Hauptdateien unter den vorhandenen Projektverweisen PROGRAM1.PRG und FORM1.WFM geladen. Der Generator verwendet für sie eigene Namen. Die Inhalte sind bytegleich. Der Hosttest prüft zusätzlich einen 34-MiB-Include, einen Lesefehler, die Zuordnung physischer Zeilen und den Neustart nach einem Fehler.
