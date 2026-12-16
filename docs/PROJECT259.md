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
| Speichern | Strg+S oder File → Save |
| Unter neuem Namen speichern | File → Save As ... |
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
   `C:\WORK\SRC`. Eingabe bestätigt, Esc verwirft. Alternativ über **Browse...** den
   Ordner im Baum wählen und mit **Open** bestätigen.
2. **Strg+S** im aktiven Projektfenster speichert das Projekt samt Basispfad. Beim
   Hinzufügen einer Datei wird der Katalog ebenfalls gespeichert.
3. Neue Formulare und Programme öffnen beim ersten Speichern **Save File**.
   Zielordner und Dateiname können geändert werden. Beispielsweise speichert
   `SRC/DEMO.PRG` im Ordner `C:/WORK` die Datei als `C:/WORK/SRC/DEMO.PRG`.
   Bestehende Zieldateien sind beim ersten Speichern und bei Save As geschützt.
   Ein abgebrochener Dialog lässt den Entwurf geöffnet. F2 im neuen Editor startet
   erst nach erfolgreichem Speichern.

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

## Bauen und prüfen

Im Verzeichnis `reactos-de` mit der bisherigen Build-Umgebung ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30 --compress-help
```

Der zusätzliche Hosttest verwendet GCC unter Linux und ein simuliertes FAT-Dateisystem.

```sh
python -m unittest -v test_stage259
```
