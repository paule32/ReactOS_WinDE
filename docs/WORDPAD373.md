# Stage 324 – TrueType-Kerning in WordPad

Basis ist das vollständige Quellcodearchiv von Stage 323. WordPad liest
die horizontalen Paarabstände aus der geladenen TrueType-Datei. Bei einer
Schrift mit Kerning für `AV` oder `To` rücken die beiden Glyphen entsprechend
zusammen. In Pixel wird erst der gesamte korrigierte Vorschub umgerechnet.
Schreibmarke, Maustreffertest, Auswahl und horizontale Bildlaufleiste verwenden
dieselben Positionen wie die Darstellung.

WordPad unterstützt Vorschubkorrekturen aus dem OpenType-`kern`-Feature der
lateinischen oder Standardschrift in GPOS. Es liest einzelne Paare und
Glyphenklassen. Falls dieses Feature fehlt, verwendet WordPad die horizontale
TrueType-`kern`-Tabelle im Windows-Format 0. Das Kerning gilt innerhalb derselben
Schriftvariante und Schriftgröße. Ein Farbwechsel allein unterbricht das
Kerning nicht. Der automatische Zeilenumbruch bleibt ausgeschaltet. Lange
Zeilen lassen sich horizontal scrollen. Manuelle Umbrüche bleiben erhalten.

## Build und Prüfung

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Die Host-Tests prüfen die Paarabstände mit DejaVu Serif und Liberation Serif,
die Positionsberechnung und das Verhalten bei deaktiviertem Umbruch.
Die geänderten C-Module wurden für IA-32 kompiliert. Für den vollständigen
Build fehlte NASM. Der Test in QEMU mit `TIMES.TTF` steht noch aus.
