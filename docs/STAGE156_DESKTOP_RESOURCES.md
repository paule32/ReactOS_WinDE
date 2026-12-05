# Stage 156 - Microsoft Sans Serif und ICO-Ressourcen

Verbindliche Basis: Stage 155. Der 12-Fenster-Desktop und seine bisherigen Funktionen bleiben erhalten.

## Ressourcen vor dem Build

- `data/fonts/micross.ttf`: Microsoft Sans Serif Regular (eigene, entsprechend lizenzierte Datei). Weitere TTF-Dateien in diesem Verzeichnis werden ebenfalls in die ISO kopiert. Kein proprietärer Font wird mit dem Quellcode geliefert.
- `assets/start/*.ico`: Originaldateien für die Startmenü-Rollen. Die Namen können direkt `programs.ico`, `documents.ico`, `settings.ico`, `find.ico`, `help.ico`, `run.ico`, `shutdown.ico`, `console.ico`, `explorer.ico`, `font.ico`, `info.ico`, `window.ico`, `text.ico`, `paint.ico`, `calculator.ico`, `start.ico`, `network.ico`, `recycle.ico` lauten. Groß-/Kleinschreibung ist unerheblich.
- Optional `assets/start/icons.json`, z.B. `{"programs":"MyPrograms.ico","console":"MSDOS.ico"}`. Unbekannte Rollen oder fehlende referenzierte Dateien werden als Buildfehler gemeldet.
- `REDE_FONT_DIR` und `REDE_START_ICON_DIR` können die jeweiligen Host-Verzeichnisse überschreiben. Ohne diese Variablen werden die oben genannten relativen Pfade verwendet.

ICO-Dekodierung verwendet Pillow (`python -m pip install Pillow`), nur wenn tatsächlich ein ICO für eine Menürolle benutzt wird. Aus den ICO-Dateien wird vorzugsweise die 16x16-Variante als RGB565 mit binärer Transparenz eingebettet. Existiert nur eine andere Größe, wird sie auf 16x16 skaliert. Task-Switcher und Desktop verwenden weiterhin die 32x32-Darstellung aus dem eingebetteten 16x16-Bild. Für fehlende Rollen bleiben die mit Stage 155 gelieferten BMP-Dateien erhalten. Alle Original-ICO-Dateien (auch nicht eingebettete) werden zusätzlich nach `/data/icons` kopiert; nicht zugeordnete Dateien sind Ressourcen, aber nicht automatisch Menüeinträge. Kein Zugriff auf das Windows-Laufwerk im Gast.

## Build

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Das ISO enthält `/data/fonts/micross.ttf` und `/data/icons/*.ico`, wenn die entsprechenden Quelldateien vorhanden sind. Ohne diese Dateien wird weiterhin ein bootfähiges Image mit den vorhandenen Ersatzressourcen erstellt. Die Dateinamen werden beim ISO-Staging kleingeschrieben; Kollisionen werden abgewiesen. Die bereits vorhandenen ISO-/USB-/Recovery-Varianten bleiben bestehen; der neue Systemfont wird im regulären graphischen Desktop mit gemountetem ISO geladen.

## Laufzeit

Nach den vorhandenen Boot-Selbsttests wird das ISO über den bestehenden ATAPI-/AHCI-ISO9660-Pfad gemountet. Vor dem Start des WDMHOST wird die Schrift begrenzt (max. 1 MiB) aus `/data/fonts/micross.ttf` gelesen. Das native Modul erzeugt drei 16x16-ASCII-Glyphenatlanten (12 px regular, 12 px synthetisch verstärkt, 13 px synthetisch verstärkt). Der bisherige Atlas-Speicher wird wiederverwendet; ein Gültigkeitsbyte wird erst nach erfolgreicher Rasterisierung gesetzt. Die Font-Rohdaten werden anschließend freigegeben. Der normale Grafikpfad invalidiert dann alle 12 Fenster-Caches und zeichnet neu. Bei fehlendem oder ungültigem Font wird die Bitmap-Schrift verwendet. Der alte FAT32-Arial-Helfer bleibt für Kompatibilitätstests im Quellcode, wird vom graphischen Desktop aber nicht mehr aufgerufen.

Menüs, Titel, Buttons, Checkbox-Texte, Labels, Taskleiste, Uhr, Explorer, Font-Viewer-Bedienoberfläche, Scratchpad und weitere bereits vorhandene UI-Texte verwenden den gemeinsamen Glyphenatlas. Der Startmenü-Schriftzug wird aus einem farbigen TTF-Renderpuffer gedreht und bleibt gelb auf navy. Der Texteditor nutzt proportionale Zeichenbreiten für Zeilenumbrüche. Die Terminal-Zeichen bleiben bewusst in Festbreite; die Vorschau des Font Viewers zeigt weiterhin die jeweils ausgewählte Schrift. Nicht-ASCII- und nicht unterstützte Glyphen greifen auf die Bitmap-Ersatzschrift zurück. Der dBASE-VGA-Textmodus ist davon unabhängig.

## Verifikation und Grenzen

- 28 gezielte Hosttests: `python -m unittest -v test_desktop156 test_desktop155 test_ui_font30 test_desktop154 test_wdm153 test_compositor`
- Zwei zusätzliche native Fonttests bestanden.
- Native i386-Modul: Image 69660 / 196608 Bytes, BSS 120612 / 196608 Bytes.
- PE32- und Ring-3-Supervisor-Build erfolgreich (Supervisor inkl. Loader 91362 Bytes bei Testbasis 0x110000).
- ICO-Tests verwenden temporär erzeugte Testbilder. TrueType-Tests verwenden lokal vorhandene Liberation Sans als Testfixture, keine mitgelieferte Microsoft-Schrift.
- Kein vollständiger NASM-/ISO-/QEMU-Build in dieser Umgebung. Der tatsächliche ISO-Mount und die Darstellung mit Microsoft Sans Serif sowie den lokal vorhandenen ICO-Dateien müssen im Gast getestet werden. Kein GitHub-Commit.
