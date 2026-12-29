# Project 268 – Bytecode direkt im DOS Prompt starten

Im grafischen DOS Prompt von ReactOS DE und in der dBASE-Textumgebung (F8) stehen dieselben Befehle bereit.

```dos
DBRUN foo.pro
DBRUN form1.wfo
DBRUN.EXE C:\BIN\FOO.PRO
CD C:\BIN
DBRUN "ALT.PRO"
```

Der Befehl erwartet genau einen Dateinamen mit der Endung `.pro` oder `.wfo`. Beim Direktstart sind weder der Project Manager noch eine Projektdatei erforderlich. Die Konsole löst relative Pfade im aktuellen Verzeichnis auf. Auf FAT32 gelten die bisherigen 8.3-Dateinamen. In der GUI ist der aufgelöste Pfad auf 89 Zeichen begrenzt. Ein längerer Pfad wird abgelehnt.

| Umgebung | PE32-Laufzeit | Ausgewählte Fassung |
| --- | --- | --- |
| ReactOS DE, DOS Prompt | `/WIN32/APPS/DBRUN.EXE` | WIN32 |
| dBASE, F8 | `/DBASE/APPS/DBRUN.EXE` | DOS32 |

Das Dateiformat aus [Project 267](BYTECODE267.md) bleibt erhalten. Bei einer Datei mit beiden Fassungen wählt DBRUN automatisch die passende aus. Fehlt diese, lässt sie sich auf dem Entwicklungsrechner durch einmaliges Ausführen der Quelle mit F2 in der gewünschten Umgebung ergänzen.

DBRUN liest die angegebene Datei und prüft Header, Prüfsummen und Bytecode. Umbenennen und Kopieren der Datei sind möglich. Die ursprüngliche `.prg` oder `.wfm`, bereits verarbeitete Includes und eingebettete DO-Module werden beim Start nicht gelesen. Das Programm kann zur Laufzeit weiterhin externe Dateien benötigen, beispielsweise eine Tabelle, ein separat per RunScript geladenes Skript oder ein beim Übersetzen fehlendes DO-Modul.

In der GUI erscheint die Ausgabe in einem eigenen Laufzeitfenster. „Run again“ lädt den angegebenen Bytecode neu. In der Textumgebung zeigt das DBRUN-Protokoll die Ausgabe. F4 schließt das Protokoll. Formulare können in beiden Umgebungen Ereignisse verarbeiten.

## Reproduzierbarer Test

1. Die Beispiele in `examples/bc267` im Gast auf C: mit F2 in beiden Umgebungen übersetzen.
2. Nur `PROGRAM1.PRO` und `FORM1.WFO` auf ein separates Testlaufwerk kopieren. Die Kopie von `PROGRAM1.PRO` dort in `FOO.PRO` umbenennen.
3. Im DOS Prompt auf dem Testlaufwerk `DBRUN foo.pro` eingeben. Erwartet werden je nach Umgebung „GUI DBRUN“ oder „DOS32 DBRUN“, danach 42, Bytecode und 1979.
4. Mit `DBRUN form1.wfo` das Formular „Welcome to dBASE“ öffnen und „Say hello“ betätigen.

Die Hosttests für Linux mit GCC lassen sich aus dem Projektverzeichnis ausführen.

```sh
python -m unittest -v tests.test_stage267 tests.test_stage268 tests.test_stage160.Launch160.test_actual_launch_resolver tests.test_desktop164.Desktop164.test_dos_drive_and_streaming
```
