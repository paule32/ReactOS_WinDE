# Project 270 · Memo-Felder und DBT-Dateien

Für Project 271 gilt [INDEX271.md](INDEX271.md). Ab diesem Stand werden DBT-Dateien automatisch verdichtet und MDX- und NDX-Indizes unterstützt. Die folgende Beschreibung dokumentiert Project 270.

Basis ist Project 269. Die Erweiterung betrifft den grafischen Project Manager DBIDE.EXE. Die dBASE-Textumgebung bleibt unverändert.

## Bedienung

1. Im Table Designer eine leere Tabelle öffnen oder über **File → New → Table** anlegen.
2. In der Spalte **Type** die TComboBox öffnen und **Memo** wählen. Die Taste **M** wählt den Typ direkt. Die Breite bleibt auf 10 und die Zahl der Nachkommastellen auf 0 festgelegt.
3. **Strg+S** oder **Save DBF** legt beispielsweise KUNDEN.DBF und KUNDEN.DBT im selben Verzeichnis an. Alle Memo-Felder dieser Tabelle teilen sich die DBT.
4. Über **View** den Table Viewer öffnen. **Add** beginnt einen Datensatz. Im Memo-Feld den Text eingeben. **Umschalt+Enter** fügt einen Zeilenumbruch ein. Im einzeiligen Eingabefeld erscheint dafür ein senkrechter Strich. **Tab** wechselt zum nächsten Feld. **Esc** verwirft die aktuelle Eingabe.
5. Mit **Apply** oder **Strg+S** den Datensatz inklusive aller geänderten Memos speichern. Zum Leeren eines Memos **Strg+A**, **Entf** und **Strg+S** drücken.

Wie bisher können bei vorhandenen Datensätzen nur die Feldnamen im Designer geändert werden. Zum Bearbeiten der Inhalte dient der Viewer. Binäre Memos mit Nullbytes und Texte über 65.535 Byte können im Viewer nicht geändert werden. Der interne Zwischenspeicher fasst bis zu 65.535 Byte, die gemeinsame Zwischenablage des Gasts übernimmt davon die ersten 575 Byte.

## Dateiverwaltung

- **Save As** erstellt eine eigenständige Kopie des Dateipaars unter neuem Namen. Eine bereits vorhandene DBT am Ziel bleibt geschützt.
- **Remove** entfernt den Projektverweis und belässt beide Dateien auf dem Datenträger. Die zusätzliche Option zum dauerhaften Löschen von C: erfasst auch die passende DBT. Die Zuordnung wird vor dem Löschen anhand von DBF-Kennung, Feldbeschreibung und DBT-Kopf geprüft.
- Wird bei einer leeren Tabelle das letzte Memo-Feld entfernt, speichert DBIDE die DBF ohne Memo-Kennung. Eine verifizierte, leere DBT mit passendem Namen wird anschließend entfernt. Eine DBT mit Datenblöcken bleibt zur Sicherheit erhalten.
- **Del** im Viewer markiert den Datensatz wie bisher als gelöscht. Bestehende Blöcke bleiben erhalten. Neue Memo-Inhalte werden angehängt. Es findet keine automatische Verdichtung statt.
- Bei fehlender, beschädigter oder erkennbar falsch zugeordneter DBT bricht DBIDE das Öffnen mit einer Meldung ab. Das Programm legt dabei keine leere Ersatzdatei an. Beim manuellen Sichern oder Übertragen immer DBF und DBT zusammen kopieren und den Basisnamen beibehalten.

## Format und Grenzen

Unterstützt wird die Variante der vorhandenen Textumgebung mit 512-Byte-Blöcken. Die DBF trägt die Kennung 0x8B bei Memo-Feldern und sonst 0x03. Der 10 Byte breite Verweis enthält die rechtsbündige dezimale Blocknummer oder Leerzeichen. Block 0 der DBT enthält die nächste anzuhängende Blocknummer, den Tabellennamen und die Blockgröße. Ein belegter Block beginnt mit FF FF 08 00 sowie der 32-Bit-Länge in Little Endian einschließlich der acht Kopfbytes. Längere Texte belegen mehrere aufeinanderfolgende Blöcke.

Die DBF-Grenze von 256 KiB und die maximale Satzlänge von 4.000 Byte bleiben bestehen. Die DBT ist auf 16 MiB begrenzt. Zum Speichern muss Platz für die Arbeitskopien im Speicher und auf C: vorhanden sein. Andere Blockgrößen, DBT-Freilisten, Fremdformate wie FPT und indexierte DBF-Dateien werden nicht unterstützt.

Die DBF wird zunächst in einer temporären Datei geprüft. Geänderte Memo-Blöcke werden vor dem abschließenden DBF-Umbenennen veröffentlicht. Scheitert dieses, versucht DBIDE die ursprüngliche DBT wiederherzustellen oder eine eben erzeugte DBT zu entfernen. Bei einem Stromausfall zwischen beiden Schreibvorgängen können ungenutzte Blöcke oder eine zusätzliche DBT verbleiben. Alte Verweise bleiben beim Anhängen gültig.

## Tests

Im Ordner reactos-de mit Python und GCC unter Linux ausführen.

```sh
python3 -m unittest -v tests.test_stage242 tests.test_stage269 tests.test_stage270
```

Der Test für Project 270 erzeugt unter anderem eine Tabelle mit der Textumgebung auf einem temporären FAT32-Abbild und öffnet die beiden Dateien im grafischen Designer über die Host-Testumgebung. Weitere Fälle prüfen mehrere Memo-Felder, blockübergreifende Texte, die maximale Eingabelänge, Speicherfehler, geänderte Dateien, den Verzicht auf Überschreiben fremder DBT-Dateien und das Löschen.
