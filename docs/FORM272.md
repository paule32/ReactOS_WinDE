# Project 272 · Formulargeometrie in GUI und Textmodus

Dieser Quellstand basiert auf Project 271. Die Einheit für Left, Top, Width und Height hängt vom Zielinterpreter ab. Dasselbe gilt für abgeleitete Klassen, die Vorschau von Formulardeklarationen, Ereignisse und die Ausführung von Bytecode.

| Umgebung | PE32-Programme | Einheit | Standardgröße FORM | Standardgröße PUSHBUTTON |
| --- | --- | --- | --- | --- |
| ReactOS DE GUI | DBASEW und grafisches DBRUN | Pixel | 354 × 226 | 66 × 24 |
| dBASE Text | DBASEC und Text-DBRUN | Zeichenblöcke | 40 × 10 | 8 × 1 |

In der GUI geben Width und Height die Außenmaße des normalen MDI-Fensters einschließlich Rahmen und Titelleiste an. Height = 100 ergibt genau 100 Pixel und Height = 101 genau 101 Pixel. Left und Top beziehen sich auf die virtuelle MDI-Arbeitsfläche. Die Position eines Buttons bezieht sich auf die linke obere Ecke des Formularinhalts. Beim Verschieben eines Fensters mit der Maus bleibt die neue Position erhalten, bis das Programm die betreffende Koordinate ändert.

Width und Height müssen positive ganze Zahlen sein. Die GUI unterstützt Werte bis 16.384 Pixel je Achse. Bei großen Fenstern dienen die Scrollleisten zum Verschieben des sichtbaren Ausschnitts. Negative Positionswerte am Formular werden in der GUI am Ursprung der Arbeitsfläche angezeigt. Buttons benötigen nichtnegative Koordinaten. Sehr kleine Fenster können Titel, Text oder Schaltflächen abschneiden. Bei Platzmangel oder Überlappung mit einem eigenen Button entfällt die jeweilige Laufzeitanzeige am unteren Rand. **Enter** hat bei einem aktiven Formular dieselbe Funktion wie **Close** und setzt ein wartendes ReadModal fort.

Im Textmodus entspricht ein Schritt einer Spalte oder einer Zeile. Die bisherigen Wertebereiche und das Verhalten bei einem Wechsel der Bildschirmgröße bleiben erhalten.

## Eine WFM-Datei für beide Umgebungen

```prg
f = NEW FORM()
f.Text = "Form 272"
#ifdef WIN32
    f.Left = 36
    f.Top = 45
    f.Width = 420
    f.Height = 180
#else
    f.Left = 4
    f.Top = 2
    f.Width = 48
    f.Height = 10
#endif
f.ReadModal()
f.Free()
```

Die Beispiele in data/project, examples/bc267 und examples/break263 enthalten auch einen Button mit getrennten Werten. Ältere GUI-Quellen mit Angaben in Zeichenblöcken bitte anpassen. Eine automatische Erkennung anhand kleiner Zahlen würde gewünschte Pixelmaße verändern. Nach einer Quelländerung mit F2 die passende WFO- oder PRO-Fassung neu erzeugen. Das Bytecodeformat bleibt gleich. Bei direktem Start alter WIN32-Dateien gelten deren Zahlenwerte jetzt als Pixel.

## Erstellen und testen

Bei einer frischen Installation wie in Project 271 die separaten Ressourcen bereitstellen. DBIDE, DBASEW und DBRUN gemeinsam mit dem System neu bauen, damit Sender und Empfänger die gleiche Einheit verwenden. Die Größe des MDI-Pakets und die Offsets im Assembler bleiben erhalten.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Hosttests unter Linux mit GCC im Ordner reactos-de ausführen.

```sh
python3 -B -m unittest -v tests.test_stage240.Project240.test_clients tests.test_stage267 tests.test_stage268 tests.test_stage272
```

Der Geometrietest prüft die Zeichenbefehle der GUI, die Klickfläche eines Buttons, die Änderung von 100 auf 101 Pixel, ein übergroßes Formular, das Verschieben, den Neustart und die Eingabegrenzen beider Zielumgebungen. Der DBRUN-Test lädt die beiden Fassungen der WFO ohne Quelldatei. Für den älteren MDI-Test werden bei fehlenden CD-Ressourcen TABLE1.DBF und README.TXT nur im temporären Testordner erzeugt.
