# Stage 341 – Batch-Dateien mit CALL aufrufen

`CALL datei.BAT [Argumente]` führt eine Batch-Datei aus und setzt den
Aufrufer danach an der nächsten Befehlszeile fort. Auch am DOS-Prompt
kannst du eine Datei mit Argumenten starten, etwa mit
`MAIN.BAT Report "zwei Wörter"`.

Jede Batch-Datei hat eigene Parameter `%1` bis `%9`. Anführungszeichen
halten Argumente mit Leerzeichen zusammen und bleiben bei der Ersetzung
erhalten. Ein ausgelassener Parameter wird durch eine leere Zeichenfolge
ersetzt. Nach einem `CALL` gelten wieder die Parameter des Aufrufers.

## Beispiel

`MAIN.BAT`

```bat
@ECHO OFF
CALL C:\KIND.BAT "zwei Worte" 42
ECHO Rueckgabewert %ERRORLEVEL%
IF ERRORLEVEL = 16 ECHO Kind hat 16 zurueckgegeben
EXIT /B
```

`KIND.BAT`

```bat
@ECHO OFF
ECHO Argument 1 = %1
ECHO Argument 2 = %2
EXIT /B 16
```

`EXIT /B` beendet die aktuelle Batch-Datei. Ein optionaler Dezimalcode
zwischen 0 und 4294967295 setzt den `ERRORLEVEL` für den Aufrufer.
`EXIT /B` ohne Zahl und das Dateiende geben den aktuellen `ERRORLEVEL`
weiter.

Es können bis zu acht Batch-Dateien gleichzeitig aktiv sein. Die Grenze
von 1024 verarbeiteten Zeilen gilt für den gesamten Aufruf einschließlich
seiner untergeordneten Batch-Dateien.
