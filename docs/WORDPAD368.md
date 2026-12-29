# WordPad in ReactOS DE Stage 320

**File → Open** zeigt `.DOC` und `.RTF` an. **File → Save As** bestimmt
das Dateiformat anhand der Dateiendung. Bei einem Dokument mit RTF-Formatierung
schlägt WordPad `.RTF` vor und ergänzt die Endung bei Bedarf. Der erste
Speichervorgang nach einem Import fragt nach dem Ziel, damit das Original
bei einem eingeschränkten Import erhalten werden kann.

- **Font** bietet Times New Roman, Arial und Courier New für markierten Text
  oder die weitere Eingabe an.
- **Size** bietet 8, 10, 12, 14, 16, 18, 24 und 36 pt.
- **Align** richtet den Absatz an der Einfügemarke oder alle markierten
  Absätze linksbündig, zentriert, rechtsbündig oder im Blocksatz aus.
- **Edit → Undo / Redo** erfasst die Formatierung ebenso wie Textänderungen.

Der RTF-Codec erhält Unicode, Schriftartnamen, Größen in Halbpunkt-Schritten,
Absatzausrichtung, harte und weiche Umbrüche sowie die vorhandene direkte
Zeichenformatierung. Der Editor stellt die drei Schriftfamilien mit
mitgelieferten Rasterzeichen dar. Andere Fontnamen bleiben im Dokument
erhalten. Für die Vorschau verwendet WordPad pro Zeile ein Zeichenraster und
bildet Schriftgrößen bis 36 pt maßstäblich ab. RTF-Dateien mit Unicode oder
Windows-1252-Text können geöffnet werden. Für andere Quellcodepages werden
ASCII und explizite Unicode-Angaben unterstützt.

WordPad importiert den bearbeitbaren Haupttext. Bilder, eingebettete Objekte
und komplexes Layout werden ausgelassen. Die Länge einer Datei und ihres
importierten UTF-8-Texts ist auf jeweils 8 MiB begrenzt. Das binäre
Word-97–2003-Format aus Stage 319 steht weiterhin zur Verfügung. Beim
Speichern mit Schrift-, Größen- oder Absatzformaten verwendet WordPad RTF.

Die TTF-Rasterderivate im Editor basieren auf Liberation Serif, Sans und Mono.
Ihre Lizenz liegt in `docs/licenses/wordpad-fonts.txt`.

```text
python build.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma
python build_iso.py --stage 30
python -m unittest tests.test_project368 tests.test_project367 tests.test_editor159
```

Der vollständige ISO-Build nutzt die Start-Icons, Amiga-Bootgrafik und das
C64-Zeichen-ROM aus dem vorhandenen Projektordner wie in Stage 319.
