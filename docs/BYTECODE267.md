# Project 267 – dBASE-Bytecode

| Quelle auf C: | Datei im selben Verzeichnis |
| --- | --- |
| `PROGRAM1.PRG` | `PROGRAM1.PRO` |
| `FORM1.WFM` | `FORM1.WFO` |

FAT32 verwendet die vorhandenen 8.3-Namen. Eine Datei enthält pro Zielsystem höchstens eine Fassung. Der erste Lauf in der jeweils anderen Umgebung ergänzt die zweite Fassung. So bleiben die durch WIN32 bzw. DOS32 ausgewählten Zweige getrennt.

## Starten

Für den Direktstart ohne Quelldateien siehe [DBRUN im DOS Prompt](DBRUN268.md).

- **F2** im Project Manager oder im Texteditor prüft den Programmtext und die beim Übersetzen gelesenen Abhängigkeiten anhand von Länge und Inhaltsprüfsumme. Dazu gehören verschachtelte Includes und eingebundene DO-Module. Bei unveränderten Eingaben entfällt der Präprozessor- und Parserdurchlauf des Hauptprogramms. Die Inhaltsprüfung erfordert weiterhin Lesezugriffe.
- **Strg+F2** startet ausdrücklich die zuletzt gespeicherte Bytecode-Fassung des aktuellen Zielsystems. Dabei bleiben Änderungen am Quelltext und an Includes unberücksichtigt. In der GUI genügt der Projekteinstieg, im Texteditor muss das Dokument ausgewählt sein. Bei fehlender Fassung zunächst F2 benutzen.
- Die GUI speichert vor F2 wie bisher Änderungen im Quelleditor. Die Textumgebung kann einen geänderten Puffer im Speicher ausführen. Für einen dauerhaft aktualisierten Stand zuerst Strg+S drücken und dann F2.
- Bei einer Quelle auf einem anderen Laufwerk, einer unbenannten Datei oder fehlenden Schreibrechten läuft das Programm im Speicher. DBRUN zeigt dann „Memory only“ an. Ein vorhandener Fremdinhalt an der Zielposition wird nicht überschrieben. Das gilt auch für eine Datei mit defektem Header oder defekter Prüfsumme. In diesem Fall die betreffende Datei prüfen und nötigenfalls unter einem anderen Namen sichern.
- Die Speicherung nutzt den vorhandenen FAT32-Dienst mit Vergleich der bisherigen Bytes, temporärer Datei, Prüfung und Umbenennung. Quelltext und Bytecode liegen in getrennten Dateien.

Die Compiler sind `/DBASE/APPS/DBASEC.EXE` für DOS32 und `/WIN32/APPS/DBASEW.EXE` für WIN32. Für die Ausführung startet das System einen eigenen Ring-3-Prozess mit `/DBASE/APPS/DBRUN.EXE` bzw. `/WIN32/APPS/DBRUN.EXE`. Die Programme verwenden die kooperative Aufrufschnittstelle der jeweiligen Oberfläche. Die bisherigen Textpfade unter `/DBASE` bleiben als Kompatibilitätskopien erhalten.

## Ausprobieren

Den Inhalt von `examples/bc267` ins Projektverzeichnis auf C: kopieren. PROGRAM1.PRG im Texteditor und im Project Manager mit F2 ausführen. Die erste Ausgabe lautet je nach Umgebung „DOS32 DBRUN“ oder „GUI DBRUN“. Danach folgen 42, Bytecode und 1979. Die vorangestellte Prozedur Unused darf keine Ausgabe erzeugen. Das Beispiel ruft FOO.PRG mit drei Parametern auf. Der Wert 1979 stammt aus VALUE.INC, das von ENV.INC eingebunden wird. Den Wert ändern und F2 wiederholen. Die Ausgabe muss der Änderung folgen. FORM1.WFM demonstriert ein modales Fenster mit Schaltfläche und Ereignismethode.

## Dateiformat v1

Alle Zahlen im Header sind vorzeichenlose 32-Bit-Werte in Little Endian. Der Header ist 128 Bytes groß. Die beiden Textfelder sind nullterminiert. Alle Byte-Offsets sind relativ zum Anfang des jeweiligen Headers. Der erste Header beginnt bei 0. Falls eine zweite Fassung enthalten ist, beginnt sie an der Position aus Feld 92 und hat ihren eigenen Header.

| Byteposition | Bedeutung |
| --- | --- |
| 0 | Magic 0x19790802, Dateibytes 02 08 79 19 |
| 4, 8, 12 | Formatversion 1, Compiler-Build 267, Ziel 1 für DOS32 oder 2 für WIN32 |
| 16 | Gesamtgröße ab diesem Header einschließlich einer angehängten zweiten Fassung |
| 20, 24 | Beginn von Code und Zeichenketten |
| 28 | Einstiegspunkt des ersten globalen Befehls nach führenden CLASS-, PROCEDURE- und FUNCTION-Blöcken |
| 32, 36 | Beginn der Initialisierungsdaten und der Abhängigkeitsliste |
| 40, 44, 48 | Befehlszahl, Byteanzahl der Zeichenketten, Anzahl lexikalischer Gültigkeitsbereiche |
| 52, 56, 60 | Anzahl Klassen, Methoden einschließlich freier Routinen, Module |
| 64, 68, 72, 76 | Anzahl Quelldateien, logische Zeilen, Zuordnungen zu Quellzeilen, Meldungen |
| 80, 84 | Anzahl Abhängigkeiten und Markierung für erneutes Übersetzen bei F2 |
| 88 | FNV-1a-32 über die Bytes vor dem Prüffeld XOR FNV-1a-32 über die Bytes dahinter bis zum Ende dieser Fassung |
| 92 | Offset der zweiten Fassung oder 0 |
| 96, 112 | Erstellungsdatum und Uhrzeit der Gastumgebung, jeweils 16 Bytes |

Jede Anweisung benötigt 25 Bytes. Auf einen 8-Bit-Opcode folgen sechs 32-Bit-Werte für Quellzeile, Operanden A bis D und lexikalischen Gültigkeitsbereich. Die Zuordnung steht in `src/userland/dbasec/opcodes267.h`. 0 ist ungültig. Die Werte 5, 12 und 21 sind reserviert. Sprünge adressieren Befehlsindizes. Ein Einstieg am Ende des Hauptmoduls steht für fehlenden globalen Code. Die bisherige Formularvorschau für reine Klassendeklarationen bleibt erhalten.

Der Datenbereich enthält nullterminierte Literale und Bezeichner. Stringoperanden sind relative Byte-Offsets. Die Initialisierungsdaten enthalten nacheinander Elternindizes (4 Bytes), Klassen (152), Methoden (544), Module (784), Dateinamen (256), Zeilenzuordnungen (DOS32 8, WIN32 12) und Meldungen (268). Jeder Abhängigkeitseintrag besteht aus einem 256-Byte-Pfad, Größe und FNV-1a-32 des Inhalts. Aufgrund der relativen Adressierung sind keine Relocations für Prozessadressen notwendig. Prüfsummen erkennen versehentliche Änderungen. Sie sind keine digitale Signatur. Nur vertrauenswürdige Programme und Bytecode-Dateien ausführen.

## Gültigkeit und Grenzen

Statisch auflösbare DO-Aufrufe werden mitsamt den Unterprogrammen als getrennte Module eingebettet. Für ein als Hauptprogramm gestartetes FOO.PRG entsteht zusätzlich seine eigene FOO.PRO. Beim Übersetzen fehlende DO-Ziele bleiben zur Laufzeit auflösbar, damit die bisherige Fehlerbehandlung erhalten bleibt. Solche Programme sowie Programme mit zeitabhängigen Makros oder Präprozessor-Haltepunkten werden bei F2 erneut übersetzt. Dynamische RunScript-Aufrufe benötigen die jeweilige Quelldatei. Die bisherigen Speichergrenzen der Zielsysteme gelten weiter. Die DOS32-Umgebung verarbeitet bis zu 256 KiB Präprozessortext. Der GUI-Compiler verwendet den seitenweisen Speicher für große Projekte.

## Erstellen und prüfen

Wie bei Project 266 das Ressourcenarchiv aus Stage 243 mit dem Quellbaum zusammenführen. Im Verzeichnis reactos-de ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
python -m unittest -v tests.test_stage267
```

Der Python-Inspektor benötigt nur die Standardbibliothek. Er liest eine aus dem Gast kopierte Datei, zeigt beide Header und auf Wunsch die Anweisungen an. Er führt keinen dBASE-Code aus.

```sh
python tools/dbcode267.py PROGRAM1.PRO --list
python tools/dbcode267.py FORM1.WFO
```
