# Stage 323 – Proportionale Zeichenbreiten in WordPad

Basis ist das vollständige Quellcodearchiv von Stage 322 mit TTF-Ausgabe.

WordPad verwendet die horizontalen Vorschubbreiten und linken Glyphenabstände aus
der geladenen TrueType-Datei. Ein schmales `i` braucht weniger Platz als
ein breites `W`. Die Glyphen behalten ihre Breite auch bei gemischten
Schriftgrößen. Schreibmarke, Maustreffertest, Auswahl und horizontale
Bildlaufleiste verwenden dieselben Pixelpositionen wie die Darstellung.

Der automatische Zeilenumbruch am rechten Rand ist in WordPad ausgeschaltet.
Lange Zeilen bleiben in einer Zeile und können horizontal gescrollt werden.
Mit Enter oder einem manuellen Umbruch im Dokument beginnt weiterhin eine
neue Zeile. Der automatische Umbruch des separaten Texteditors ist weiterhin
verfügbar.

Times New Roman wird wie in Stage 322 aus deiner `TIMES.TTF` geladen.
Lege sie für die automatische Zuordnung in `C:\FONTS` im Gast ab, oder
wähle die Datei über **Font → Open TrueType Font...** aus.

## Build und Tests

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

20 gezielte Host-Tests bestanden. Der vorhandene PE-Integrationstest
wurde ohne gebaute PE-Anwendungen übersprungen. Die beiden älteren
UI-Tests für PS/2-Scancodes und Menüs scheitern auch in Stage 322.
Die WordPad-Tests prüfen die TTF-Breiten, Cursor und Mausmarkierung,
horizontales Scrollen, ausgeschalteten Umbruch sowie das Abschneiden
links überstehender Glyphen. DejaVu- und Liberation-Tests liefen
zusätzlich mit AddressSanitizer und UndefinedBehaviorSanitizer.
Das Native-Modul wurde gebaut und der IA-32-Supervisor mit Testkatalogen
gelinkt. Ein vollständiger ISO- und QEMU-Test steht aus.
