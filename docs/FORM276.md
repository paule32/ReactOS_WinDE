# Project 276 – Höhen und Scrollbalken im Form Designer

Grundlage ist Project 275. Öffne die Beispieldatei `examples/designer275/FORM1.WFM` im Project Manager mit F4.

## Bedienung

Ziehe die flache Griffleiste am unteren Rand von **Object Inspector**, **Properties / Events** oder **Objects Palette** mit der linken Maustaste. Die Titelleiste verschiebt weiterhin das ganze Werkzeugfenster. Mit Esc brichst du das Ziehen ab.

Angedockte Fenster teilen sich den verfügbaren Platz auf der jeweiligen Seite. Um die untere Palette zu vergrößern, kannst du auch die Trennlinie direkt über ihr nach oben ziehen. Frei platzierte Fenster lassen sich einzeln anpassen. Die Mindesthöhe beträgt aufgeklappt 72 Pixel. Ist der Designer für alle drei Mindesthöhen zu klein, verschieben die Schaltflächen Up und Down den gesamten Stapel.

| Bereich | Was beim Scrollen sichtbar bleibt |
| --- | --- |
| Object Inspector | Titel und FORM-Knoten |
| Properties / Events | Titel und beide Register |
| Objects Palette | Titel und die Register Standard, Database und Custom |

Jedes Fenster hat rechts einen eigenen vertikalen Scrollbalken. Die Pfeile verschieben den Inhalt zeilenweise. Ein Klick auf die Spur wechselt um eine sichtbare Seite. Den Schieber kannst du direkt ziehen. Wenn alles sichtbar ist, sind die Pfeile deaktiviert. Das Mausrad wirkt auf das oberste Werkzeugfenster unter dem Mauszeiger. Über dem Entwurf scrollt es die Formularfläche.

Die Register merken sich ihre jeweilige Scrollposition. Tab und Umschalt+Tab bringen beim Bearbeiten das gewählte Eigenschaftsfeld in den sichtbaren Bereich. Höhen und Scrollpositionen gelten je geöffnetem Dokument und bleiben beim Wechsel mit F4 erhalten. Sie werden beim Schließen verworfen. Die WFM-Datei und ihre Änderungshistorie bleiben davon unberührt.

![Beispiel mit drei aktiven Scrollbalken](../FORM276.png)

Die Vorschau wurde auf dem Host aus den Zeichenbefehlen des Designers für das Beispielformular erzeugt. Gegenüber der Ausgangsanordnung ist der Object Inspector um 68 Pixel höher, die Palette um 30 Pixel niedriger.

## Neu bauen

Für die Weitergabe der Mausposition beim Scrollen wurden der Kernel und DBIDE geändert. Baue mit den zusätzlichen Ressourcen deiner Projektumgebung ein neues ISO und starte es.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Der zusätzliche Bedienungstest läuft unter Linux mit GCC im Projektverzeichnis.

```sh
python3 -B -m unittest -v tests.test_stage276 tests.test_stage275 tests.test_stage274 tests.test_stage273
```
