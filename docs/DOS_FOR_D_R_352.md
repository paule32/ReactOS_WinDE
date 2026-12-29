# Stage 352 – Verzeichnisse mit FOR /D /R rekursiv suchen

Diese Batch-Datei gibt die vollständigen Pfade der Verzeichnisse aus, deren
Name mit `DATEN` beginnt. Die Suche startet im Wurzelverzeichnis von `C:`.

```bat
@ECHO OFF
FOR /D /R C:\ %%A IN (DATEN*) DO ECHO %%A
```

Die Schleife durchsucht auch Verzeichnisse mit anderen Namen. So wird zum
Beispiel `C:\ARCHIV\ALT\DATEN3` gefunden.

Die Reihenfolge `/R /D` ist ebenfalls möglich. Ohne Startpfad beginnt die Suche
im aktuellen Verzeichnis. Direkt im DOS Prompt verwendet man `%A`. In der
Klammer können mehrere Verzeichnisnamen oder Muster mit `*` und `?` stehen.
