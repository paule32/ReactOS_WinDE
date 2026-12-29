# Stage 350 – FOR /R und Programme für die beiden dBASE-Umgebungen

## Dateien in Unterordnern finden

Diese Batch-Datei gibt die vollständigen Pfade aller TXT-Dateien in
`C:\DATEN` und seinen Unterverzeichnissen aus.

```bat
@ECHO OFF
FOR /R C:\DATEN %%A IN (*.TXT) DO ECHO %%A
```

Direkt im DOS Prompt verwendet man `%A`. Ohne Startpfad beginnt die Suche
im aktuellen Verzeichnis. Mehrere Dateimuster können gemeinsam angegeben
werden, etwa `IN (*.TXT *.LOG)`. Mit `IN (.)` werden die Verzeichnisse
selbst ausgegeben. Dateitreffer werden einmal pro Verzeichnis ausgegeben.
Wie bei den anderen FOR-Befehlen gilt das Schrittlimit des DOS Prompts.

## Programme auf dem ISO

| Verzeichnis | Programme |
|---|---|
| `D:\DBASE\TUI` | Textprogramme, darunter TBLEDIT, TBLDSG, DBASEC, DBRUN, CONSOLE, NC32 und die Netzwerkprogramme |
| `D:\DBASE\GUI` | Grafische dBASE-Programme DBIDE, DBASEW, DBRUN und TBLEDIT |

In der dBASE-Textumgebung öffnet `D:\DBASE\TUI\TBLEDIT.EXE` die
Tabellenauswahl. Ein DBF-Pfad kann auch direkt übergeben werden.

Auf dem ReactOS-DE-Desktop startet `D:\DBASE\GUI\TBLEDIT.EXE` den
grafischen Tabelleneditor als eigenen PE32-Prozess. Seine DBF-Auswahl
öffnet Tabellen auf `C:` zur Bearbeitung. Der Editor verwendet den
Dateidialog und die Datensatzansicht von DBIDE.

Die bisherigen ISO-Pfade für Startmenü, Netzwerkprogramme und
Wiederherstellung bleiben als kompatible Zugänge verfügbar. Die
Textversion von KERNEL32.DLL liegt weiterhin in `D:\DBASE`.
