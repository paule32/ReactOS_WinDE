# Stage 254 · Paint und ReactOS DE Help

## Katalog auf dem Host erstellen

Der Editor benötigt Python 3 und PyQt5. Der Konverter arbeitet auch ohne Qt und ohne msgfmt.
Im Projektordner startet der folgende Aufruf den Editor mit dem Beispiel.

```sh
python -m pip install PyQt5
python tools/help_editor254.py data/help/help254.po
```

- **New PO** beginnt einen leeren Katalog. **Open PO** öffnet einen vorhandenen Katalog.
- **New** leert beide Eingabefelder für einen neuen Eintrag. Der erste Eintrag sollte die Kennung `index` haben.
- **Save** schreibt den aktuellen Eintrag in die PO-Datei. Beim ersten Speichern wählst du den Pfad. Ein Klick in die Liste lädt den entsprechenden Datensatz. Änderungen an der Kennung benennen ihn um. Verweise musst du anschließend anpassen.
- **Image** liest ein Bild ein und ersetzt nach Rückfrage den Inhalt von msgstr durch Base64. Wenn die Kennung leer ist, schlägt das Programm `/img/Dateiname` vor. Mit **Save** speichern.
- **Delete** löscht den ausgewählten Datensatz nach Bestätigung.
## Vorschau und Navigation

- Wähle rechts eine msgid. Die linke Seite zeigt den editierbaren HTML-Text, die Mitte die Vorschau. Die beiden Trennleisten lassen sich verschieben.
- Der Text aktualisiert sich beim Schreiben nach etwa 140 ms. Die PO-Datei wird erst mit Save geändert.
- Klicke im Beispiel auf „HTML, Bilder und Verweise“. Der Editor wechselt zum Eintrag `/foo/bar.html`, lädt das Bild aus `/img/bild.png` und zeigt den Link zu `index`.
- Klicke auf „Zurück“ oder drücke Alt+Links für die vorherige Seite. „Index“ öffnet die Startseite. Ein Verweis wie `<a href="#keys">Zur Tastatur</a>` springt zu einem Element mit `id="keys"`.
- Nicht gespeicherte Änderungen kannst du vor einem Seitenwechsel speichern oder verwerfen. Abbrechen lässt den aktuellen Text geöffnet.
- Die Vorschau löst Bildnamen und Links im Katalog auf. Sie verwendet den HTML-Renderer von Qt5. Zeilenumbrüche, Schriften und Tabellen können in HELP.EXE abweichen.

## Bilder

Lege mit New den Eintrag `/img/bild.png` an. Image liest ein Bild ein und übernimmt es als Base64. Klicke auf Save. Der Bildeintrag zeigt das decodierte Bild in der Vorschau. Verwende auf der Hilfeseite `<img src="/img/bild.png">`. Für HELP.EXE müssen Bilder als eigene Katalogeinträge gespeichert sein. Die Qt-Vorschau kann zusätzlich direkt eingebettete Base64-Daten-URIs anzeigen.

## MO-Datei erzeugen

Create öffnet „Speichern unter“. Wähle den Ordner und den Dateinamen. Ohne Dateiendung ergänzt das Programm `.mo`. Bei offenen Änderungen folgt die Frage, ob sie in die PO-Datei übernommen werden sollen. Save übernimmt sie, Discard konvertiert den zuletzt gespeicherten Stand. Beim Abbrechen bleibt das Ziel unverändert. Die Startseite muss `index` heißen.

Ein Katalog lässt sich auch auf der Kommandozeile erstellen.

```sh
python tools/help_editor254.py --compile data/help/help254.po HELP.MO
```

Die Oberfläche bearbeitet einfache UTF-8-Kataloge mit je einem msgstr je msgid. Die leere Kennung ist für den gettext-Header reserviert. Der Editor schreibt die PO-Datei neu und übernimmt keine PO-Kommentare. Kontexte, Pluralformen und unbestätigte Übersetzungen sind für dieses Format nicht vorgesehen. Echte Zeilenumbrüche werden als `\n` gespeichert. Leere Anführungszeichen allein fügen in gettext keinen Zeilenumbruch ein.

## Verweise und Bilder

Der Startseite mit der Kennung `index` kannst du beispielsweise diesen Text zuweisen.

```html
<h1>Meine Hilfe</h1>
<p><a href="/foo/bar.html">Zur Anleitung</a></p>
<a href="#bild">Bild anzeigen</a>
<h2 id="bild">Beispiel</h2>
<center><img src="/img/bild.png" alt="Beispielbild"></img></center>
```

Lege mit **New** und **Save** die Seite `/foo/bar.html` sowie mit **New**, **Image** und **Save** den Bilddatensatz `/img/bild.png` an. Die Kennungen unterscheiden Groß- und Kleinschreibung. Links und Bilder werden ausschließlich im geöffneten Katalog aufgelöst. Anker können über id oder a name definiert werden. HTML fasst Leerraum zusammen. Für sichtbare Umbrüche eignen sich br und p.

## Hilfe im Gast öffnen

Paint öffnet mit **F1** oder **Help → Help Topics** die Anwendung `/WIN32/APPS/HELP.EXE`. **Help → About Paint …** öffnet den an der Titelleiste verschiebbaren Dialog. OK reagiert erst beim Loslassen über der Taste. Verlässt der Mauszeiger während des Drückens die Taste, wird der Klick verworfen.

Der Viewer versucht zuerst `C:/HELP.MO` und danach `D:/WIN32/HELP/HELP.MO` auf der ISO. Der Hotkey **Strg+O** öffnet die Pfadeingabe, etwa für `C:/DEMO.MO`. Auf FAT32 gelten die 8.3-Dateinamen des Gasts. **Strg+A** wählt den Pfad aus. **Enter** lädt den Katalog und **Esc** bricht ab. Ein Druck auf **F5** lädt die aktuelle Datei neu. **Backspace** springt zurück, **F1** zur Startseite. Scrollen funktioniert mit dem Mausrad, dem Scrollbalken sowie Pfeil-, Bild-, Pos1- und Ende-Tasten.

## Umfang

Der lokale Renderer unterstützt b, strong, i, em, u, s, strike, h1 bis h4, p, br, hr, font, code, img, a, table, tr, td, th, ul, li, center, div und span. Er unterstützt einfache Text- und Blockfarben, zentrierte Absätze, Tabellenrahmen und Zellbreiten. Der Arial-Ersatz basiert auf Liberation Sans. Die feste Schrift basiert auf Liberation Mono. Die Glyphen umfassen lateinische Zeichen einschließlich deutscher Umlaute und ausgewählte Satzzeichen. Die Font-Lizenz steht in data/fonts/OFL-Liberation.txt.

Grenzen des Viewers sind 2 MiB pro MO, 16 384 Einträge, 128 KiB HTML pro Thema, 32 768 Zeichenelemente, 256 Links und 128 Sprungziele pro Seite. Bis zu 24 unterschiedliche Bilder pro Seite mit jeweils höchstens 800 × 600 Pixeln werden unterstützt, soweit der freie Speicher reicht. Für PNG, BMP, GIF, JPG und ICO gilt der Bilddecoder von Paint. Der Viewer zeigt Standbilder. Komplexe CSS-Regeln, verschachtelte Tabellen, Skripte und externe Webinhalte werden nicht ausgeführt.

## Build

Das Quellarchiv und ReactOS_DE_Stage243_Resources.zip in dasselbe Verzeichnis entpacken. Im Ordner reactos-de ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
python -m unittest -v test_stage254
```

Beim ISO-Build entsteht der mitgelieferte Katalog aus data/help/help254.po. Die Stage-Nummer 254 bezeichnet den Projektstand. Die Build-Option bleibt bei 30.
