# WordPad mit TrueType-Schriftausgabe

Dieses Quellcodearchiv basiert auf Stage 321 Fix 5.

## Times New Roman im Gast verwenden

1. Kopiere deine `TIMES.TTF` in das Gastverzeichnis `C:\FONTS`. Lege
   `FONTS` bei Bedarf an. Kopiere für die weiteren Schriftschnitte auch
   `TIMESBD.TTF`, `TIMESI.TTF` und `TIMESBI.TTF`.
2. Öffne WordPad nach dem Kopieren neu und wähle **Font → Times New Roman**.
   Markiere Text, um die Schrift auf diese Auswahl anzuwenden.
3. Über **Font → Open TrueType Font...** kannst du eine TTF-Datei direkt
   auswählen. WordPad liest den Familiennamen aus der Datei und wendet ihn
   auf die Auswahl oder die weitere Eingabe an.

WordPad findet zu Dokumentnamen passende TrueType-Familien in `C:\FONTS` und
`D:\WIN32\FONTS`. Beide Verzeichnisse werden einmal pro WordPad-Prozess
durchsucht. Für eine Aufnahme ins eigene ISO können die Dateien vor dem
ISO-Build in `data/fonts` abgelegt werden. Eine direkt aus einem anderen
Ordner geöffnete Schrift ist im laufenden WordPad verfügbar. Für die spätere
automatische Auflösung benutze einen der beiden Schriftordner. RTF und DOCX
speichern den Schriftfamiliennamen.

Der Rasterizer verarbeitet TrueType-Konturen und übliche zusammengesetzte
Glyphen wie Umlaute. WordPad verwendet passende reguläre, fette und kursive
Dateien, sofern sie vorhanden sind, und kann Fett/Kursiv aus einer verfügbaren
Schrift ableiten. Die vorhandenen Vorschauschriften dienen als Rückfall.
Die Vorschau arbeitet weiterhin mit dem festen WordPad-Zeichenraster. Dateien
bis 4 MiB mit TrueType-Konturen sind unterstützt. Sammlungen (`.TTC`),
CFF-Umrisse, Hinting und komplexe Schriftformung gehören nicht zum Renderer.

## Build und Prüfung

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Der vorhandene Projektordner liefert bei Bedarf die zusätzlichen
Build-Ressourcen wie das C64-Zeichen-ROM. Unter Linux prüft
`python -m unittest tests.test_project371 tests.test_project369 tests.test_project368`
die TTF-Ausgabe sowie den DOCX-/RTF-Code. In der Entwicklungsumgebung
bestanden 17 Host-Tests. Der separate PE-Test wurde übersprungen.
Die Schrifttests verwendeten lokale DejaVu- und Liberation-Fonts.
Die IA-32-C-Quellen und das Native-Modul wurden gebaut. Der vollständige
ISO-Build und ein Test im QEMU-Gast stehen aus.
