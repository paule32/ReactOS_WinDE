# Stage 340 – Batch-Dateien im dBASE-DOS-Prompt

Eine Datei mit der Endung `.BAT` lässt sich direkt aus dem DOS-Prompt
starten, beispielsweise mit `C:\CHECK.BAT`. Der Prompt übernimmt den
32-Bit-Rückgabewert synchron gestarteter DOS32-PE-Programme in
`ERRORLEVEL`. Das gilt für einen direkten EXE-Aufruf und für
`DOS21 RUN`. `ERRORLEVEL` und `ECHO %ERRORLEVEL%` geben den Wert als
Dezimalzahl aus.

## Beispiel

```bat
@ECHO OFF
D:\DBASE\RET8.EXE
IF ERRORLEVEL > 0 ( GOTO ERROR ) ELSE ( GOTO OK )
:ERROR
ECHO Ausfuehrung fehlerhaft. Rueckgabewert %ERRORLEVEL%
GOTO ENDE
:OK
ECHO Ausfuehrung erfolgreich.
:ENDE
EXIT /B
```

`RET8.EXE` aus Stage 339 liefert den Wert `16`. Es führt in diesem Beispiel
zum Sprung nach `:ERROR`. Mit `D:\DBASE\PROC386.EXE` liefert der Test bei
Erfolg `0` und verzweigt nach `:OK`.

Der klassische DOS-Test `IF ERRORLEVEL 1 GOTO ERROR` prüft auf
**größer oder gleich** `1`. `IF NOT ERRORLEVEL 1 GOTO OK` prüft auf einen
Wert kleiner als `1`. Bei der erweiterten Schreibweise mit `ELSE` stehen
beide geklammerten Befehle auf derselben Zeile.

`ECHO ON` zeigt jede ausgeführte Befehlszeile vor ihrer Ausgabe an.
`ECHO OFF` unterdrückt die Befehlszeilen. Ausgaben der Befehle sind weiter
sichtbar. Ein `@` unterdrückt die Anzeige für genau die aktuelle Zeile.
`EXIT /B` beendet die Batch-Datei und kehrt zum Prompt zurück. `EXIT`
schließt den Prompt.

Der Interpreter lädt bis zu 16 KiB pro Datei und verarbeitet bis zu 511
Bytes pro Zeile. Nach 1024 verarbeiteten Zeilen beendet er die Ausführung,
damit eine unendliche `GOTO`-Schleife den Prompt wieder freigibt.
