# Stage 348 – Zeichenfolgen mit FOR /F auswerten

Im DOS Prompt der dBASE-Textumgebung kann FOR /F eine direkt angegebene
Zeichenfolge auswerten. Diese Batch-Datei gibt `eins zwei` aus.

```bat
@ECHO OFF
FOR /F "tokens=1,2 delims=," %%A IN ("eins,zwei") DO ECHO %%A %%B
```

Direkt im DOS Prompt verwendet man `%A` und `%B` mit jeweils einem Prozentzeichen.
Mit `delims=` erhält man die ganze Zeile einschließlich Leerzeichen. `skip=`
und `eol=` gelten auch für Zeichenfolgen. Eine leere Zeichenfolge führt den
Schleifenrumpf keinmal aus. Batch-Parameter wie `%1` und Umgebungsvariablen
wie `%DATEN%` werden im Text ausgewertet.

| Quelle | Ohne `USEBACKQ` | Mit `USEBACKQ` |
|---|---|---|
| Einzelne Angabe in doppelten Anführungszeichen | Zeichenfolge | Dateiname |
| Angabe in einfachen Anführungszeichen | Befehl | Zeichenfolge |
| Angabe in Backticks | | Befehl |
| Dateiname ohne Anführungszeichen | Datei | Datei |

Ein Dateiname mit Leerzeichen wird mit `USEBACKQ` geöffnet.

```bat
FOR /F "usebackq delims=" %%A IN ("MEINE DATEN.TXT") DO ECHO %%A
```
