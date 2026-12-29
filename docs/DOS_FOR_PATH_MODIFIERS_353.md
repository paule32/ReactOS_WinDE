# Stage 353 – Pfadbestandteile aus FOR-Variablen

```bat
@ECHO OFF
FOR %%A IN ("C:\Berichte\Umsatz Q4.DBF") DO ECHO [%%~fA] [%%~dpA] [%%~nxA]
```

| Ausdruck | Ergebnis |
|---|---|
| `%%~fA` | `C:\Berichte\Umsatz Q4.DBF` |
| `%%~dpA` | `C:\Berichte\` |
| `%%~nxA` | `Umsatz Q4.DBF` |

Die Modifikatoren entfernen umschließende Anführungszeichen. Relative Pfade
werden anhand des aktuellen Verzeichnisses auf dem jeweiligen Laufwerk
aufgelöst. Die Datei muss für die Auswertung nicht vorhanden sein.

Direkt im DOS Prompt verwendet man `%~fA`, `%~dpA` und `%~nxA`.
