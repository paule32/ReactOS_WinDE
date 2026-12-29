# Project 274 · Form Designer öffnen

Project 274 baut auf dem vollständigen Quellarchiv von Project 273 auf. Die Änderung betrifft den Project Manager in DBIDE.EXE. Die Bedienung der Werkzeuge ist in FORM273.md beschrieben.

## Öffnen und bearbeiten

1. Im Reiter **Forms** eine WFM markieren und **Design F4** anklicken oder **F4** drücken. Nach einem Doppelklick startet wie bisher die Formularanwendung. Auch von dort öffnet **F4** den Entwurf der gestarteten Datei.
2. **+ PUSHBUTTON** wählen und auf der Formularfläche ein Rechteck aufziehen. Anschließend den Button in der Mitte verschieben oder an einem der acht Griffe skalieren.
3. **F4** wechselt zwischen Quelltext und Entwurf im selben Fenster. **Strg+Z** nimmt die letzte Änderung zurück. **Strg+S** speichert. **F2** startet die Anwendung.

## Was sich beim Öffnen geändert hat

- Ein bloßer Klick in das unveränderte Feld **Project path** erfordert beim Verlassen kein eingebundenes C-Laufwerk mehr. Damit kann DBIDE das Beispiel von der CD öffnen. Ein tatsächlich geänderter Ordner wird weiterhin geprüft. Mit Esc lässt sich die Eingabe verwerfen.
- Wenn **Forms** leer ist, erzeugt **New Form F4** oder **F4** einen ungespeicherten Entwurf. Ist eine im Projekt eingetragene Datei nicht erreichbar, meldet die Statuszeile ihren Namen und DBIDE öffnet ein neues, ungespeichertes Formular unter einem anderen Namen. Die fehlende Datei wird nicht ersetzt.
- Eine leere WFM zeigt eine freie Entwurfsfläche. Erst der erste platzierte Button fügt die Formularvorlage in den Editor ein.
- Alte WFM-Dateien mit gemeinsamen Zeichenmaßen lassen sich wieder entwerfen. Das gilt bei einer Höhe bis 27, einer Breite bis 132 oder fehlender Breitenangabe und ohne eigene WIN32-Größen. Ein Beispiel mit 48 × 10 Zeichen erscheint als 354 × 226 Pixel. Erst die erste Änderung an einem Button ergänzt WIN32-Blöcke für die Pixelwerte. Strg+Z nimmt die gesamte Änderung in einem Schritt zurück. Beim Öffnen oder Wechseln der Ansicht wird nichts auf die Festplatte geschrieben.
- Der Designer erkennt auch eine FORM-Klasse im aktiven WIN32-Zweig und bis zu acht verschachtelte WITH-Blöcke. Bei berechneten Größen oder anderen nicht unterstützten Konstruktionen bleibt der Quelltext offen. Die Statuszeile nennt die Zeile und den Grund. Der Designer führt beim Öffnen keinen WFM-Code aus.

## Neu bauen

Im Ordner reactos-de mit den zur Basis gehörenden separaten Stage-243-Ressourcen ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Danach das neu erzeugte ISO booten. Eine vorhandene FORM1.WFM auf dem C-Laufwerk hat weiterhin Vorrang vor dem CD-Beispiel.

## Regressionstests

Die Linux-Hosttests benötigen Python und GCC.

```sh
python3 -B -m unittest -v tests.test_stage274 tests.test_stage273 tests.test_stage272 tests.test_stage259
```

Sie prüfen unter anderem die MDI-Nachrichten für Tastatur und Maus, die sichtbare Entwurfsfläche, ältere Zeichenmaße, leere und fehlende Dateien, die Rücknahme der Änderungen und das Ausführen der erzeugten WFM im DBASEW-Interpreter.
