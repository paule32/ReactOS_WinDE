# WordPad in ReactOS DE Stage 319

WordPad startet über **Start → Program → Accessories → WordPad**. Der
Stage-30-Build kompiliert `WORDPAD.EXE` als grafische PE32-Anwendung und
integriert sie in den Anwendungskatalog und das ISO unter
`/WIN32/APPS/WORDPAD.EXE`. Der Desktop-Texteditor und die dBASE-IDE behalten
ihre eigenen Programme und Formate.

**File → Open** importiert binäre Word-97–2003-Dokumente. **File → Save As**
schreibt eine binäre `.DOC`-Datei. Das Eingabefeld ergänzt die Endung bei
Bedarf. Der gemeinsame Dateidialog unterstützt die im System verfügbaren
FAT-Laufwerke und liest auch vom ISO-Laufwerk. Speichern verwendet die
überprüfte Ersetzung des gemeinsamen Dateisystems. Beim ersten Speichern
eines importierten Dokuments zeigt WordPad den Speichern-unter-Dialog an,
damit der Benutzer den Zielpfad und eine eventuelle Ersetzung bestätigen kann.

Der Konverter erhält Unicode-Text, Tabulatoren, Absatzumbrüche sowie direkt
zugewiesenes Fett, Kursiv, Unterstreichen, Durchstreichen, Hoch- und
Tiefstellung. Fremde Schriftfarben werden auf die acht Editorfarben
abgebildet. Der Desktop zeigt Zeichen außerhalb seines Glyphenvorrats als
Ersatzzeichen an. Der Editor speichert das zugehörige Unicode-Zeichen.

Importiert wird nur der Text des Hauptdokuments. Bilder, Tabellenlayout,
Absatz- und Seitenlayout, Schriftfamilien, Formatvorlagen und Makros werden
beim Export ausgelassen. Feldinhalte werden aus den gespeicherten
Feldergebnissen gelesen. Passwortgeschützte und ältere Word-Formate
werden mit einer Meldung abgewiesen. Die binäre Datei und der importierte
UTF-8-Text sind jeweils auf 8 MiB begrenzt.

## Build und Test

Die Build-Skripte verwenden weiterhin die Projektressourcen für Start-Icons,
Amiga-Bootgrafik und C64-Zeichen-ROM. Verwende dafür die Dateien aus deinem
vorhandenen Projektverzeichnis.

```text
python build.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma
python build_iso.py --stage 30
python -m unittest tests.test_project367 tests.test_editor159
```

Der Codec orientiert sich an [MS-DOC] und [MS-CFB].

[MS-DOC]: https://learn.microsoft.com/en-us/openspecs/office_file_formats/ms-doc/
[MS-CFB]: https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-cfb/
