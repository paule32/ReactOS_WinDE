# Stage 351 – Verzeichnisse mit FOR /D auswählen

Diese Batch-Datei gibt die passenden Verzeichnisse im Wurzelverzeichnis von
`C:` aus.

```bat
@ECHO OFF
FOR /D %%A IN (C:\DATEN*) DO ECHO %%A
```

Direkt im DOS Prompt verwendet man `%A`. `*` steht für beliebig viele
Zeichen und `?` für ein Zeichen. Platzhalter gelten für den letzten
Pfadbestandteil. Relative Muster wie `DATEN*` geben Verzeichnisnamen
relativ zum aktuellen Verzeichnis aus.

`IN (C:\DATEN* C:\ARCHIV)` kombiniert ein Muster mit einem konkreten
Verzeichnis. Gibt es zu einem Eintrag keinen passenden Ordner, wird
der Schleifenrumpf dafür übersprungen.

`FOR /D` durchsucht die angegebene Verzeichnisebene. Eine rekursive
Verzeichnisliste erhält man mit `FOR /R C:\DATEN %%A IN (.) DO ECHO %%A`.
