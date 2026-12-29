# Stage 349 – Dateimuster mit FOR /F und TBLEDIT im DOS Prompt

## Mehrere Textdateien einlesen

Im DOS Prompt der dBASE-Textumgebung liest dieser Befehl jede passende
Datei im aktuellen Verzeichnis und gibt jede nicht leere Zeile aus.

```bat
FOR /F "delims=" %A IN (*.TXT) DO ECHO %A
```

In einer Batch-Datei verwendet man zwei Prozentzeichen.

```bat
FOR /F "skip=1 tokens=1,2 delims=," %%A IN (C:\DATEN\*.TXT WEITERE.CSV) DO ECHO %%A %%B
```

`*` steht für beliebig viele Zeichen, `?` für ein Zeichen. Platzhalter
gelten für den Dateinamen im angegebenen Verzeichnis. Die Eingabedateien
werden nacheinander in Verzeichnisreihenfolge gelesen. Verzeichnisse werden
übersprungen. `skip=` beginnt bei jeder Datei erneut. Ein gültiges Muster
ohne Treffer erzeugt keine Schleifendurchläufe.

Auf CD lassen sich Muster in einem Pfad mit Leerzeichen so angeben.

```bat
FOR /F "usebackq delims=" %A IN ("D:\MEINE DATEN\*.TXT") DO ECHO %A
```

## Tabelleneditor starten

`TBLEDIT.EXE` startet den Tabelleneditor als eigenes PE32-Programm und
öffnet seine DBF-Auswahl im aktuellen Verzeichnis des DOS Prompts.

```bat
D:
CD \DBASE
TBLEDIT.EXE
```

Eine DBF-Datei kann auch direkt übergeben werden. Für Tabellen auf der
beschreibbaren FAT32-Platte kann man zum Beispiel Folgendes eingeben.

```bat
TBLEDIT.EXE C:\DATEN\KUNDEN.DBF
```

Tabellen auf `D:` sind zum Lesen geöffnet. Die Textumgebung lädt
`TBLEDIT.EXE` über denselben Fenster- und Prozesspfad wie beim Öffnen einer
DBF-Datei aus dem Dateidialog.
