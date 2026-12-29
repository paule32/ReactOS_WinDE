# ReactOS DE – Sitzungsdokumentation bis Stage 355

Dieser Leitfaden hält den verfügbaren Projektverlauf von der FTP-Entkopplung
bis zu den kombinierten FOR-Modifikatoren und der Edit-Bedienung in Stage 355 fest. Der Befehlsüberblick gilt für den
**DOS Prompt der dBASE-Textumgebung**. Die C64-BASIC-Befehle, GUI-Funktionen
und Host-Werkzeuge stehen jeweils beim zugehörigen Entwicklungsschritt.

## DOS Prompt – Befehle und Beispiele

Direkt am Prompt hat eine FOR-Variable **ein Prozentzeichen**, in einer Datei
mit der Endung `.BAT` **zwei**. Beispieldateien und Laufwerke sind an das eigene
Setup anzupassen.

### Hilfe, Anzeige und Eingabe

| Eingabe | Auswirkung |
|---|---|
| `HELP` | Zeigt die eingebauten Befehle und wichtige Syntax. |
| `CLS` | Leert die Prompt-Anzeige und den Ausgabeverlauf. |
| `EXIT` | Schließt den DOS Prompt. In einer Batch-Datei kehrt `EXIT /B` zum Aufrufer zurück. |
| **F1** | Öffnet die Prompt-Hilfe im dBASE-Textfenster. |
| **Pfeil hoch**, **Pfeil runter** | Durchläuft die Verlaufseinträge. **Bild auf** und **Bild ab** blättern in der Ausgabe. |
| `^` am Ende der Eingabe, dann **Enter** | Setzt eine interaktiv eingegebene Befehlszeile in der nächsten Eingabezeile fort. |

**Beispiel · Eingabe direkt am Prompt**

~~~text
HELP
CLS
ECHO Hallo ^
Welt
~~~

Die letzten beiden Zeilen geben zusammen `Hallo Welt` aus.

### Laufwerke, Verzeichnisse und Dateien

| Befehl | Ein bis zwei Beispiele | Auswirkung |
|---|---|---|
| Laufwerk wechseln | `C:` oder `D:` | Wählt die FAT32-Platte beziehungsweise die schreibgeschützte CD. Die Laufwerke führen eigene Arbeitsverzeichnisse. |
| USB-Laufwerk | `E:` und `EJECT E:` | Wählt und mountet ein verfügbares FAT32-Wechselmedium. `EJECT` meldet es zum sicheren Entfernen ab, sofern es frei ist. |
| `CD` und `CHDIR` | `CD C:\DATEN` und `CD ..` | Wechselt das Arbeitsverzeichnis. `CD` ohne Pfad zeigt es an. `CD..` und `CD\` sind Kurzformen. |
| `DIR` | `DIR C:\DATEN\*.TXT` und `DIR /A C:\DATEN` | Zeigt Einträge, belegten und freien Platz an. `/A` schließt versteckte Einträge ein. Dateimuster gelten für den letzten Pfadbestandteil. |
| `MKDIR` | `MKDIR C:\DATEN` | Erstellt ein Verzeichnis auf einem beschreibbaren Laufwerk. |
| `RMDIR` | `RMDIR C:\DATEN\LEER` | Entfernt ein leeres Verzeichnis. Das aktuelle Verzeichnis und seine Eltern sind geschützt. |
| `DEL` | `DEL C:\DATEN\NOTIZ.TXT` | Löscht die angegebene Datei. Der Text-Prompt verlangt einen konkreten Dateinamen. |
| `ATTRIB` | `ATTRIB C:\DATEN\NOTIZ.TXT` und `ATTRIB +R -H C:\DATEN\NOTIZ.TXT` | Zeigt beziehungsweise ändert `R` für schreibgeschützt, `H` für versteckt, `S` für System und `A` für Archiv. |
| `TYPE` | `TYPE C:\DATEN\NOTIZ.TXT` | Gibt den Dateiinhalt im Prompt aus. |
| `ECHO` und `>` | `ECHO Hallo` und `ECHO Hallo > C:\DATEN\NOTIZ.TXT` | Gibt Text aus oder erstellt eine neue Datei mit DOS-Zeilenende. Eine vorhandene Datei wird dabei nicht überschrieben. |
| `NC32` | `NC32` | Öffnet den zweispaltigen Text-Dateimanager. |
| `EDIT` | `EDIT` und `EDIT C:\DATEN\NOTIZ.TXT` | Startet den Texteditor leer oder mit der angegebenen Datei. |
| `TBLEDIT` | `TBLEDIT.EXE` und `TBLEDIT.EXE C:\DATEN\KUNDEN.DBF` | Startet den separaten Tabelleneditor mit DBF-Auswahl oder öffnet die Tabelle direkt. D: ist im Tabelleneditor schreibgeschützt. |
| `DBRUN` | `DBRUN C:\DATEN\TEST.PRO` und `DBRUN C:\DATEN\FORM1.WFO` | Startet den Bytecode eines Programms beziehungsweise Formulars in der Textumgebung. |

**Beispiel · Datei erzeugen und lesen**

~~~text
C:
MKDIR C:\DATEN
ECHO Hallo > C:\DATEN\NOTIZ.TXT
TYPE C:\DATEN\NOTIZ.TXT
~~~

Die schreibenden Befehle setzen ein beschreibbares FAT32-Laufwerk voraus.
`DIR`, `TYPE` und andere Leseoperationen können auch von der CD lesen.

### Laufwerksdiagnose

| Eingabe | Auswirkung |
|---|---|
| `MOUNT C:` | Versucht, den primären IDE-Slave erneut einzubinden. |
| `DISKINFO C:` | Prüft lesend, ob das Laufwerk erreichbar ist. Zeigt Sektoren, Geometrie, FAT-Kopien und gegebenenfalls den Fehlerort an. |
| `DISKINFO /DMA` | Ruft die Diagnose für DMA-Bereiche auf. |
| `CHKDSK C:` | Führt die erweiterte Nur-Lese-Prüfung von FAT und Wurzelkette aus. Das ersetzt keine vollständige Dateikettenprüfung. |
| `FORMAT C:` | Zeigt zunächst die Warnung und verlangt `YES` oder `JA`. Bei Bestätigung wird das unterstützte FAT32-Image am primären IDE-Slave schnellformatiert. Dabei gehen die auf C: vorhandenen Dateien verloren. |

**Beispiel · Einen Mount-Fehler untersuchen**

~~~text
DISKINFO C:
CHKDSK C:
~~~

### Befehle verbinden

**Beispiel · Nacheinander ausführen**

~~~text
DIR C:\DATEN && ECHO Verzeichnis gelesen
~~~

`&&` trennt aufeinanderfolgende Befehle. Es ist in dieser Shell eine
Abarbeitungsfolge. Für einen Test des Rückgabewerts dient `IF ERRORLEVEL`.

**Beispiel · Ausgabe weiterreichen**

~~~text
ECHO Hallo | CAT
DIR C:\DATEN | TYPE
~~~

`|` leitet Text in den nächsten Befehl. `CAT` und `TYPE` ohne Dateiangabe
können die Pipe lesen. Der Puffer fasst 8 KiB. Interaktive oder
steuernde Befehle wie `FORMAT`, `EXIT`, `PAUSE`, `CALL` und `FOR` verwenden
den direkten Aufruf.

### Batch starten, anzeigen und anhalten

| Anweisung | Ein bis zwei Beispiele | Auswirkung |
|---|---|---|
| Batch direkt starten | `CHECK.BAT` oder `C:\DATEN\CHECK.BAT` | Startet eine Batch-Datei am Prompt. |
| `ECHO ON`, `ECHO OFF` und `@` | `ECHO ON` und `@ECHO OFF` | Steuert die Anzeige der ausgeführten Batch-Zeilen. Die Ausgaben der Befehle bleiben sichtbar. `@` blendet die Anzeige genau dieser Zeile aus. |
| Kommentar und Label | `REM Das ist ein Hinweis` und `:ENDE` | Kommentar und Labelzeile führen keinen eigenen Dateibefehl aus. |
| `PAUSE` | `PAUSE` und `PAUSE >nul:` | Wartet auf einen Tastendruck. Die zweite Form blendet `press any key ...` aus. |
| `CALL` | `CALL KIND.BAT zehn zwanzig` oder `CALL "D:\TOOLS\KIND.BAT" Bericht` | Ruft eine zweite Batch-Datei mit eigenen Parametern auf. Der Aufrufer läuft nach der Rückkehr weiter. |
| `%1` bis `%9` und `SHIFT` | `ECHO %1` und `SHIFT` | Gibt den ersten Parameter aus oder schiebt die verbleibenden Parameter nach. |
| `GOTO` | `GOTO ENDE` und `GOTO :EOF` | Springt zu einem Label oder ans Ende der Batch-Datei. |
| `EXIT /B` | `EXIT /B` und `EXIT /B 16` | Verlässt die aktuelle Batch-Datei. Die zweite Form setzt beim Aufrufer `ERRORLEVEL` auf 16. |

**Beispiel · Sämtliche Parameter auswerten**

~~~bat
@ECHO OFF
:WEITER
IF "%1"=="" GOTO ENDE
ECHO Parameter [%1]
SHIFT
GOTO WEITER
:ENDE
EXIT /B 16
~~~

Als `KIND.BAT` gespeichert, lässt sich die Datei mit `CALL KIND.BAT eins
zwei drei` aufrufen. Das Muster funktioniert auch mit mehr als neun
Argumenten. Pro Batch-Datei sind 16 KiB und pro Zeile 511 Byte vorgesehen.
Es gibt bis zu acht verschachtelte Batch-Ebenen. Die Batch-Ausführung
teilt sich ein Limit von 1024 Schritten.

### Rückgabewerte und Bedingungen

~~~bat
@ECHO OFF
CALL KIND.BAT eins zwei
IF ERRORLEVEL 16 ECHO Rueckgabewert mindestens 16
IF ERRORLEVEL > 0 ( GOTO FEHLER ) ELSE ( GOTO OK )
:FEHLER
ECHO Ausfuehrung fehlerhaft [%ERRORLEVEL%]
GOTO ENDE
:OK
ECHO Ausfuehrung erfolgreich
:ENDE
EXIT /B
~~~

- `ERRORLEVEL` und `ECHO %ERRORLEVEL%` zeigen den aktuellen Wert dezimal.
- `IF ERRORLEVEL 16` bedeutet **mindestens 16**. `IF NOT ERRORLEVEL 16`
  bedeutet **kleiner als 16**.
- Die erweiterte Schreibweise wie `IF ERRORLEVEL > 0` erlaubt explizite
  Vergleiche. Bei geklammertem `ELSE` stehen beide Teile auf derselben Zeile.
- `IF "%1"=="" GOTO ENDE` prüft, ob der erste Parameter leer ist.
  Der Vergleich unterscheidet Groß- und Kleinschreibung.

### Variablen und Programmpfade

~~~bat
@ECHO OFF
ECHO %CD%
SET var=%CD%
SET var="voll"
SET var=
ECHO %var%
~~~

`%CD%` enthält das aktuelle Arbeitsverzeichnis samt Laufwerk. `SET` ohne
Argument listet Variablen. `SET var` zeigt den Wert. `SET var=` entfernt
die Belegung. Das letzte `ECHO` gibt eine Leerzeile aus.

~~~bat
SET var1=E:\MIL
SET var2=D:\EMIL
SET PATH=C:\TEST
SET PATH=%PATH%;%var1%;%var2%
ECHO %PATH%
~~~

Das ergibt `C:\TEST;E:\MIL;D:\EMIL`. Bei einem unqualifizierten
DOS32-Programm sucht die Shell im aktuellen Verzeichnis, in den
PATH-Ordnern und über die verfügbaren Startmedium-Pfade. Explizite Pfade
wählen die angegebene Datei. Ungültige PATH-Einträge oder fehlende
Programme werden gemeldet.

### DOS32-Programme und INT 21h

~~~text
DOS21
DOS21 D:\DBASE\TUI\RET8.EXE
DOS21 RUN D:\DBASE\TUI\RET8.EXE
ERRORLEVEL
~~~

`DOS21` zeigt die Verfügbarkeit des INT-21h-Diensts. Mit Dateiname prüft
es das Programmformat. `DOS21 RUN` startet das geeignete Textprogramm
synchron. `RET8.EXE` gibt im Demo den Wert **16** zurück. Ein geeigneter
DOS32-Aufruf wie `D:\DBASE\TUI\RET8.EXE` ist auch direkt möglich.

| Befehl | Beispiel | Auswirkung |
|---|---|---|
| `DOS21 CALL` | `DOS21 CALL 7` | Ruft den belegten INT-60h-Dienst eines residenten Programms mit einem Wert auf. Ohne Wert wird 7 verwendet. |
| `DOS21 UNLOAD` | `DOS21 UNLOAD 42` | Fordert das Entladen eines residenten Programms an. 42 steht für die vom Prompt gemeldete PID. |

### FOR – Listen und Zahlen

~~~bat
FOR %%A IN (eins "zwei Worte") DO ECHO %%A
FOR /L %%i IN (1,1,10) DO ECHO %%i
FOR /L %%i IN (5,-2,1) DO ECHO %%i
~~~

- Die normale Schleife führt den Befehl einmal pro Listeneintrag aus.
  Anführungszeichen gruppieren Wörter mit Leerzeichen.
- `FOR /L` verwendet **Start, Schritt, Ende**. Die Beispiele geben 1 bis
  10 beziehungsweise 5, 3 und 1 aus. Die Schrittweite darf nicht null sein.

### FOR /F – Dateien, Befehlsausgabe und Zeichenfolgen

**Beispiel · Textdateien aufteilen**

~~~bat
FOR /F "skip=1 eol=# tokens=1,2 delims=," %%A IN (C:\DATEN\*.TXT) DO ECHO [%%A] [%%B]
~~~

`FOR /F` liest die passenden Textdateien nacheinander. `skip=1` überspringt
jeweils die erste Zeile. `eol=#` überspringt Kommentarzeilen. `delims=,`
trennt Felder am Komma. `tokens=1,2` belegt die Variablen `%%A` und `%%B`.
`delims=` liest eine ganze Zeile. In der normalen Dateiquelle sind auch
einzelne Dateinamen und mehrere Dateimuster möglich.

**Beispiele · Ausgabe eines Befehls und eine direkte Zeichenfolge**

~~~bat
FOR /F "delims=" %%A IN ('DIR') DO ECHO %%A
FOR /F "tokens=1,2 delims=," %%A IN ("eins,zwei") DO ECHO %%A %%B
~~~

Die erste Schleife wertet die Ausgabe von `DIR` aus. Die zweite gibt
`eins zwei` aus. Die Eingabequelle hängt von `usebackq` ab.

| Quelle | Ohne `usebackq` | Mit `usebackq` |
|---|---|---|
| Dateiname ohne Anführungszeichen | Datei | Datei |
| Einzelne Angabe in doppelten Anführungszeichen | Zeichenfolge | Datei, auch mit Leerzeichen im unterstützten Dateisystem |
| Einfache Anführungszeichen | Befehl | Zeichenfolge |
| Backticks | | Befehl |

Ein gültiges Dateimuster ohne Treffer erzeugt keine Durchläufe. Bei einer
Datei oder Befehlsausgabe gelten die vorhandenen Zeilen- und
Ausgabegrenzen. Interaktive Befehle wie `PAUSE` können nicht als
Ausgabequelle erfasst werden.

### FOR /R, FOR /D und FOR /D /R – Dateisuche

~~~bat
FOR /R C:\DATEN %%A IN (*.TXT) DO ECHO %%A
FOR /D %%A IN (C:\DATEN*) DO ECHO %%A
FOR /D /R C:\ %%A IN (DATEN*) DO ECHO %%A
~~~

| Form | Wirkung |
|---|---|
| `FOR /R` | Gibt passende Dateien im Startverzeichnis und in seinen Unterverzeichnissen aus. `IN (.)` listet rekursiv die Verzeichnisse. |
| `FOR /D` | Gibt die passenden Verzeichnisse in der angegebenen Ebene aus. Auch ein konkreter Verzeichnisname ist möglich. |
| `FOR /D /R` oder `FOR /R /D` | Durchsucht den Verzeichnisbaum und gibt nur passende Ordnernamen als vollständige Pfade aus. Anders benannte Elternordner werden ebenfalls durchsucht. Ohne Startpfad gilt das aktuelle Verzeichnis. |

### FOR-Modifikatoren – Pfade und Metadaten

**Beispiel · Pfadbestandteile**

~~~bat
FOR %%A IN ("C:\Berichte\Umsatz Q4.DBF") DO ECHO [%%~fA] [%%~dpA] [%%~nxA]
~~~

**Beispiel · Größe, Änderung und Attribute einer vorhandenen Datei**

~~~bat
FOR %%A IN (C:\DATEN\NOTIZ.TXT) DO ECHO %%~nxA [%%~zA] [%%~tA] [%%~aA]
~~~

| Modifikator | Ergebnis |
|---|---|
| `%%~fA` | Vollständiger Laufwerkspfad, zum Beispiel `C:\Berichte\Umsatz Q4.DBF`. |
| `%%~dpA` | Laufwerk und Ordner mit abschließendem `\`, zum Beispiel `C:\Berichte\`. |
| `%%~nxA` | Name einschließlich Erweiterung, zum Beispiel `Umsatz Q4.DBF`. |
| `%%~zA` | Größe in Byte als Dezimalzahl. Bei einem Verzeichnis ist sie `0`. |
| `%%~tA` | Änderungsdatum und Uhrzeit, zum Beispiel `2026-12-29 14:37:28`. Ein unbekannter Zeitstempel ergibt ein leeres Feld. |
| `%%~aA` | Fünf Attributpositionen `drahs`. `d` bedeutet Verzeichnis, `r` schreibgeschützt, `a` Archiv, `h` versteckt und `s` System. `-` steht für ein nicht gesetztes Bit. Eine Archivdatei ergibt etwa `--a--`. |

Relative Pfade verwenden das Arbeitsverzeichnis des gewählten Laufwerks.
Pfadmodifikatoren werten den Text aus. Dateien brauchen dafür nicht zu
existieren. Metadaten werden vom Datenträger gelesen und ergeben bei einem
fehlenden oder unzugänglichen Eintrag ein leeres Feld. Auf FAT32 wird der
Änderungszeitstempel verwendet. Der DOS Prompt verwendet auf C: und E:
FAT32-Kurznamen im Format 8.3. Auf der CD gilt das Rock-Ridge-Änderungsdatum,
sofern vorhanden, sonst der Zeitstempel des ISO-Verzeichniseintrags. Die
Zeitdarstellung verwendet die gespeicherte Ortszeit mit einer Auflösung
von zwei Sekunden.

### Kombinierte FOR-Modifikatoren ab Stage 355

Mehrere Modifikatoren stehen nach `~` und vor dem Variablennamen.
Die Ausgabe folgt ihrer Reihenfolge und trennt vorhandene Felder mit
je einem Leerzeichen. `dp` und `nx` sind jeweils ein Feld. Die
Modifikatorbuchstaben dürfen groß oder klein geschrieben werden. Der
Name der FOR-Variablen bleibt an die Schreibweise der Schleife gebunden.

**Beispiel · Vollständiger Pfad, Zeitstempel, Bytezahl und Attribute**

~~~bat
FOR %%A IN (C:\DATEN\NOTIZ.TXT) DO ECHO %%~ftzaA
~~~

~~~text
C:\DATEN\NOTIZ.TXT 2026-12-29 14:37:28 512 --a--
~~~

**Beispiel · Größe vor dem Namen, direkt am DOS Prompt**

~~~text
FOR %A IN (C:\DATEN\NOTIZ.TXT C:\DATEN\FEHLT.TXT) DO ECHO [%~znxA]
~~~

~~~text
[512 NOTIZ.TXT]
[FEHLT.TXT]
~~~

Die zweite Zeile enthält weiterhin den Dateinamen. Wenn die Datei fehlt,
das Laufwerk unzugänglich ist oder ein Zeitstempel unbekannt ist, werden
die betreffenden Felder übersprungen. Einzelne Modifikatoren können für
feste Spalten weiterhin separat in Klammern ausgegeben werden.

### Weitere interaktive Programme

Die folgenden Beispiele gelten, wenn der jeweilige Dienst im Build
bereitsteht. Bei Dateioperationen sind Beispieldateien und Laufwerke an
das eigene Setup anzupassen.

| Programm | Ein bis zwei Beispiele | Auswirkung |
|---|---|---|
| `PING` | `PING -n 2 127.0.0.1` | Prüft Erreichbarkeit mit ICMP Echo und meldet Antworten. |
| `IPCONFIG` | `IPCONFIG` | Zeigt die Netzwerkkonfiguration. |
| `NETSTAT` | `NETSTAT -a` und `NETSTAT -s` | Zeigt offene Verbindungen beziehungsweise Protokollstatistiken. |
| `TRACERT` | `TRACERT -d 192.168.10.1` | Ermittelt die Route zum Ziel, hier ohne Namensauflösung der Stationen. |
| `ARP` | `ARP -a` | Zeigt den ARP-Cache. |
| `ROUTE` | `ROUTE PRINT` | Zeigt die Routentabelle. |
| `NSLOOKUP` | `NSLOOKUP example.org` | Fragt DNS nach einem Hostnamen. |
| `NETDUMP` | `NETDUMP STATUS` und `NETDUMP SAVE TRACE.CAP` | Zeigt den Status beziehungsweise speichert einen aufgezeichneten Mitschnitt als PCAP. |
| `TELNET` | `TELNET 192.168.10.1 23` | Startet eine interaktive Telnet-Sitzung zum angegebenen Ziel. |
| `FTP` | `FTP 192.168.10.34 2121` | Startet den interaktiven FTP-Client. |
| `FTPSRV` | `FTPSRV C:\SHARE 2121 /bg` | Stellt das konfigurierte Verzeichnis per FTP bereit und verwendet den Hintergrundmodus. |
| `MEM` | `MEM /P` und `MEM /F` | Zeigt Speicherinformationen. `MEM /?` listet die verfügbaren Optionen. |
| `MODLIST` und `DRVLIST` | `MODLIST` und `DRVLIST` | Zeigt registrierte Module beziehungsweise Kernel-Treiber. |
| `MODINFO` und `PEINFO` | `MODINFO network.kmod` und `PEINFO network.kmod` | Zeigt Details für das registrierte Beispielmodul. |
| `MODDEPS` | `MODDEPS network.kmod` | Zeigt Abhängigkeiten des Moduls. |
| `MODLOAD` und `MODSTART` | `MODLOAD network.kmod` und `MODSTART network.kmod` | Fordert das Laden eines registrierten Moduls an. |
| `MODUNLOAD` und `MODSTOP` | `MODUNLOAD network.kmod` und `MODSTOP network.kmod` | Fordert das Entladen an. Abhängigkeiten oder Belegung können es verhindern. |
| `AUDIOTST` | `AUDIOTST` | Startet das Audiotestprogramm. |
| `MODPLAY` und `SIDPLAY` | `MODPLAY C:\SONG.MOD` und `SIDPLAY C:\SONG.SID` | Öffnet eine vorhandene Musikdatei im jeweiligen Player. |
| `PRINT` und `SPOOLSV` | `PRINT /?` und `PRINT AUTO C:\DATEN\NOTIZ.TXT` | Zeigt den Druckaufruf oder startet die automatische Druckverarbeitung. `SPOOLSV` ist der zugehörige Spool-Dienst, etwa bei `SPOOLSV AUTO C:\DATEN\NOTIZ.TXT`. |
| `PRINTMGR` und Druckeinstellungen | `PRINTMGR LIST` und `PRINTMGR DELETE P0000001.TXT` | Listet lokale abgeschlossene Druckaufträge. Die zweite Form bittet vor dem Löschen des angegebenen Auftrags um Bestätigung. Die Textumgebung hat daneben einen Eintrag für Druckeinstellungen. |

## Sitzungsverlauf – Anfragen, Rückmeldungen und Ergebnisse

Die folgenden Abschnitte verbinden die frühere C64-Sitzungsnotiz mit den
späteren Schritten der Textumgebung, der ReactOS-DE-GUI und des DOS Prompts.
Frühe Antworten, die im verfügbaren Chat nicht vollständig vorliegen, sind
anhand der archivierten Sitzungsnotiz und der Projektunterlagen
zusammengefasst. Die QEMU-Bilder sind anhand ihres sichtbaren Inhalts
beschrieben.


### Schnellablauf für `C:/C64/0002.D64`

#### D64 einlegen und ein BASIC-Programm speichern

Am Prompt der C64-Umgebung eingeben. Wenn das D64 bereits eingelegt und Kanal 15 geschlossen ist, direkt bei `SAVE` beginnen. Den Programmnamen bei Bedarf austauschen.

```basic
OPEN 15,8,15,"C:/C64/0002.D64"
CLOSE 15
10 PRINT "HALLO VON DISKETTE"
SAVE "HALLO",8
```

Der erste Befehl legt ein fehlendes D64 an oder öffnet ein vorhandenes gültiges D64. Gerät 8 bleibt nach `CLOSE 15` zugeordnet. Die nummerierte Beispielzeile ist nur für ein neues Beispielprogramm nötig. Bei einem bereits eingegebenen BASIC-Programm kann sofort gespeichert werden.

```basic
LOAD "$",8
LIST
```

Die Liste zeigt den Namen `HALLO` als PRG. Ein leeres Standard-D64 hat `664 BLOCKS FREE.`. Die ReactOS-DE-D64-Liste lässt das BASIC-Programm im Speicher. Ein vorhandenes PRG mit demselben Namen kann ab Stage 336 Fix 4 bewusst ersetzt werden.

```basic
SAVE "@0:HALLO",8
```

#### Nach einem Neustart laden und starten

```basic
OPEN 15,8,15,"C:/C64/0002.D64"
CLOSE 15
LOAD "HALLO",8
RUN
```

Bei unbekanntem Programmnamen vor `LOAD "HALLO",8` mit `LOAD "$",8` und `LIST` das Diskettenverzeichnis ansehen. Für dieses ReactOS DE ist auch die explizite FAT-Pfadvariante `LOAD "C:/C64/0002.D64",8` zum Einlegen verfügbar.

### 1. FTP-Upload und Bedienbarkeit des Desktops

- Eine hochgeladene Quelldatei wurde als verbindliche Basis festgelegt. Für 4,8 MB im lokalen Netz wurden zunächst 44 Sekunden gemessen. Desktop, Maus und Tastatur reagierten während des Uploads schlecht.
- Beim nächsten Versuch sank die Dauer auf rund 34 Sekunden. Der Mauszeiger ruckelte weiter. curl zeigte im Mittel `142.2k` und zuletzt `134.7k` an.
- Auf die Aufforderung „implementiere die Entkopplung“ folgte Stage 321 Fix 5. Der Supervisor verarbeitet FTP-Schreibaufträge mit Blöcken bis 32 KiB auf einem separaten Kernelstack und gibt bei längeren ATA-Wartezeiten Zeit an die Desktop-Ereignisschleife zurück. Die Version wurde als `ReactOS_DE_Stage321_Fix5_Source.zip` bereitgestellt.
- Im anschließenden Test dauerte der Upload rund 40 Sekunden, der Desktop reagierte deutlich schneller. Getestet wurde mit `/ucrt64/bin/qemu-system-i386 -m 128`. Ein weiterer Test mit einem leistungsfähigeren QEMU-Setup wurde erwogen. Ein Messwert dafür wurde im Verlauf nicht genannt.

PowerShell-Aufruf aus dem Test mit 34 Sekunden:

```powershell
curl.exe --disable-epsv --max-time 120 --user "paule32" `
  --upload-file "JUMPSTRT.DOC" `
  --write-out "`nFTP %{response_code}, Upload %{size_upload} Byte`n" `
  "ftp://192.168.10.34:2121/TEST/CURLTEST.DOC"
```

curl fragte das Passwort interaktiv ab. Der Ausschnitt der Fortschrittsanzeige zeigte `100 4.80M`, `00:34` und `134.7k`.

### 2. Times New Roman und WordPad

- Gesucht wurde Times New Roman auf dem Windows-Host. `C:\Windows\Fonts` fehlte in der normalen Verzeichnisliste, ließ sich aber direkt öffnen. Im Verlauf war die Variable einmal als `$WINDIR%\Fonts` notiert. In der klassischen Eingabeaufforderung lautet die Schreibweise `%WINDIR%\Fonts`, in PowerShell `$env:WINDIR\Fonts`.
- Es folgten Fragen zum Verzeichnis im Explorer und in einfachen Dateibetrachtern. Auch im textbasierten FAR Manager war es zunächst ausgeblendet. Mit **Strg+H** wurden die betreffenden Ordner sichtbar. Anschließend wurde nach der Installation der vorhandenen `times.ttf` unter ReactOS DE gefragt.
- **Stage 322 auf Stage 321 Fix 5.** Echte TrueType-Ausgabe in WordPad für Times New Roman und weitere TTF-Schriften. Das ausgelieferte Paket hieß `ReactOS_DE_Stage322_WordPad_TTF_Source.zip`. Die Anleitung im Paket erläutert die Auswahl der Fontdatei und der Schrift im Gast.
- **Stage 323.** Die Ausgabe wirkte wie eine Monospace-Schrift. WordPad bekam proportionale Zeichenbreiten aus den TTF-Metriken. Paket `ReactOS_DE_Stage323_WordPad_Proportional_Source.zip`.
- **Stage 324 auf Stage 323.** Kerning für TTF-Zeichenpaare wie `AV` und `To`. Der gewünschte automatische Zeilenumbruch am rechten Rand blieb ausgeschaltet. Paket `ReactOS_DE_Stage324_WordPad_Kerning_Source.zip`.
- **Stage 329.** Die WordPad-Rückfragen zum Speichern und Überschreiben sollten kompakter, verschiebbar und zur Anwendung modal sein. Für den Dialogtext wurde Arial 10 pt verlangt. Unter **Help** wurden **Application** mit **F1** für den Help Viewer und **About ...** mit „Ersteller: Jens Kallup“ beschrieben.

Für Times New Roman im Gast die vorhandene `TIMES.TTF` nach `C:\FONTS` kopieren. Für die jeweiligen Schnitte können `TIMESBD.TTF`, `TIMESI.TTF` und `TIMESBI.TTF` hinzukommen. WordPad anschließend neu öffnen und **Font → Times New Roman** wählen. Über **Font → Open TrueType Font...** lässt sich eine TTF-Datei direkt auswählen. Für die automatische Auflösung durchsucht WordPad `C:\FONTS` und `D:\WIN32\FONTS`.

### 3. Registry Editor und gemeinsame USER32-Komponenten

| Stand | Anfrage und dokumentiertes Ergebnis |
| --- | --- |
| 325 | Links eine Baumansicht für Schlüssel. Rechts die Werte mit den Spalten **Name**, **Type** und **Data**. Beide Ansichten lassen sich über einen horizontal verschiebbaren Splitter in der Breite anpassen. Die linken Kanten von **Type** und **Data** sind Spaltengrenzen zum Ziehen. |
| 326 auf 325 | Doppelklick öffnet den zum Typ passenden Dialog für `REG_SZ`, `REG_BINARY` oder `REG_DWORD`. Änderungen werden dauerhaft gespeichert. |
| 327 auf 326 | Kontextmenüs zum Anlegen, Umbenennen und Löschen von Schlüsseln und Werten. **Neu** bietet `REG_SZ`, `REG_BINARY` und `REG_DWORD`. |
| 328 auf 327 | Import und Export von `.reg`-Dateien über **File → Import .reg**, **Export All** und **Export Selected Branch**. Der Zweigexport speichert den ausgewählten Schlüssel samt Unterschlüsseln und Werten. |
| 329 auf 328 | **Strg+F** sucht nach Schlüsseln, Wertnamen und Daten. **F3** setzt die Suche fort. Kontextmenü, Labels, Eingabefelder und zentrierte Buttons sollten aus der zentralen DLL kommen. Vorgabe für Dialoge und Listen war Arial 10 pt. Die Listen sollten horizontal und vertikal scrollen. Die linke Überschrift entfiel. Dialoge sollten verschiebbar und zur Anwendung modal sein. |
| 330 auf 329 | Checkboxen für Schlüssel, Wertnamen, Daten und **Ganze Zeichenfolge vergleichen**. **F3** verwendet die zuletzt bestätigte Suchanfrage und dieselben Optionen. |
| 331 | Gemeinsame `USER32.DLL` für PE32-GUI-Programme. Kontextmenüs sollten mit `CreateMenu` erstellt werden. Die Komponenten sollten Double Buffering und Dirty Rectangles nutzen. Triple Buffering wurde bei Bedarf als Option genannt. Die Anwendung definiert die Aktionen ihrer Komponenten. |
| 332 | Die Forderung nach dem zentral gezeichneten Kontextmenü wurde wiederholt. Einträge mit Untermenü haben am rechten Rand einen Pfeil. Das Hauptmenü bleibt beim Öffnen des Untermenüs sichtbar. Platz entscheidet über die Seite des Untermenüs. |
| 333 auf 332 | Die Grenzen des sichtbaren Desktops bestimmen die Platzierung. Untermenüs dürfen über das Registry-Editor-Fenster hinausragen. Beim Schließen muss der gesicherte Pixelbereich den tatsächlich sichtbaren Hintergrund wiederherstellen, auch wenn ein anderes Fenster vorne liegt. Standardschrift für Kontextmenüs ist Arial 11 pt normal. |
| 336 | Dauerhafte Pattern-Hintergründe und Win32-Registry-Zugriff für PE32-Programme. Die Dokumentation benennt `HKCU\Control Panel\Desktop\Pattern` als `REG_BINARY`. `KERNEL32.DLL` lädt `ADVAPI32.DLL` über `LoadLibraryA`. Belegt sind `RegOpenKeyExA`, `RegCreateKeyExA`, `RegQueryValueExA`, `RegSetValueExA` und `RegCloseKey`. |

#### Beispiele für Registry-Werte

| Name | Type | Data |
| --- | --- | --- |
| (Standard) | `REG_SZ` | `(not set)`, solange kein Standardwert gesetzt ist |
| Beispieltext | `REG_SZ` | String mit Nullterminator |
| Beispielbytes | `REG_BINARY` | `00 11 AB FF` mit einem Byte pro Hexgruppe |
| Beispielzahl | `REG_DWORD` | 32-Bit-Wert `0x00000000 (0)` |

#### Bild 1 · QEMU mit Registry Editor und RDP-Statistik

Im Hintergrund steht der Registry Editor mit seinem damaligen Baum und der rechten Überschrift „Name : Data“. Davor liegt das Fenster **RDP-Statistik**. Seine graue, plastisch abgesetzte Tabellenkopfzeile war die optische Vorlage für die Registry-Liste. Die sichtbaren RDP-Spalten heißen **Benutzer**, **FPS**, **Gesendet (Byte)**, **Byte/s**, **Kompr. %** und **Limit FPS**. Die Konten werden als offline gezeigt.

### 4. IDE/FAT32 und ISO-Build

#### C: im Gast zunächst nicht erreichbar

Der eingehängte Datenträger war `dbase-dos-repariert.img`, ein FAT32-Superfloppy-Image am primären IDE-Slave.

```text
-drive file=dbase-dos-repariert.img,format=raw,if=ide,index=1
```

Der Host-Test `python tools/diskinfo115.py "dbase-dos-repariert.img"` meldete:

```text
Image: dbase-dos-repariert.img
Size: 536870912 bytes; sectors: 1048576
OEM: b'REDE2026'; volume ID: 52454445
BPB hidden sectors: 0; BPB sectors: 1048576
FAT32: 2 FAT copies, 1025 sectors/FAT, 8 sectors/cluster, 130811 data clusters
Boot sector, FAT geometry and mirrors: OK
This is a mount preflight, not a complete file-chain check.
No image modifications performed.
```

#### Bild 2 · QEMU mit `ATA IDENTIFY failed`

Im DOS Prompt erscheint nach `DIR` die Meldung `C: not mounted` und `ATA IDENTIFY failed (IDE primary slave)`. `DISKINFO C:` zeigt „Primary IDE slave: read-only diagnostic“, `Sectors: 0`, die ATA-Diagnose `236/88/0/4`, `ATA phase: 2` und `Volume unchanged.`. Stage 330 Fix 1 dokumentiert die IDE-Anlaufkorrektur. Ausgeliefert wurde `ReactOS_DE_Stage330_Fix1_IDE_Source.zip`.

#### Gepackter Kernel über BIOS-Staging-Budget

Der gemeldete ISO-Build nutzte:

```text
python build.py --stage 30 --pack-pe --rdp 16 --pack-kernel lzma --pack-native lzma
```

| Messgröße aus dem Build | Wert |
| --- | --- |
| Legacy `ping.exe` | 1024 → 1024 Byte `.text` |
| Native Image | 139.940 / 196.608 Byte, 56.668 Byte Reserve |
| Native BSS | 241.768 / 262.144 Byte, 20.376 Byte Reserve |
| Boot-Decoder-Erweiterung | 6.010 Code-Bytes, 16 Sektoren |
| Ring-3-Shell-Dienst | 247.025 Byte an `0x12fba0` |
| Kernel einschließlich Shell-Dienst | 442.513 / 458.752 Byte, 16.239 Byte Reserve |
| Gepackter Kernel | 198.764 / 196.608 Byte, 2.156 Byte über Budget |

Der Fehler lautete `Packed kernel needs 198764 bytes; BIOS staging budget is 196608 bytes`. Der fehlgeschlagene Build ließ das bisherige ISO bestehen. Die dazugehörige Quellcodeversion war `ReactOS_DE_Stage330_Fix2_BIOS_Kernel_Source.zip`.

Fix 2 vergrößerte den BIOS-Ladebereich auf 416 Sektoren beziehungsweise 212.992 Byte. Die Anleitung nennt für den ISO-Neubau mit dem aktualisierten Bootdatenträger folgenden Befehl.

```sh
python build_iso.py --stage 30 --rebuild --pack-pe --rdp 16 --pack-kernel lzma --pack-native lzma
```

### 5. Wechsel zur C64-Umgebung

Die Projektvorgabe für diese und künftige Änderungen war, bestehende und neue Markdown-Dateien unter `docs/` und Python-Dateien mit dem Muster `test_*.py` unter `tests/` abzulegen.

| Basis → Stand | Anfrage und dokumentiertes Ergebnis |
| --- | --- |
| C64-Diskettenanbindung → 334 | Beim Start der C64-Umgebung das FAT32-Laufwerk einbinden. BASIC soll ein Standard-D64 als gewöhnliche Datei unter `C:\C64\D64_0001.D64` anlegen und später laden können. |
| 334 → 335 | `LOAD "$",8` und `LIST` zeigen Titel, Dateinamen und freie Blöcke des D64. Ein frei gewählter Name wie `OPEN 15,8,15,"C:\C64\D64_0002.D64"` soll das gewünschte Image öffnen oder anlegen. |
| 335 → 336 | `S0:` löscht PRGs und `R0:` benennt sie um. Die Befehle gehen an Laufwerk 8, Kanal 15. In derselben Anfrage wurden dauerhafte Desktop-Pattern und die Win32-Registry-API verlangt. |
| 336 → Fix 1 | Bei `OPEN 15,8,15,"C:/C64/D640002.D64"` trat `DISK ERROR` auf. Die Fassung prüft die FAT32-Verzeichnisabfragen getrennt und unterstützt `/` und `\`. `D640002.D64` und `D64_0002.D64` sind unterschiedliche Dateinamen. |
| Fix 1 → Fix 2 | Nach `?DISK ERROR: CREATE D64 TEMP` wurde das Erstellen auf eine zunächst unverbundene FAT32-Clusterkette umgestellt. Der endgültige Verzeichniseintrag erscheint erst nach dem Schreiben der Daten. |
| Fix 2 → Fix 3 | Auch `SAVE`, `R0:` und `S0:` ohne benannte temporäre Dateien. Die bisherige D64-Datei bleibt verfügbar, bis die neue Clusterkette vollständig geschrieben und der Verzeichniseintrag umgestellt ist. |
| Fix 3 → Fix 4 | `SAVE "@0:NAME",8` überschreibt ein vorhandenes PRG ohne temporäre Datei. |
| Fix 4 → Fix 5 | `C0:NEU=ALT` kopiert ein PRG samt Ladeadresse. **NEU** steht links vom Gleichheitszeichen. |
| Fix 5 → Fix 6 | `V0:` prüft die Blockbelegung und baut die BAM bei Bedarf neu auf. Keine benannte temporäre Datei. Ein bereits korrektes Image meldet `D64 BAM OK`. |
| Fix 6 → Fix 7 | `INPUT#15,E,M$,T,S` liefert Fehlernummer, Meldung, Spur und Sektor. Das Lesen setzt den Status auf `0,OK,0,0` zurück. |
| Fix 7 → Fix 8 | `C:/C64` war sichtbar und lesbar. Das Anlegen von `0002.D64` meldete dennoch `?DISK ERROR: WRITE D64`. Der native ATA-Treiber erhielt das längere Abfragebudget des DOS-Treibers. Der D64-Datenpfad führt je zusammenhängendem FAT32-Bereich einen Cache-Flush durch, bevor der Bereich in die FAT eingetragen wird. |

#### Bild 3 · QEMU mit `FAT mirror mismatch`

Nach dem ersten D64-Öffnungsfehler zeigte ein weiterer DOS-Prompt-Screenshot `C: not mounted` und `FAT mirror mismatch`. `DISKINFO C:` meldete das Laufwerk am primären IDE-Slave, `Sectors: 1048576`, `Failure LBA: 1073` und `Volume unchanged.`. Diese Ausgabe stammt aus dem Gast. Die weiter oben festgehaltene Meldung „mirrors: OK“ stammt aus einem separaten früheren Host-Preflight. Beide Beobachtungen gehören zu unterschiedlichen Prüfzeitpunkten.

Für diesen Fall wurde das vorhandene Host-Werkzeug `tools/repair_fat.py` geprüft. Es kann die FAT-Kopien bei gestopptem QEMU zunächst lesend vergleichen. Mit `--output` schreibt es ein separates Image und lässt die Eingabedatei bestehen. Die Prüfung dieses Ablaufs erfolgte mit einem künstlich erzeugten Fehlerbild.

#### BASIC-Beispiele zum Verwalten des D64

```basic
OPEN 15,8,15,"N0:START,01"
CLOSE 15
```

Das Beispiel erzeugt bei Bedarf das Standardimage `D64_0001.D64` mit Diskettentitel `START` und ID `01`. Mit explizitem Pfad und eigener ID:

```basic
OPEN 15,8,15,"N0:ZWEITE,02,C:\C64\D64_0002.D64"
CLOSE 15
```

Befehle für ein bereits eingelegtes D64:

```basic
OPEN 15,8,15
PRINT#15,"C0:NEU=HALLO"
PRINT#15,"R0:GRUSS=NEU"
PRINT#15,"S0:GRUSS"
PRINT#15,"V0:"
INPUT#15,E,M$,T,S
PRINT E;M$;T;S
CLOSE 15
```

Das Beispiel liest den Status von `V0:`. Für den Status eines einzelnen Befehls folgt `INPUT#15` direkt auf diesen Befehl. Beispiel als nummeriertes BASIC-Programm:

```basic
10 OPEN 15,8,15
20 PRINT#15,"V0:"
30 INPUT#15,E,M$,T,S
40 PRINT E;M$;T;S
50 CLOSE 15
```

Weitere im Projekt dokumentierte Befehle sind `LOAD "*",8` zum Laden des ersten geschlossenen PRG und `OPEN 15,8,15,"X:DETACH":CLOSE 15` zum Auswerfen des Images. `NEW` löscht das BASIC-Programm aus dem Arbeitsspeicher, die Diskette bleibt eingelegt.

#### Fix 8 und Prüfung

Der alte native ATA-Schreibpfad brach im Test bei einem simulierten langsamen Flush ab. Der geänderte Treiber bestand denselben Test. Der genaue Befehl `OPEN 15,8,15,"C:/C64/0002.D64"` wurde mit 512-MiB-FAT32-Geometrie im Test erfolgreich geprüft. Das D64 umfasst 174.848 Byte in 35 Spuren. Der native 32-Bit-Build war erfolgreich. Der Test auf dem konkreten QEMU-Image des Nutzers blieb offen.

| Bildschirmmeldung | Betroffener Schritt |
| --- | --- |
| `DISK ERROR: FAT32 DIRECTORY` | FAT32-Verzeichnis lesen oder prüfen |
| `DISK ERROR: FIND D64 DIR SLOT` | Verzeichniseintrag für ein neues D64 suchen oder Platz schaffen |
| `DISK ERROR: WRITE D64` | D64-Nutzdaten schreiben |
| `DISK ERROR: FLUSH D64` | ATA-Schreibcache vor dem Eintragen der FAT32-Cluster sichern |
| `DISK ERROR: READ FAT32 TABLE` | FAT32-Belegung lesen |
| `DISK ERROR: FAT32 MIRROR MISMATCH` | Abweichende FAT32-Kopien beim Reservieren |
| `DISK ERROR: WRITE FAT32 TABLE` | FAT32-Belegung schreiben |
| `DISK ERROR: WRITE D64 DIR ENTRY` | Verzeichniseintrag schreiben |
| `DISK FULL ERROR: FAT32` | Zu wenig freie Cluster im äußeren Image |
| `WRITE PROTECT ERROR` | Datenträger oder Datei ist schreibgeschützt |

Nach fehlgeschlagenem `OPEN` kann der Befehlskanal ohne Dateinamen geöffnet und der gespeicherte Fehler abgefragt werden:

```basic
OPEN 15,8,15
INPUT#15,E,M$,T,S
PRINT E;M$;T;S
CLOSE 15
```

Bei einem D64-Datenschreibfehler benennt der Status den ersten D64-Block des betroffenen 512-Byte-FAT32-Sektors. Ein Fehler auf Ebene der FAT-Tabelle oder des Flushs hat keine eindeutige D64-Adresse und verwendet daher `0,0`.

#### Die letzten beiden Fragen

1. **Wie lässt sich ein BASIC-Programm im gerade eingelegten D64 speichern?** Bei geöffnetem Befehlskanal zuerst `CLOSE 15`, dann `SAVE "HALLO",8`. `LOAD "$",8` und `LIST` zeigen den gespeicherten Namen. Zum Überschreiben wurde `SAVE "@0:HALLO",8` genannt.
2. **Wie lässt sich das Programm nach dem Neustart wieder laden und starten?** D64 über den FAT32-Pfad einlegen, Kanal 15 schließen, `LOAD "HALLO",8` ausführen und danach `RUN`.

### 6. Quellcodepakete und Referenzen

Bei Änderungen war wiederholt die jeweils ausdrücklich genannte Stage oder die hochgeladene Datei als verbindliche Basis und die vollständige Ausgabe als Quellcode-ZIP gewünscht. Die im Arbeitsbereich belegten Paketnamen sind chronologisch aufgeführt.

| Bereich | Paketnamen |
| --- | --- |
| FTP | `ReactOS_DE_Stage321_Fix4_Source.zip`, `ReactOS_DE_Stage321_Fix5_Source.zip` |
| WordPad | `ReactOS_DE_Stage322_WordPad_TTF_Source.zip`, `ReactOS_DE_Stage323_WordPad_Proportional_Source.zip`, `ReactOS_DE_Stage324_WordPad_Kerning_Source.zip` |
| Registry Editor | `ReactOS_DE_Stage325_Registry_Editor_Source.zip`, `ReactOS_DE_Stage326_Registry_Value_Editor_Source.zip`, `ReactOS_DE_Stage327_Registry_Context_Menus_Source.zip`, `ReactOS_DE_Stage328_Registry_REG_Import_Export_Source.zip`, `ReactOS_DE_Stage329_Registry_Search_WordPad_Source.zip`, `ReactOS_DE_Stage330_Registry_Search_Options_Source.zip` |
| IDE und BIOS | `ReactOS_DE_Stage330_Fix1_IDE_Source.zip`, `ReactOS_DE_Stage330_Fix2_BIOS_Kernel_Source.zip` |
| USER32 und Desktop | `ReactOS_DE_Stage331_Registry_USER32_Source.zip`, `ReactOS_DE_Stage332_Registry_USER32_Context_Menu_Source.zip`, `ReactOS_DE_Stage333_Registry_Desktop_Context_Menu_Source.zip` |
| D64-Korrekturen | `ReactOS_DE_Stage336_Fix1_C64_D64_Open_Source.zip`, `ReactOS_DE_Stage336_Fix2_C64_D64_Create_Source.zip`, `ReactOS_DE_Stage336_Fix3_C64_D64_Update_Source.zip`, `ReactOS_DE_Stage336_Fix4_C64_D64_Save_Replace_Source.zip`, `ReactOS_DE_Stage336_Fix5_C64_D64_Copy_Source.zip`, `ReactOS_DE_Stage336_Fix6_C64_D64_Validate_Source.zip`, `ReactOS_DE_Stage336_Fix7_C64_D64_DOS_Status_Source.zip`, `ReactOS_DE_Stage336_Fix8_C64_D64_Write_Source.zip` |

- Das frühere Dateiverzeichnis des Chats enthielt zusätzlich die FTP-Basisarchive Stage 321 Fix 2/Fix 3, `ReactOS_DE_Stage321_Project369_Source(1).zip` und Begleitdokumente zu früheren Projekten. Für die inhaltliche Chronik wurden die jeweils einschlägigen Versionsdokumente verwendet.
- Im Quellcodearchiv stehen die technischen Details in `docs/C64_D64_384.md`, `docs/STAGE336_C64_REGISTRY.md`, `docs/ATA381.md`, `docs/FTP_FIX5.md` sowie in den `WORDPAD*.md`- und `REGEDIT*.md`-Dokumenten.


### Rückkehr zur dBASE-Textumgebung und zur GUI – Stage 337 bis 339

| Anfrage oder Rückmeldung | Ergebnis im Projekt |
|---|---|
| Calculator, Puzzle, Calendar und ASCII Table wurden ab 132×43 rechts und unten abgeschnitten. | Stage 337 berücksichtigte die nutzbare Textfläche bei größeren Auflösungen. Der Anwender bestätigte die Korrektur. |
| Paint als PE32-Programm sollte Scrollbalken aus `USER32.DLL` und Menüs aus `CreateMenu` verwenden. | Stage 338 führte den gewünschten gemeinsamen UI-Pfad weiter. Beim Menüwechsel sollten nur die betroffenen Rechtecke gesichert, gezeichnet und wiederhergestellt werden. Gewünscht waren Double Buffering, Dirty Rectangles und Arial 10 pt für Button, Menü, ComboBox, GroupBox, RadioButton, Label und Edit. |
| Für die dBASE-Textumgebung wurde ein Softwareinterrupt `INT 21h` mit Start und Ende eines Prozesses verlangt. | Stage 339 exportiert `StartProcess` und `ExitProcess` über `D:\DBASE\KERNEL32.DLL`. Die ReactOS-DE-GUI verwendet ihre eigene `D:\WIN32\KERNEL32.DLL`. Der Textpfad trägt den Exitcode an den Elternprozess zurück. |
| Die Registerdiskussion nannte zuerst `AX=004Ch` und `AX=104Ch` für den Code `10h`. Schließlich sollte `AX=4C10h` beim Elternprozess `EAX=00000010h` ergeben. | Die klassische DOS-Form verwendet `AH=4Ch` als Funktion und `AL` für den 8-Bit-Code. Das Kind beendet sich, der Elternprozess erhält den Code. Die Projekt-DLL bietet zusätzlich den vollen 32-Bit-Rückgabewert. `ExitProcess(0x10)` ist die entsprechende DLL-Form für den Aufrufer. |
| Gewünscht waren getrennte KERNEL32-Dateien für Text- und Grafikumgebung. | Beide behalten den jeweiligen PE-Importnamen `KERNEL32.DLL`. Der Softwareinterrupt gehört zum Textpfad. |

**Beispiele · Prozess-Rückgabecode**

~~~asm
mov ax, 4C10h
int 21h
~~~

~~~text
DOS21 RUN D:\DBASE\TUI\RET8.EXE
ERRORLEVEL
~~~

Der Aufrufer sieht dezimal `16`. Der alte Testpfad unter `D:\DBASE` ist als
Alias im ISO vorgesehen. `D:\DBASE\TUI\PROC386.EXE` demonstriert zusätzlich
den 32-Bit-Code über die DLL. Einzelheiten stehen im Archiv in `docs/DOS21_386.md`.

### Batch und FOR – Stage 340 bis 355

| Stand und Basis | Anfrage und Rückmeldung | Ergebnis und Beispiel |
|---|---|---|
| **340** | DOS-Prompt soll `ERRORLEVEL` und `IF` unterstützen. Der gewünschte Ablauf startete mit `ECHO ON`, setzte ein EXE ab, verzweigte über `GOTO ERROR` oder `GOTO OK` und gab eine Fehlermeldung aus. `ECHO OFF` sollte Befehlszeilen ausblenden. | Batch-Starter, `ERRORLEVEL`, klassisches `IF ERRORLEVEL n`, erweiterter Vergleich, `ELSE`, Label und `GOTO`. Der Rückgabewert des synchron gestarteten DOS32-Programms kommt beim Aufrufer an. Das vollständige Beispiel steht oben in der DOS-Referenz. |
| **341 aus 340** | `CALL` für Batch-Dateien mit `%1` bis `%9`. `EXIT /B 16` sollte zum Aufrufer zurückkehren. | `CALL KIND.BAT zehn zwanzig` gibt dem Kind seine Parameter. `EXIT /B 16` setzt beim Aufrufer den Wert 16. |
| **342 aus 341** | Mehr als neun übergebene Parameter nacheinander lesen. | `SHIFT` rückt den nächsten Parameter in das Fenster `%1` bis `%9`. |
| **343 aus 342** | `IF "%1"=="" GOTO ENDE`, eine gewöhnliche FOR-Schleife, `PAUSE`, `%CD%` und `SET` einschließlich verkettbarer PATH-Einträge. `PAUS > nul:` wurde zu `PAUSE >nul:` korrigiert. | Leervergleich und Parameterablauf, normales `FOR`, Pause mit oder ohne Meldung, Arbeitsverzeichnis und Variablenerweiterung. `SET var=` entfernt die Belegung. Das Beispiel mit `C:\TEST;E:\MIL;D:\EMIL` steht oben. Nicht gefundene Programme und ungültige Einträge werden gemeldet. |
| **344 aus 343** | Numerische Schleife mit Startwert, Schrittweite und Endwert. | `FOR /L %%i IN (1,1,10) DO ECHO %%i` gibt 1 bis 10 aus. |
| **345 aus 344** | Textdateien zeilenweise mit `tokens=` und `delims=` auswerten. | `FOR /F "tokens=1,2 delims=," %%A IN (DATEN.TXT) DO ECHO %%A %%B`. |
| **346 aus 345** | Kopfzeilen überspringen und das Kommentarzeichen festlegen. | `skip=` und `eol=` gelten bei jeder Eingabedatei. Beispiele stehen oben. |
| **347 aus 346** | Die Ausgabe von `DIR` und anderen Befehlen als FOR-Eingabe verwenden. | `FOR /F "delims=" %%A IN ('DIR') DO ECHO %%A`. |
| **348 aus 347** | Eine Zeichenfolge direkt in `IN (...)` angeben. | `FOR /F "tokens=1,2 delims=," %%A IN ("eins,zwei") DO ECHO %%A %%B` gibt `eins zwei` aus. Bei einem Dateinamen in doppelten Anführungszeichen wird `usebackq` verwendet. 57 DOS-Prompt-Tests bestanden. |
| **349 aus 348** | `IN (*.TXT)` sollte mehrere Dateien der Reihe nach verarbeiten. Bei `TBLEDIT.EXE` aus `D:\DBASE` erschien „DOS32 application detected: unsupported standalone format or argument“. Der Tabelleneditor sollte selbstständig und vom Prompt startbar sein. | Dateimuster `*` und `?` werden in FOR /F aufgelöst. `TBLEDIT.EXE` startet als eigener PE32-Prozess über den dafür vorgesehenen Fenstermodulpfad. Ohne Argument erscheint die DBF-Auswahl. Eine Datei wie `C:\DATEN\KUNDEN.DBF` kann direkt übergeben werden. 60 DOS-Prompt-Tests und der Starttest bestanden. |
| **350 aus 349** | `FOR /R C:\DATEN %%A IN (*.TXT) DO ECHO %%A` durchsucht Unterverzeichnisse. Der Tabelleneditor soll in der Textumgebung und der GUI verfügbar sein. Programme sollten unter `D:\DBASE\TUI` und `D:\DBASE\GUI` zusammenstehen. | Rekursive Dateisuche mit vollständigen Pfaden. Getrennte Text- und Grafikversionen des Tabelleneditors. Die GUI-Verzeichnisse führen `DBIDE.EXE`, `DBASEW.EXE`, `DBRUN.EXE` und `TBLEDIT.EXE`. Frühere Startpfade sind als kompatible Zugänge vorgesehen. 62 DOS-Prompt-Tests bestanden. Der GUI-Hosttest öffnete und speicherte eine DBF. Der ältere MDI-Test scheiterte auch auf Stage 349. |
| **351 aus 350** | `FOR /D %%A IN (C:\DATEN*) DO ECHO %%A` sollte Verzeichnisse ausgeben. | Die Suche berücksichtigt passende Ordner auf der angegebenen Ebene. 64 DOS-Prompt-Tests und der CD-Integrationstest bestanden. |
| **352 aus 351** | `FOR /D /R C:\ %%A IN (DATEN*) DO ECHO %%A` sollte auch passende Ordner in allen Unterordnern finden. | `/D /R` und `/R /D` geben die vollständigen Pfade passender Verzeichnisse aus. Die Durchsuchung läuft auch unter anders benannten Elternordnern weiter. 66 DOS-Prompt-Tests und der CD-Integrationstest bestanden. |
| **353 aus 352** | `%%~fA` für den vollständigen Pfad, `%%~dpA` für Laufwerk und Ordner sowie `%%~nxA` für den Namen mit Erweiterung. | Die Modifikatoren berücksichtigen Anführungszeichen, relative Pfade und das aktuelle Verzeichnis des jeweiligen Laufwerks. 68 DOS-Prompt-Tests und der CD-Integrationstest bestanden. |
| **354 aus 353** | `%%~zA`, `%%~tA` und `%%~aA`. Außerdem eine Markdown-Dokumentation der Anfragen, Ergebnisse, Beispiele und Erklärungen bis einschließlich dieses Stands. | Größe in Byte, Änderungsdatum mit Uhrzeit und Attributmaske im DOS Prompt. Die Formate und ausführbare Beispiele stehen in der Referenz. Diese Datei liegt auch im Quellcodearchiv unter `docs/`. |
| **355 aus 354** | Kombinierte FOR-Modifikatoren wie `%%~ftzaA`, Auswahl und Zwischenablage für einzeilige GUI-Edits. Stage-354-Dokumentation als Kopie behalten und den Sitzungsverlauf bis Stage 355 fortführen. Die Anfrage umfasste außerdem ein vollständiges Quellcode-ZIP, beide Markdown-Dokumente im OneDrive-Ordner `/ChatGPT` und ein GitHub-Release im Repository `paule32/ReactOS_WinDE`. | Die FOR-Ausgabe übernimmt die Reihenfolge der Modifikatoren. `USER32.DLL` verarbeitet Maus- und Tastaturauswahl sowie die Liste der Zwischenablage-Kürzel zentral. |

**Beispiel · Von der Verzeichnissuche zur Metadatenausgabe**

~~~bat
@ECHO OFF
FOR /R C:\DATEN %%A IN (*.TXT) DO ECHO [%%~fA] [%%~zA] [%%~tA] [%%~aA]
~~~

Die Suche liefert pro passender Datei eine Zeile. Bei der Verzeichnissuche
mit `FOR /D /R` werden die zugehörigen Verzeichnisattribute ausgegeben.

### Prüfung von Stage 354

Die 70 DOS-Prompt-Tests bestanden. Die Host-Tests für FAT32, CD und
USB-Wechselmedien prüften die Metadaten über die Dateisystemdienste.
Der vollständige PE32- und ISO-Build sowie ein Start in QEMU stehen aus.

### ReactOS DE GUI – einzeilige Edit-Felder in Stage 355

| Bedienung | Auswirkung |
|---|---|
| Ein Klick auf den Text | Hebt die Auswahl auf und setzt den Cursor an die zugehörige Zeichenposition. Der Text bleibt erhalten. |
| Doppelklick auf ein unmarkiertes Wort | Markiert das Wort unter dem Mauszeiger. |
| Erneuter Doppelklick auf den markierten Text | Markiert das ganze Feld. |
| `Umschalt+←` oder `Umschalt+→` | Erweitert oder verkleinert die Auswahl vom ursprünglichen Cursorstand aus. Das funktioniert auch ab `Ende` oder `Pos1`. |
| `Strg+A` | Markiert den gesamten Inhalt. |
| `Strg+X` | Kopiert die Auswahl in die Zwischenablage und entfernt sie aus dem Feld. |
| `Strg+C` oder `Strg+Einfg` | Kopiert die Auswahl in die Zwischenablage. Der Text bleibt erhalten. |
| `Strg+V` oder `Umschalt+Einfg` | Fügt verfügbaren Text am Cursor ein. Eine aktive Auswahl wird ersetzt. Das Feld übernimmt Text bis zum ersten Zeilenumbruch und bis zur Kapazitätsgrenze. |

**Beispiel · Ein Wort mit der Maus auswählen**

Doppelklick auf `Bericht` im Feld `Monatlicher Bericht` wählt `Bericht`
aus. Ein weiterer Doppelklick auf `Bericht` markiert `Monatlicher Bericht`.
Ein einzelner Klick zwischen `Monatlicher` und `Bericht` hebt die Auswahl
auf und setzt den Cursor an diese Position.

**Beispiel · Auswahl mit den Pfeiltasten kopieren**

In `Bericht2026` markiert `Ende` gefolgt von viermal `Umschalt+←` die
Ziffern `2026`. `Strg+Einfg` kopiert sie. In einem anderen Edit-Feld fügt
`Umschalt+Einfg` sie an der Cursorposition ein. Mit `Pos1` und
`Umschalt+→` beginnt die Auswahl am linken Rand.

Die Funktionen liegen in `USER32.DLL` und gelten für deren einzeilige
`EDIT`- und `SpinEdit`-Komponenten. Die Änderung der Auswahl invalidiert
das Rechteck des Felds im vorhandenen gepufferten Zeichenpfad.

### Prüfung von Stage 355

Die 70 DOS-Prompt-Tests bestanden. Der USER32-Hosttest prüfte Doppelklick,
Einzelklick, Auswahl in beiden Richtungen, die Zwischenablage-Kürzel und
das Dirty Rectangle des Feldes. Die Tests für den Display-Dialog, dessen
Desktop-Anbindung und den Dateidialog bestanden ebenfalls. Ein
vollständiger ISO-Build und ein QEMU-Test stehen aus.

### Unterlagen zu dieser Sitzung

- Früher wurde die Zusammenfassung der D64-Befehle als
  `c64_open_save_load.zip` für `/ChatGPT` in OneDrive angefordert.
  Die ZIP-Datei und ihre Markdown-Fassung sind im Arbeitsbereich belegt.
- Die jeweilige ausdrücklich genannte Stage oder hochgeladene Datei
  war die verbindliche Bearbeitungsbasis. Die Ausgaben waren jeweils
  als vollständiges Quellcode-ZIP gewünscht.
- In den ZIPs liegen die projektbezogenen Markdown-Dateien in `docs/`
  und Python-Testmodule mit dem Muster `test_*.py` in `tests/`.
- Die Tests der letzten DOS-Stages wurden als Host-Tests durchgeführt.
  Für die gemeldeten Änderungen waren ein vollständiger ISO-Build und
  ein Lauf in QEMU weiterhin gesondert zu prüfen.
