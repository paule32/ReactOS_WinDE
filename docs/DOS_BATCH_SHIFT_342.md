# Stage 342 – Batch-Parameter mit SHIFT weiterschalten

`SHIFT` rückt die Parameter der aktuellen Batch-Datei um eine Position
weiter. Das bisherige `%2` wird zu `%1`, das bisherige `%9` wird zu
`%8` und der nächste übergebene Parameter rückt in `%9` nach. Wenn alle
Parameter verbraucht sind, bleiben die freigewordenen Positionen leer.

Das gilt für einen direkten Start vom Prompt und für Batch-Dateien, die
mit `CALL` aufgerufen werden. Verschachtelte Batch-Dateien schalten nur
ihre eigenen Parameter weiter. Ein erfolgreiches `SHIFT` lässt
`ERRORLEVEL` unverändert.

## Beispiel mit elf Argumenten

Am Prompt ausführen.

```bat
CALL PARAM.BAT A B C D E F G H I "zwei Worte" K
```

Inhalt von `PARAM.BAT`

```bat
@ECHO OFF
ECHO Erste Position %1, neunte Position %9
SHIFT
ECHO Erste Position %1, nachgerueckter Parameter %9
SHIFT
ECHO Erste Position %1, nachgerueckter Parameter %9
EXIT /B
```

Die drei Echozeilen zeigen nacheinander die Paare `A` und `I`, `B`
und `"zwei Worte"` sowie `C` und `K`.
