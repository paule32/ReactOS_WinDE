# Project 271 · Automatische DBT-Verdichtung und MDX/NDX

Basis ist ReactOS DE Stage 254, Project 270. Die Änderungen betreffen den grafischen Table Designer und Table Viewer in DBIDE.EXE. Die dBASE-Textumgebung und der Interpreter bleiben unverändert.

## Memo-Dateien

Beim Speichern der Tabelle, beim Übernehmen eines Datensatzes und nach bestätigtem Löschen baut DBIDE die DBT aus den weiterhin referenzierten Memo-Inhalten auf. Es ermittelt zuerst den Platzbedarf und schreibt anschließend die neuen Blocknummern in eine Arbeitskopie der DBF. Verweisen mehrere Felder auf denselben Inhalt am selben Blockanfang, bleibt dieser Block einmal gespeichert. Beim Ändern eines einzelnen Verweises behalten die anderen Felder ihren bisherigen Text.

Um eine ältere Tabelle zu verdichten, diese im Table Designer öffnen und **Strg+S** drücken. Das funktioniert auch ohne Änderung der Feldnamen. Eine leere DBT behält ihren 512 Byte großen Kopf.

**Achtung beim Wechsel von Project 270.** Das erste Speichern entfernt auch die Memo-Verweise früher gelöschter Datensätze. Die DBF behält die mit einem Stern markierten Zeilen und die bisherigen Satznummern. Das Zurücksetzen des Löschzeichens stellt die Memo-Texte nicht wieder her. Vor der ersten Verdichtung bei Bedarf den gesamten Dateisatz sichern.

## Indizes anlegen und verwenden

1. Im Table Designer für das gewünschte Feld das Kästchen **MDX** oder **NDX** anklicken. Alternativ in der Feldzeile **F6** für MDX oder **F7** für NDX drücken.
2. **Strg+S** erstellt oder aktualisiert die Dateien im Ordner der DBF. Bei KUNDEN.DBF mit Memo-Feld und beiden Indexarten gehören KUNDEN.DBT, KUNDEN.MDX und KUNDEN.NDX zur Tabelle.
3. Im Viewer wechselt **F6** oder die Schaltfläche **Order** durch die MDX-Tags in Feldreihenfolge, die NDX und die physische Reihenfolge. Der Wechsel führt zum ersten sichtbaren Datensatz. Mit den Navigationstasten der Symbolleiste folgt man der gewählten Reihenfolge.
4. Zum Entfernen das Kästchen deaktivieren und speichern. Beim letzten Tag entfällt die zugehörige Indexdatei. Bei einer Umbenennung folgt der Index dem Feld. **Save As** schreibt eigene Begleitdateien für die Kopie.
5. Beim Entfernen aus dem Projekt bleiben Dateien erhalten. Das zusätzliche dauerhafte Löschen von C: erfasst zugeordnete, geprüfte Begleitdateien.

| Auswahl | Verhalten |
| --- | --- |
| MDX | Bis zu 47 einzelne aufsteigende Feldindizes in einer Datei. Jeder Tag trägt den Feldnamen. |
| NDX | Ein aufsteigender Einzelindex mit dem Basisnamen der DBF. Die Wahl eines anderen Feldes ersetzt die vorige Auswahl. |
| C | Byteweise Sortierung von bis zu 100 Byte je Feld. |
| N, F | Numerisch, leere Werte zählen als 0. Die MDX nutzt 12 Byte BCD, die NDX 8 Byte IEEE 754. Sehr große Zahlen können in der NDX zusammenfallen. |
| D | Chronologisch über DTOS und acht Stellen im Format YYYYMMDD. |
| L | Logischer Ausdruck mit T für T/Y und F für die übrigen Werte. |
| M | Keine Indexauswahl. Der Memo-Text bleibt in der DBT. |

DBIDE baut die Bäume bei jedem Speichern aus den aktiven Datensätzen neu auf. Gleiche Schlüssel bleiben in aufsteigender Satznummernfolge erhalten. Die DBF wird dabei nicht umsortiert. NDX-Knoten belegen 512 Byte und MDX-Knoten 1.024 Byte. Die Navigation liest die Schlüsselreihenfolge aus den Baumseiten.

## Grenzen und Wiederherstellung

- DBF bis 256 KiB, DBT und jede Indexdatei bis jeweils 16 MiB. Zusätzlich wird freier Speicher für Arbeitskopien und zum Sortieren benötigt.
- Beim Öffnen akzeptiert DBIDE nur exakt reproduzierbare Indexdateien dieses Formats. Es gibt keinen allgemeinen Import anderer dBASE-Varianten, frei wählbare Indexausdrücke, Filter, UNIQUE, absteigende oder zusammengesetzte Schlüssel. Eine fehlende angekündigte MDX, eine abweichende MDX oder eine nicht passende gleichnamige NDX blockiert das Öffnen. Eine NDX ist optional und wird am Dateinamen erkannt.
- DBIDE prüft die gespeicherten Originale vor dem Ersetzen. Arbeitsdateien verwenden DB242.TMP und die Endungen .DT1, .MX1 und .NX1. Die alten Begleitdateien bleiben unter .DT0, .MX0 und .NX0 bis zum erfolgreichen DBF-Austausch verfügbar. Bei einem gemeldeten Fehler versucht DBIDE die ursprünglichen Dateien wiederherzustellen.
- Die Umbenennungen mehrerer Dateien sind bei einem Stromausfall nicht atomar. Bei einer verbliebenen Sicherungsdatei stoppt DBIDE das Öffnen. Vor einer Wiederherstellung alle beteiligten Dateien separat sichern. Einen geprüften, zusammengehörigen Stand von DBF und Begleitdateien wiederherstellen. Sicherungen erst nach Prüfung aus dem Tabellenverzeichnis verschieben.

## Tests unter Linux mit GCC

Im Ordner reactos-de ausführen.

```sh
python3 -B -m unittest -v tests.test_stage242 tests.test_stage269 tests.test_stage270 tests.test_stage271
```

Der C-Test bedient die DBIDE-Oberfläche über ihre Panelschnittstelle und simuliert das FAT-Dateisystem. Er prüft unter anderem geteilte Memo-Blöcke, Schreibfehler, geänderte Indexdateien, Kopieren und Löschen. Python liest die exportierten Dateien separat, prüft die Seiten und vergleicht Schlüssel und Satznummern mit einer Sortierung der DBF bei 1.250 Datensätzen.
