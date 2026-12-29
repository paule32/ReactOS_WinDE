# Stage 329 – Registry-Suche und WordPad-Dialoge

Stage 329 verwendet den vollständigen Quellstand von Stage 328.

## Registry Editor

- **Strg+F** öffnet die Suche. Sie durchsucht Schlüsselnamen, Wertnamen und die dargestellten Daten unabhängig von Groß- und Kleinschreibung. Sie öffnet eingeklappte Zweige und markiert den Treffer. **F3** setzt die Suche fort und beginnt nach dem letzten Eintrag wieder oben. Die Daten des geschützten Druck-Tokens bleiben verborgen.
- Die Baumansicht hat keine Überschrift. Beide Listen haben eigene horizontale und vertikale Scrollleisten. Der Splitter und die Spaltengrenzen von **Type** und **Data** bleiben verschiebbar.
- USER32 zeichnet und steuert die Kontextmenüs einschließlich **Neu** mit **REG_SZ**, **REG_BINARY** und **REG_DWORD**. Die Registry-Dialoge verwenden die Eingabefelder, Labels und zentrierten Buttons von USER32.
- Zum Verschieben eines Dialogs dient seine Titelleiste. Während der Dialog geöffnet ist, wartet der zugehörige Registry Editor. Andere Fenster bleiben bedienbar.

## WordPad

- **Help → Application** und **F1** starten den Help Viewer. **Help → About ...** öffnet eine Infobox mit **Ersteller: Jens Kallup**.
- Die Rückfragen zum Speichern und Ersetzen sind kompakt und zur Anwendung modal. Die Rückfrage innerhalb von **Save As** lässt sich an ihrer Überschrift innerhalb des Dateidialogs verschieben. Auch die Titelleiste des Dateidialogs bleibt beweglich.

## Build

Die Ausgabe für Listen und Dialoge verwendet Arial Regular in 10 pt, wenn der ISO-Build `ui10.a8` erzeugt. Unter Windows bezieht der Build die Schrift aus `%WINDIR%\Fonts\arial.ttf`. Alternativ kann `arial.ttf` über `REDE_FONT_DIR` bereitgestellt werden. Die Rasterung verwendet Pillow. Ohne die Schriftdatei verwendet das System seine Ersatzschrift.

Die Quellstandnummer ist 329. Der Boot- und ISO-Build verwendet weiterhin `python build.py --stage 30` und `python build_iso.py --stage 30`.

## Stage 330 – Suchoptionen

- **Schlüssel**, **Wertnamen** und **Daten** sind beim ersten Öffnen der Suche ausgewählt. Mindestens eine dieser Optionen ist für **Find Next** erforderlich.
- **Ganze Zeichenfolge vergleichen** ist anfangs ausgeschaltet. Ist die Option aktiviert, muss der vollständige Name oder der vollständig dargestellte Datenwert mit dem Suchtext übereinstimmen. Der Vergleich ignoriert weiterhin Groß- und Kleinschreibung.
- **F3** übernimmt den zuletzt bestätigten Suchtext und alle Suchoptionen. **Strg+F** zeigt die zuletzt bestätigte Auswahl an. Mit **Tab** wechselt der Fokus, mit **Leertaste** lässt sich die fokussierte Checkbox umschalten.
