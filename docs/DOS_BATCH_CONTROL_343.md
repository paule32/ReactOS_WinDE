# Stage 343 – Batch-Schleifen, PAUSE und DOS-Variablen

Die Befehle gelten im DOS-Prompt der dBASE-Textumgebung. Die folgenden
Beispiele verwenden die Batch-Syntax.

## Parameter mit IF und SHIFT abarbeiten

```bat
@ECHO OFF
:WEITER
IF "%1"=="" GOTO ENDE
ECHO Parameter %1
SHIFT
GOTO WEITER
:ENDE
EXIT /B
```

Der Zeichenfolgenvergleich mit `==` berücksichtigt Groß- und
Kleinschreibung. `IF NOT` kehrt den Test um. Mit `SHIFT` können in dieser
Schleife auch mehr als neun Parameter verarbeitet werden.

## FOR und PAUSE

```bat
FOR %%i IN (eins "zwei Worte" drei) DO ECHO %%i
PAUSE
ECHO Weiter nach dem Tastendruck
PAUSE >nul:
```

`FOR` führt den Befehl hinter `DO` einmal pro Listeneintrag aus.
Anführungszeichen halten Wörter mit Leerzeichen zusammen. Am interaktiven
Prompt wird die Variable mit einem Prozentzeichen geschrieben,
beispielsweise `FOR %i IN (eins zwei) DO ECHO %i`.

`PAUSE` zeigt `press any key ...` und wartet auf einen Tastendruck.
`PAUSE >nul:` wartet ohne diese Meldung. Die Dateiposition und die
Parameter eines aktiven `CALL` stehen nach der Pause wieder zur Verfügung.
Auch eine laufende `FOR`-Schleife und eine mit `&&` verknüpfte
Folgeanweisung können danach fortfahren.

## Arbeitsverzeichnis und SET

```bat
ECHO %CD%
SET var=%CD%
SET var="voll"
SET var=
ECHO %var%
```

`%CD%` liefert das aktuelle Arbeitsverzeichnis einschließlich Laufwerk.
Variablennamen werden unabhängig von Groß- und Kleinschreibung
ausgewertet. `SET var=` löscht den Wert. Die letzte `ECHO`-Zeile im
Beispiel gibt eine Leerzeile aus.

```bat
SET var1=E:\MIL
SET var2=D:\EMIL
SET PATH=C:\TEST
SET PATH=%PATH%;%var1%;%var2%
ECHO %PATH%
```

Das ergibt `C:\TEST;E:\MIL;D:\EMIL`. Bei einem Programmnamen ohne
Verzeichnis prüft der Prompt zuerst das Arbeitsverzeichnis und dann die
`PATH`-Einträge in ihrer Reihenfolge. Die mitgelieferten DOS32-Programme
aus dem Startmedium sind zusätzlich über den bisherigen Programmkatalog
erreichbar. Die Suche gilt für DOS32-PE-Programme und für Batch-Dateien mit
der Endung `.BAT`. Für Programme auf `E:` muss das FAT32-Wechselmedium
eingebunden sein. Mit einer expliziten Pfadangabe wird die angegebene Datei
verwendet.

Ungültige Eingaben und fehlende Dateien werden im Prompt gemeldet.
