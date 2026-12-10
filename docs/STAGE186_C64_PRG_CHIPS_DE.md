# ReactOS DE – Stage 186: C64 BASIC, PRG-Dateien und Hardware

Die formatierte Stage 185 wurde als verbindliche Basis verwendet. Der BASIC-Interpreter wurde um Fließkommazahlen, Integer- und String-Variablen, INPUT/GET sowie das permanente Speichern und Laden tokenisierter PRG-Dateien erweitert. Zusätzlich stehen erste funktionale Modelle von VIC-II, SID, CIA1 und CIA2 zur Verfügung.

Dies ist die deutsche Markdown-Fassung des Stage-186-Releaseberichts. Die technischen Details der ursprünglichen englischen Dokumentation bleiben in [STAGE186_C64_PRG_CHIPS.md](STAGE186_C64_PRG_CHIPS.md) erhalten. Die interaktiven Chat-Vorschauen wurden durch statische Grafiken mit hellen Dokumenthintergründen ersetzt; die C64-Bildschirmfarben sind absichtlich unverändert. Vier Bildschirmabbildungen stammen aus dem tatsächlichen Stage-186-RGB565-Host-Renderer und sind keine QEMU-Screenshots. Die übrigen Bilder sind schematische Vektorgrafiken.

Das Stage-186-Quellcodearchiv `ReactOS_WinDE_stage186_source.zip` umfasst 1.016 Archiveinträge (1,86 MiB). Laut Releasebericht wurden alle 1.008 Einträge des Ausgangsarchivs beibehalten, acht Dateien geändert und acht hinzugefügt. Die ZIP-Integritätsprüfung war erfolgreich.

## 1. Datentypen und Variablen

| Variable | Typ | Größe |
| --- | --- | --- |
| `A` | Fließkommazahl (IEEE 754 Double) | 8 Bytes |
| `A%` | Vorzeichenbehafteter Integer | 2 Bytes |
| `A$` | PETSCII-Zeichenkette | Bis zu 255 Bytes |

Die ersten beiden Zeichen eines Variablennamens sind signifikant. Es gibt getrennte Speicher für 962 numerische und 962 Integer-Variablenplätze sowie 32 gleichzeitig belegbare String-Variablen.

```basic
A = 3.14159265
A% = 1234
A$ = "COMMODORE 64"
PRINT A
PRINT A%
PRINT A$
```

### Fließkommaarithmetik

```basic
A = 1.25E3
B = 2.5E-3
PRINT A*B
PRINT 2^8
PRINT SQR(2)
PRINT LOG(10)
PRINT EXP(2)
```

![Fließkomma-BASIC auf dem echten Stage-186-Renderer](images/stage186/floating-point.png)

| Funktion | Beschreibung |
| --- | --- |
| `ABS(X)` | Absolutbetrag |
| `INT(X)` | Abrunden |
| `SGN(X)` | Vorzeichen |
| `SQR(X)` | Quadratwurzel |
| `LOG(X)` | Natürlicher Logarithmus |
| `EXP(X)` | Exponentialfunktion |
| `LEN(A$)` | Länge einer Zeichenkette |
| `ASC(A$)` | PETSCII-Code |
| `VAL(A$)` | Zeichenkette in Zahl umwandeln |
| `STR$(X)` | Zahl als Zeichenkette |
| `CHR$(X)` | PETSCII-Zeichen erzeugen |
| `LEFT$(A$,N)` | Linker Teil einer Zeichenkette |
| `RIGHT$(A$,N)` | Rechter Teil einer Zeichenkette |
| `MID$(A$,P,N)` | Teilzeichenkette |

## 2. String-Variablen

Zeichenketten unterstützen Zuweisung, Verkettung, Teilzeichenketten und Vergleiche innerhalb von IF-Anweisungen. Eingebettete Nullbytes sind zulässig.

```basic
10 A$="COMMODORE"
20 B$="64"
30 C$=A$+" "+B$
40 PRINT C$
50 PRINT LEN(C$)
60 PRINT LEFT$(C$,9)
70 PRINT RIGHT$(C$,2)
80 END
RUN
```

![String-Funktionen und ihre tatsächliche Ausgabe](images/stage186/string-variables.png)

Die Ausgabe zeigt `COMMODORE 64`, die Länge 12, `COMMODORE` und `64`.

## 3. INPUT und GET

### INPUT – Eingabe mit Warten

```basic
10 INPUT "DEIN NAME";N$
20 INPUT "DEIN ALTER";A
30 PRINT "HALLO "+N$
40 PRINT "DU BIST";A;"JAHRE ALT"
50 END
RUN
```

![INPUT-Beispiel: PAUL, 42](images/stage186/input-example.png)

Der Interpreter wartet ohne Blockierung der Kernel-Eingabeschleife. INPUT in Programmen unterstützt bis zu acht skalare Eingabeziele und optionale Prompts. Ungültige numerische Felder verlangen eine erneute Eingabe.

### GET – Eingabe ohne Warten

```basic
10 PRINT "PRESS ANY KEY"
20 GET A$
30 IF A$="" THEN 20
40 PRINT "KEY: "+A$
50 END
RUN
```

GET nutzt eine FIFO mit 16 Tastaturzeichen. Ohne Zeichen liefert GET eine leere Zeichenkette oder bei numerischen Zielen null. ESC oder CTRL+C bricht auch wartende oder laufende Programme ab.

## 4. LOAD und SAVE auf FAT32

![FAT32-Verzeichnisstruktur](images/stage186/fat32-tree.svg)

Programme werden auf dem bestehenden, schreibbaren FAT32-Datenträger-Image gespeichert, nicht auf dem ISO. Das Verzeichnis `/C64` wird beim ersten erfolgreichen SAVE automatisch angelegt; das Medium wird nicht automatisch formatiert.

```basic
10 PRINT "HELLO WORLD!"
20 GOTO 10
SAVE "HELLO",8
```

Datei: `C:/C64/HELLO.PRG`.

```basic
NEW
LOAD "HELLO",8
LIST
RUN
```

Alternativ: `LOAD "HELLO.PRG",8,0`.

```basic
SAVE "@0:HELLO",8
```

`@0:` erlaubt explizites Überschreiben; sonst wird `?FILE EXISTS ERROR` gemeldet. Dateinamen sind auf FAT32 8.3 begrenzt. LOAD/SAVE stehen zunächst nur im Direktmodus zur Verfügung. Beim Überschreiben wird in-place geschrieben; ein Strom- oder I/O-Fehler kann die Datei beschädigen.

## 5. Tokenisierte PRG-Dateien

![PRG-Layout](images/stage186/prg-layout.svg)

Das Standard-BASIC-V2-PRG-Format nutzt Ladeadresse `$0801`, verkettete Programmzeilen, Zeilennummern, Tokens und Nullabschluss. Beispiel `10 PRINT "HI"` und `20 REM PRINT`:

```text
01 08 0C 08 0A 00 99 20 22 48 49 22 00
18 08 14 00 8F 20 50 52 49 4E 54 00 00 00
```

| BASIC-Schlüsselwort | Token |
| --- | --- |
| END | `$80` |
| FOR | `$81` |
| NEXT | `$82` |
| INPUT | `$85` |
| GOTO | `$89` |
| RUN | `$8A` |
| REM | `$8F` |
| LOAD | `$93` |
| SAVE | `$94` |
| POKE | `$97` |
| PRINT | `$99` |
| GET | `$A1` |
| NEW | `$A2` |

Die vollständige Standard-Token-Tabelle `$80`–`$CB` ist hinterlegt; nicht jedes speicherbare Token wird schon ausgeführt. Beim Laden wird die komplette Verkettung geprüft, bevor das aktuelle Programm ersetzt wird. Beschädigte Dateien werden abgewiesen. Maschinenprogramme und fremde Ladeadressen werden noch nicht unterstützt.

## 6. Virtuelle C64-Hardware

![Abgeschirmter Adressraum und Chips](images/stage186/chip-map.svg)

PEEK und POKE greifen nur auf den virtuellen C64-Adressraum zu, nicht auf physischen ReactOS-DE-Speicher. Das virtuelle RAM befindet sich im ungenutzten hinteren Bereich der bereits reservierten Retro-Oberfläche.

| Chip | Bereich | Funktion |
| --- | --- | --- |
| VIC-II | `$D000`–`$D3FF` | Grafik und Sprites |
| SID | `$D400`–`$D7FF` | Audio und Oszillatoren |
| CIA1 | `$DC00`–`$DCFF` | Tastatur und Timer |
| CIA2 | `$DD00`–`$DDFF` | VIC-Bank und Timer |

## 7. VIC-II – Video Interface Controller

Die virtuelle Grafik unterstützt folgende Modi und Funktionen:

| Funktion | Stand Stage 186 |
| --- | --- |
| Standard-Textmodus, 40×25 | Implementiert |
| Multicolor-Textmodus | Implementiert |
| Extended Color Mode | Implementiert |
| Standard-Bitmap-Modus, 320×200 | Implementiert |
| Multicolor-Bitmap-Modus, 160×200 | Implementiert |
| Benutzerdefinierte Zeichensätze | Implementiert |
| Acht Hardware-Sprites | Funktionales Modell |
| Sprite-Vergrößerung | Implementiert |
| Multicolor-Sprites | Implementiert |
| Sprite-Priorität | Implementiert |
| Sprite-Kollisionen | Vereinfacht |
| Rasterregister | Vereinfacht |
| Zyklusgenaue Raster-Interrupts | Offen |

### Farbregister

![16 C64-Farben](images/stage186/c64-palette.svg)

```basic
POKE 53280,0
POKE 53281,0
POKE 646,5
```

![Tatsächliche Renderer-Ausgabe: grüne Schrift auf schwarzem Grund](images/stage186/vic-colors.png)

| Adresse | Funktion |
| ---: | --- |
| 53280 | Rahmenfarbe |
| 53281 | Hintergrundfarbe |
| 646 | Aktuelle Schriftfarbe |
| 53248 | Sprite 0 – X |
| 53249 | Sprite 0 – Y |
| 53264 | Höchste X-Positionsbits |
| 53269 | Sprite-Aktivierung |
| 53271 | Vertikale Vergrößerung |
| 53276 | Multicolor-Aktivierung |
| 53277 | Horizontale Vergrößerung |
| 53287 | Sprite-0-Farbe |

Double Buffering und Dirty Rectangle bleiben im Standard-Textmodus erhalten. Sprite- und Grafikregister können größere Zeichenbereiche invalidieren.

## 8. SID – Sound Interface Device

![Vier SID-Wellenformen](images/stage186/sid-waveforms.svg)

Drei softwareseitige Oszillatoren verfügen über Frequenz, Pulsbreite, Wellenform, Gate und eine Lautstärkehüllkurve.

![Lineare ADSR-Hüllkurve](images/stage186/sid-adsr.svg)

| Eigenschaft | Stand Stage 186 |
| --- | --- |
| Drei Oszillatoren, vier Wellenformen | Implementiert |
| Frequenzsteuerung, Pulsbreite, Gate | Implementiert |
| ADSR | Lineare Annäherung |
| Master-Lautstärke | Implementiert |
| PCM-Erzeugung | 22.050 Hz, Mono, 16 Bit |
| PC-Speaker-Ausgabe | Einstimmig |
| PCM-Audiotreiber | In Stage 186 offen |
| Analoge SID-Filter | In Stage 186 offen |

```basic
10 S=54272
20 POKE S+24,15
30 POKE S,37
40 POKE S+1,17
50 POKE S+5,9
60 POKE S+6,240
70 POKE S+4,33
80 FOR I=1 TO 500
90 NEXT I
100 POKE S+4,32
110 END
```

Stage 186 erzeugt PCM-Daten aller drei Stimmen, besitzt aber noch keinen echten PCM-Hardware-Ausgabepfad. Dieser Punkt ist in [Stage 187](STAGE187_PCM_SID_FILTER.md) weiterentwickelt.

## 9. CIA1 und CIA2

| CIA 1 – MOS 6526 | CIA 2 – MOS 6526 |
| --- | --- |
| `$DC00`–`$DCFF` | `$DD00`–`$DDFF` |
| Tastaturmatrix (Teilmenge) | VIC-II-Bankauswahl |
| Timer A und B | Timer A und B |
| Time-of-Day | Time-of-Day / Alarm |
| Interrupt-Statusregister | Interrupt-Statusregister |

Timer unterstützen kontinuierlichen und One-Shot-Betrieb; Timer B kann durch Überläufe von Timer A zählen. BCD-Uhren, Alarm, Interruptmaske und Status sind vorhanden. Die USB-/PS/2-Tastatur speist eine Teilmenge der C64-Matrix.

## 10. Testergebnisse (historischer Stage-186-Stand)

| Prüfung | Ergebnis |
| --- | --- |
| Fließkommaarithmetik | Bestanden |
| Integer- und String-Variablen, String-Funktionen | Bestanden |
| INPUT und GET | Bestanden |
| FAT32-SAVE und LOAD | Bestanden |
| Exakter PRG-Bytevergleich und Remount | Bestanden |
| Beschädigte PRG-Dateien | Abgewiesen |
| VIC-II-Bitmap-Modus und Sprites | Bestanden |
| SID-PCM-Erzeugung | Bestanden |
| CIA-Timer und Tastaturmatrix | Bestanden |
| Amiga-Regressionstests | Bestanden |
| Native i386 Clang `-Werror` | Erfolgreich |
| Vollständiger ISO-Build und QEMU-Systemstart | Ausstehend |

46/46 gezielte Tests, einschließlich wiederholter Basistests, waren erfolgreich. Für FAT32 wurde ein tatsächlich formatiertes RAM-gestütztes Image mit dem vorhandenen Treiber verwendet. Keine reale Festplatten-/QEMU-Prüfung.

## 11. Speicherverbrauch Stage 186

![Native Image und BSS](images/stage186/memory.svg)

| Bereich | Verwendet | Reserviert | Reserve |
| --- | ---: | ---: | ---: |
| Native Image | 107.384 Bytes | 196.608 Bytes | 89.224 Bytes |
| Native BSS | 204.764 Bytes | 262.144 Bytes | 57.380 Bytes |

## 12. Quellcode-Module

```text
src/native/retro/
    c64_editor185.inc       # Bildschirmeditor und Rendering
    c64_basic185.inc        # BASIC-Interpreter
    c64_values186.inc       # Datentypen und Strings
    c64_input186.inc        # INPUT und GET
    c64_prg186.inc          # PRG-Tokenisierung und Dekodierung
    c64_storage186.inc      # FAT32-Dateizugriff
    c64_chips186.inc        # VIC-II, SID, CIA1, CIA2
```

## 13. Build

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest -v test_c64186
```

In Stage 186 melden beide Build-Skripte Stage 186. Im nachfolgenden Stage-187-Archiv lautet die aktuelle Release-Kennung dagegen 187; das Buildziel bleibt 30.

## 14. Verbleibende Einschränkungen (Stage 186)

| Eigenschaft | Noch erforderlich |
| --- | --- |
| Fließkommazahlen | Commodore-5-Byte-Format statt IEEE 754 |
| BASIC | Vollständiger Befehlssatz, Arrays |
| MOS 6510 | CPU-Emulation |
| BASIC-/KERNAL-ROM | Ausführung der Original-ROMs |
| VIC-II | Zyklusgenaue Grafik, Badlines, Interrupts |
| SID | PCM-Audiotreiber, Filter, Ringmodulation und Synchronisation |
| CIA | IEC-Bus, serielle Schnittstelle, vollständige Matrix |
| PRG-Dateien | Maschinenprogramme und weitere Ladeadressen |
| FAT32-Overwrite | Transaktionssicheres Überschreiben |

Die Hardwaremodelle werden über den nominalen 100-Hz-Systemtimer aktualisiert. Längere Verzögerungen im Idle-Pfad können Zeitabweichungen verursachen. Mangels NASM, QEMU und xorriso wurde der vollständige ISO-Build und Gaststart damals nicht geprüft; die bekannte RWX-Linker-Warnung bestand weiterhin. Stage 186 wurde als ZIP, nicht als GitHub-Push, geliefert. Die Stage-187-Dokumentation erklärt die späteren PCM- und Filtererweiterungen gesondert.

### Technische Referenzen

- [BASIC-PRG-Dateiformat](https://fileformats.org/code/program/prg/basic/)
- [C64-Wiki – BASIC V2](https://www.c64-wiki.de/wiki/BASIC_V2)
- [C64-Wiki – VIC](https://www.c64-wiki.de/wiki/VIC)
