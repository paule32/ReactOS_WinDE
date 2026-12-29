# Project Manager 260

Der Stand baut auf ReactOS DE Stage 254 mit den Hilfe-Erweiterungen 258 auf.
Der Quellordner bleibt `reactos-de`. In diesem Archiv sind keine kompilierten Dateien enthalten.
Für einen neuen Arbeitsordner auch `ReactOS_DE_Stage243_Resources.zip` neben das Quellarchiv entpacken,
sodass sich die beiden Ordner `reactos-de` ergänzen. In einer bestehenden Installation die Ressourcen behalten.

## Bedienung

| Aktion | Eingabe |
| --- | --- |
| Gewählte Datei ausführen | F2 oder Run |
| Gewählte Datei bearbeiten | F5 oder Edit |
| Neues Formular oder Programm | Kontextmenü → New, File → New oder Einfg in der Kategorie |
| Auswahl erweitern | Linke Maustaste halten und ziehen. Das Mausrad verschiebt den Ausschnitt und das Auswahlende. |
| Kopieren | Strg+Einfg oder Strg+C |
| Einfügen | Umschalt+Einfg oder Strg+V |
| Datei öffnen | Strg+O oder File → Open |
| Projekt öffnen | Open Project im Projektfenster |
| Neues Projekt anlegen | New Project oder File → New → Project |
| Projektordner auswählen | Project path → Browse... |
| Speichern | Strg+S oder File → Save |
| Datei oder Projekt unter neuem Namen speichern | File → Save As oder Save As im Projektfenster |
| Editor schließen | Strg+F4 oder das Schließsymbol des MDI-Fensters |

Das Kontextmenü der Dateiliste enthält Run, Edit, Add, New und nach einer Trennlinie Delete.
Die Editorstatusleiste zeigt die Zeile (Ln) und die Spalte (Col), jeweils ab 1.
Die aktuelle Zeile ist über die gesamte Breite einschließlich der Zeilennummer hinterlegt.
Eine Auswahl behält ihre eigene Farbe. Einfügen ersetzt eine vorhandene Auswahl.

Die Gast-Zwischenablage überträgt bis zu 575 Bytes. Längere Auswahlen bleiben innerhalb
derselben Project-Manager-Instanz für deren Editoren erhalten. Ab Stand 261 wächst der Editorpuffer dynamisch.
Weitere Hinweise stehen in PROJECT261.md.

## Projektverzeichnis

1. Im Feld **Project path** einen vorhandenen Ordner eingeben, etwa `C:/WORK` oder
   `C:\WORK\SRC`. Eingabe bestätigt, Esc verwirft. **Browse...** öffnet den
   verschiebbaren Ordnerdialog. **Select Folder** übernimmt den markierten Ordner
   oder, ohne Markierung, den aktuell angezeigten Ordner.
2. **Strg+S** im aktiven Projektfenster speichert das Projekt samt Basispfad. Beim
   Hinzufügen einer Datei wird der Katalog ebenfalls gespeichert.
3. Ab Stage 317 öffnen **Open** und **Save As** ein eigenes verschiebbares Fenster.
   Links stehen die Ordner, rechts die Dateien. Ein Klick auf den übergeordneten
   Ordner geht eine Ebene zurück. Ein Doppelklick öffnet einen Unterordner.
   Um beispielsweise `C:/WORK/SRC/DEMO.PRG` zu speichern, den Ordner `SRC`
   auswählen und im Namensfeld `DEMO.PRG` eingeben.
4. Save As verwendet einen freien 8.3-Namen auf `C:`. Bei einem Schreibfehler
   bleibt der Dialog geöffnet. Abbrechen behält die Änderungen im aktuellen
   Dokument. Neue Formulare und Programme verwenden beim ersten Speichern
   denselben Dialog. F2 startet ihren Code erst nach erfolgreichem Speichern.

5. Im Dialog **Save Project As** steht links unten **Create Dir**. Die Schaltfläche
   liest den Ordnernamen aus **File name**, legt den Ordner im gerade angezeigten
   Verzeichnis an und markiert ihn. Ein Doppelklick öffnet den neuen Ordner.
   Namenskonflikte und Fehler beim Anlegen erscheinen in der Statuszeile des Dialogs.
6. **New Project** verwendet denselben Speicherdialog. Die neue PRJ-Datei erhält
   eine leere Projektliste. Ihr Ablageordner wird zum Projektbasispfad.

Es gelten die FAT-Pfade des Gasts auf C: mit 8.3-Namen. Der Basispfad ändert die
Auflösung der relativen Projekteinträge. Bei einem Wechsel von `C:/WORK` nach
`C:/TEST` verweist `SRC/DEMO.PRG` künftig auf `C:/TEST/SRC/DEMO.PRG`.
Es werden keine Dateien verschoben oder kopiert. Bereits geöffnete Dokumente und
der Speicherort der aktuellen PRJ-Datei bleiben unverändert. Verweise außerhalb
des bisherigen Basisordners behalten ihren absoluten Pfad. Die mitgelieferten
CD-Beispiele sind als Rückfall für die ursprünglichen Namen unter `C:/` verfügbar.

Projekte im bisherigen Format DBIDE01 werden mit Basis `C:/` gelesen.
Für einen Unterordner verwendet der Project Manager DBIDE02 mit Prüfsumme,
Basispfad und relativen Einträgen. Externe Pfade sind im Kategoriebyte gekennzeichnet.
Ältere Versionen lesen DBIDE02 nicht. Zur parallelen Arbeit mit älteren Versionen
zuerst **File → Save As ...** im Projektfenster verwenden und eine eigene Kopie anlegen.

Beim Öffnen eines Projekts zeigt der Dialog PRJ-Dateien auf `C:`. **File → Open**
bietet außerdem die mitgelieferten Beispiele auf `D:/WIN32/PROJECT` an.
**Save Project As** übernimmt den bisherigen Basispfad und die Verweise auf die
Projektdateien. Beim Speichern einer DBF-Kopie übernimmt die bisherige
Tabellenspeicherung auch vorhandene DBT-, MDX- und NDX-Dateien.

## Bauen und prüfen

Im Verzeichnis `reactos-de` mit der bisherigen Build-Umgebung ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30 --compress-help
```

Der zusätzliche Hosttest verwendet GCC unter Linux und ein simuliertes FAT-Dateisystem.

```sh
python -m unittest -v tests.test_stage252 tests.test_stage259 tests.test_stage261
```
