# Stage 241 – Projektdateien in der TIconList

Diese Version erweitert den [Projektmanager aus Stage 240](stage240-dbase-mdi.md) um eine veränderbare Dateiliste. Im Bootmenü **Start dBase 2026 Graphics-Mode** auswählen, dann **Start → Program → dBASE Project Manager** öffnen.

![Rechtsklick auf EXTRA.PRG. Die Statuszeile zeigt C:/WIN32/EXTRA.PRG.](stage241-menu.png)

## Schnelltest

1. **Programs** im Baum oder im Register wählen. In die weiße Fläche rechtsklicken und **New** wählen.
2. Den vorgeschlagenen Namen mit `DEMO` überschreiben und **Create** drücken. Die Anwendung ergänzt die Endung und öffnet die Datei.
3. Im Editor eine zweite Zeile mit `? 6*7` ergänzen. **F2** speichert auf C. **F5** startet das Programm und zeigt unter dem Dateinamen das Ergebnis 42.
4. Das Ausgabefenster schließen. Auf `DEMO.PRG` rechtsklicken, **Delete** wählen und **Remove** bestätigen. Das Kontrollkästchen frei lassen.
5. Mit **Add** die vorhandene Datei erneut aufnehmen. Nach einem Neustart mit derselben Platte ist sie weiter im Projekt.

## Bedienung

Der Rechtsklick auf ein Symbol oder seinen Namen wählt die Datei aus. In der freien Listenfläche sind **New** und **Add** aktiv. Mit den Pfeiltasten und Enter lässt sich das Kontextmenü auch über die Tastatur bedienen. Esc bricht ab.

| Menüpunkt | Funktion |
| --- | --- |
| New · Einfg | Erstellt im Stammverzeichnis von C eine neue Datei mit passender Vorlage. Bereits belegte Namen bleiben erhalten. |
| Add | Zeigt Ordner und passende Dateien auf C. Doppelklick oder Enter öffnet einen Unterordner bzw. übernimmt die Auswahl. Backspace geht eine Ebene zurück. Bereits enthaltene Pfade werden ausgeblendet. |
| Edit · F2 | Öffnet den Texteditor, den Pixel-Editor oder den Tabellen-Designer. F2 im Editor speichert. Bei ungespeicherten Änderungen fragt der Editor vor dem Schließen nach. |
| Delete · Entf | Entfernt nach Bestätigung den Eintrag. Nur mit **Also delete the file from C: permanently** und Bestätigung wird zusätzlich die Datei gelöscht. Diese Option ist standardmäßig aus. |
| Run · F5 | Führt die Standardaktion des Dateityps aus. Doppelklick und Enter haben dieselbe Wirkung. F5 im Quelltexteditor speichert Änderungen vor dem Start. |

Die Statuszeile zeigt den Pfad zur Unterscheidung gleichnamiger Dateien. Jede der sieben Kategorien fasst 64 Dateien. Ab dem neunten Eintrag erscheinen Pfeiltasten zum Blättern. Pro Kategorie gibt es ein MDI-Dokumentfenster. Eine geänderte Tabelle muss vor dem Wechsel zu einer anderen Tabelle gespeichert oder geschlossen werden.

| Kategorie | Endung | Edit und Run |
| --- | --- | --- |
| Forms | WFM | Texteditor und Ausführung durch DBASEW.EXE |
| Programs | PRG | Texteditor und Ausführung durch DBASEW.EXE |
| Tables | DBF | Level-5-Designer für leere Tabellen. Neue Tabellen beginnen mit ID als N(8,0). Tabellen mit Datensätzen werden vor Strukturänderungen geschützt. |
| Queries | QRY | Texteditor und Textvorschau |
| Reports | REP | Texteditor und Textvorschau |
| Graphics | BMP | Pixel-Editor und Vorschau für unkomprimierte 32 × 32-Bitmaps mit 24 Bit Farbtiefe |
| Misc | TXT | Texteditor und Textvorschau |

Für WFM und PRG gilt der in Stage 240 vorhandene Sprachumfang. Der Texteditor und der Interpreter verarbeiten Dateien bis 64 KiB. Der Editor arbeitet zeichenweise mit ASCII. Die Textvorschau zeigt bis zu zwölf Zeilen aus den ersten 4096 Bytes. Die Grafikvorschau hat ein Limit von 192 Farbläufen. Für Abfragen und Berichte gibt es in diesem Stand keine SQL-Ausführung oder Berichtserzeugung.

## Laufwerk und Projektliste

Für persistente Änderungen wird ein beschreibbares ReactOS-DE-FAT32-Abbild mit REDE2026-Kennung am primären IDE-Slave benötigt. Eine vorhandene Platte kann weiterverwendet werden. Für eine neue Testplatte im entpackten Verzeichnis `reactos-de` einmalig folgenden Befehl ausführen.

```sh
python tools/make_hdd.py project241.img
```

Optional vor dem Start bei beendetem QEMU ein eigenes Programm in das Stammverzeichnis kopieren. Anschließend unter **Programs → Add** auswählen.

```sh
python tools/import_file.py project241.img meinprogramm.prg --name EXTRA.PRG
```

Mit der heruntergeladenen ISO im selben Verzeichnis starten.

```sh
qemu-system-i386 -m 256 -boot d -cdrom ReactOS_DE_Stage241.iso -drive file=project241.img,format=raw,if=ide,index=1
```

Die Liste wird bei Änderungen in `C:/DBIDE.PRJ` gespeichert. Ohne Liste erscheinen die sieben Beispiele der ISO. Beim Speichern eines Beispiels wird auf C eine gleichnamige Kopie angelegt, die Vorrang vor der CD-Version hat. Entfernte CD-Beispiele stehen wieder über **Add** bereit. Eigene Dateinamen verwenden das FAT-Kurzformat mit 1 bis 8 Zeichen vor der Endung, Buchstaben A–Z, Ziffern, Bindestrich und Unterstrich. **Add** unterstützt bis zu sieben Verzeichnisebenen.

Die Projektliste enthält eine Signatur, die Kategorien mit ihren Pfaden und eine Prüfsumme. Eine beschädigte Liste bleibt unangetastet. Vor einer Wiederherstellung die Platte sichern. Bei Änderungen durch eine zweite Instanz den Projektmanager erneut öffnen. Die Anwendung schreibt über `DB241.TMP` im Zielverzeichnis und lässt bereits vorhandene temporäre Dateien unangetastet.

## Build und Prüfungen

Die Build-Stufe bleibt 30. Das Ergebnis liegt unter `dist/reactos-de-stage30.iso`. Die Kopien in `bin/Stage241` entsprechen der mitgelieferten gepackten ISO. Beide Programme benötigen die passende ReactOS-DE-Laufzeit und deren Programmkatalog. Der Kernel und die beiden Programme verwenden gemeinsam die erweiterte Schnittstelle zur Übergabe des Dateipfads.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
python -m unittest test_stage240 test_stage241 -v
```

Für den ungepackten Build die Option `--pack-pe` weglassen. Die C-Tests benötigen Linux und GCC. Die neue Testdatei `src/tests/project241_host.c` prüft die Ereignisverarbeitung mit simuliertem Dateisystem einschließlich Schreibfehlern, beschädigter Liste und mehreren Seiten. In QEMU wurden zusätzlich Start, Kontextmenü, getrennte Pfade für gleichnamige Programme, Speichern, Entfernen, erneutes Hinzufügen und das Laden der Projektliste nach einem Neustart geprüft.
