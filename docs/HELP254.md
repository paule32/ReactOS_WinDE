# Stage 254 · Paint und ReactOS DE Help

## Katalog auf dem Host erstellen

Der Editor benötigt Python 3 und PyQt5. Der Konverter arbeitet auch ohne Qt und ohne msgfmt.
Im Projektordner startet der folgende Aufruf den Editor mit dem Beispiel.

```sh
python -m pip install PyQt5
python tools/help_editor.py data/help/help258.po
```

- **New PO** beginnt einen leeren Katalog. **Open PO** öffnet einen vorhandenen Katalog.
- **New** leert die Eingabefelder für einen neuen Eintrag. Der erste Eintrag sollte die Kennung `index` haben.
- **Save** schreibt den aktuellen Eintrag in die PO-Datei. Beim ersten Speichern wählst du den Pfad. Ein Klick in die Liste lädt den entsprechenden Datensatz. Änderungen an der Kennung benennen ihn um. Verweise musst du anschließend anpassen.
- **Image** liest ein Bild ein und ersetzt nach Rückfrage den Inhalt von msgstr durch Base64. Wenn die Kennung leer ist, schlägt das Programm `/img/Dateiname` vor. Mit **Save** speichern.
- **Delete** löscht den ausgewählten Datensatz nach Bestätigung.

## Themen und Inhaltsverzeichnis

Gib unter **msgid** den internen Namen ein, zum Beispiel `/foo/index.html`. In **Thema** trägst du `Dies ist der Index` ein. Mit **Save** speicherst du beide Teile als eine Kennung. Beim Laden trennt der Editor die Felder wieder.

```po
msgid "</foo/index.html>{Dies ist der Index}"
msgstr ""
"Erste Zeile<br>"
"Zweite Zeile"
```

Der interne Name muss im Katalog eindeutig sein. Als Startseite gelten `index`, `index.html` oder `/index.html` in dieser Reihenfolge. Alte Kennungen ohne Titel bleiben erhalten. Für einen Link reicht der interne Name, etwa `<a href="/foo/index.html">Zum Index</a>`. Eine Änderung des Themas lässt solche Links gültig. Bei Änderungen des internen Namens müssen HTML-Verweise angepasst werden.

### index.toc bearbeiten

1. Speichere die Themen, die im Inhaltsverzeichnis stehen sollen.
2. Klicke neben dem Themenfeld auf **index.toc**. Beim ersten Aufruf erstellt der Editor aus vorhandenen Textseiten eine Liste. Bei weiteren Aufrufen öffnet er den gespeicherten Eintrag.
3. Trage im linken Textfeld pro Zeile einen Titel und dahinter den internen Namen in spitzen Klammern ein. Jede Unterebene beginnt mit genau zwei zusätzlichen Leerzeichen (ASCII 32). Die erste Zeile beginnt links. Leerzeilen sind möglich. Tabulatoren und übersprungene Ebenen führen beim Export zu einer Fehlermeldung.
4. Speichere mit **Save** und exportiere über **Create**. Bei aktiviertem **Edit → Compress Text** wird auch das Verzeichnis komprimiert.

```text
Inhalt<index>
  Sektion A<sectiona>
  Sektion B<sectionb>
    Abschnitt B1<abschnittb1>
    Abschnitt B3<abschnittb3>
      Sub-Sektion B3 1<subsectionb31>
```

Das Verzeichnis ist ein Klartext-Eintrag mit der Kennung `<index.toc>` in der PO-Datei. Der Export übernimmt ihn in dieselbe MO-Datei wie die Themen. Die Beispielquelle enthält den gezeigten Baum samt Seiten, weiteren Programmen und einer Seite mit eingebettetem Bild. Neue Seiten lassen sich später im Inhaltsverzeichnis ergänzen. Das Umbenennen einer Seite aktualisiert die dazugehörigen Knoten im Editor. Eigene Knotentitel bleiben erhalten.

Die Viewer suchen zuerst die vollständige Kennung wie `<subsectionb31>{Sub-Sektion B3 1}`. Ein abweichender Knotentitel ist zulässig, wenn der interne Name auf ein vorhandenes Thema verweist. Verglichen wird unter Beachtung der Groß- und Kleinschreibung. Der Export prüft die Ziele und die Einrückung. Das Verzeichnis unterstützt bis zu 64 Ebenen und 16 384 Knoten bei höchstens 128 KiB UTF-8-Klartext. Kataloge ohne Inhaltsverzeichnis erscheinen als flache Liste.

### Im Baum navigieren

- Klicke auf den Text oder das Symbol eines Knotens, um die Seite zu öffnen. Der Pfeil bzw. das Plus- oder Minuszeichen daneben klappt den eigenen Zweig auf und zu.
- **Strg+F** fokussiert das Suchfeld. Der Filter durchsucht Titel und interne Namen. Die Vorfahren der Treffer bleiben sichtbar. **Enter** öffnet einen Treffer, **Esc** entfernt den Filter. Beim Löschen des Filters werden die vorherigen Klappzustände wiederhergestellt.
- Ziehe den Trennbalken zwischen Inhaltsverzeichnis und HTML-Ansicht. Im Gast scrollt das Mausrad im zuletzt angeklickten Bereich. Der Gastfilter unterstützt die Eingabe von druckbaren ASCII-Zeichen. Für Titel mit Umlauten eignen sich auch die internen Namen als Suchbegriffe.

## Hilfe-Editor und Viewer 258

Die beiden verschiebbaren Trennleisten regeln die Breite von HTML-Editor, Vorschau und Liste. Der Quelltext bleibt ohne automatischen Umbruch. Im Editor sind beide Scrollbalken ständig sichtbar. Das Mausrad scrollt vertikal, Umschalt+Mausrad horizontal.

| Menü | Einträge und Tastenkürzel |
| --- | --- |
| File | New (Strg+N), Open (Strg+O), Save (Strg+S), Exit (Strg+F4) |
| Edit | Undo (Strg+Z), Redo (Strg+Y), Cut (Strg+X), Copy (Strg+C), Paste (Strg+V), Select All (Strg+A), Compress Text |
| Help | About ... (F1) |

Wie bisher beginnt **New** einen Eintrag im aktuellen Katalog. **New PO** startet einen eigenen Katalog. **Save** speichert den Eintrag und die PO-Datei. **Create** öffnet den Dialog für die MO-Zieldatei.

### Komprimierte Hilfe

**Edit → Compress Text** gilt für den nächsten und alle weiteren Exporte in dieser Sitzung, bis die Option wieder ausgeschaltet wird. Standardmäßig ist sie aus. Die PO-Quelle bleibt lesbar. Ohne Kompression entsteht eine gewöhnliche MO-Datei. Aktiviere die Option für den neuen Qt5-Viewer und die aktualisierte HELP.EXE. Ältere Viewer und normale gettext-Leser liefern bei komprimierten Einträgen den kodierten Text.

Der MO-Dateikopf und die msgid-Werte behalten das GNU-Format. Die erste Zeile des leeren Metadateneintrags lautet bei aktivierter Kompression `X-ReactOS-DE-Help: Z1`. Jedes Textfeld enthält `Z1:` und dahinter die Base64-Darstellung von vier Bytes UTF-8-Länge in Big Endian und dem zlib-Datenstrom mit Adler-32. Dadurch enthält der Nutztext keine Nullbytes. Bei sehr kurzen Texten kann der Platzbedarf steigen. Die Base64-Bilddaten bleiben direkt lesbar. Im Gast decodiert dieselbe Routine die Bilddaten und die komprimierten Textblöcke. Der Gast entpackt nur die angeforderte Seite.

Für die MO-Datei gilt ein Limit von 2 MiB. Komprimierte Hilfeseiten dürfen entpackt je 128 KiB UTF-8-Text enthalten. Der Editor begrenzt den entpackten Katalog bei der Kompression auf 16 MiB. Der Qt5-Viewer öffnet einfache UTF-8-Hilfekataloge mit Startseite, auch in Big Endian.

### Viewer auf dem Host

Lege **help_editor.py** und **help_viewer.py** in denselben Ordner. Der Viewer verwendet den MO-Reader und die HTML-Vorschau aus dem Editor. Er öffnet ohne Dateinamen ein leeres Fenster mit **File → Open**. Mit **Strg+O** öffnest du eine MO-Datei. Die Liste lässt sich filtern, auch ein einzelner Bildeintrag lässt sich ansehen. **Alt+Links** und **Alt+Rechts** wechseln durch den Verlauf, **Alt+Pos1** öffnet den Index und **F5** lädt die Datei neu. Links und Bilder werden lokal aus dem Katalog aufgelöst.

## Werkzeugleiste im HTML-Editor

| Taste | Kürzel | Funktion |
| --- | --- | --- |
| **B** | Strg+B | Markierung fett setzen |
| *I* | Strg+I | Markierung kursiv setzen |
| U | Strg+U | Markierung unterstreichen |
| Link … | Strg+K | Hilfeseite aus den vorhandenen msgid-Einträgen auswählen |
| Bild … | Strg+Umschalt+I | Gespeichertes Bild anhand der msgid und des Vorschaubilds auswählen |

Markiere Text im HTML-Quelltext. Die Schaltflächen setzen die Tags `<b>`, `<i>` und `<u>`. Die Auswahl bleibt erhalten, sodass du Stile kombinieren kannst. Ein erneuter Klick entfernt das zugehörige Tag-Paar um dieselbe Auswahl. Mit Strg+Z machst du jeweils einen Schritt rückgängig.

Bei **Link …** wird der markierte HTML-Abschnitt zum Linktext. Ohne Auswahl kannst du einen Linktext angeben. Lässt du das Feld leer, erscheint die Kennung selbst. Das Suchfeld filtert die Liste der Hilfeseiten. Bestätige mit **Einfügen** oder per Doppelklick.

**Bild …** setzt an der Schreibmarke ein Bild wie `<img src="/img/bild.png"></img>` ein. Eine Markierung wird dabei ersetzt. Die Liste zeigt lesbare Base64-Bilder bis 800 × 600 Pixel, auch ohne Dateiendung. Neue Bilddateien importierst du unten über **New**, **Image** und **Save**. Öffne anschließend die gewünschte Hilfeseite und wähle oben **Bild …**. Bei einem geöffneten Bildeintrag ist die HTML-Werkzeugleiste deaktiviert.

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

Create öffnet „Speichern unter“. Wähle den Ordner und den Dateinamen. Ohne Dateiendung ergänzt das Programm `.mo`. Bei offenen Änderungen folgt die Frage, ob sie in die PO-Datei übernommen werden sollen. Save übernimmt sie, Discard konvertiert den zuletzt gespeicherten Stand. Beim Abbrechen bleibt das Ziel unverändert. Die Startseite muss vorhanden sein.

Ein Katalog lässt sich auch auf der Kommandozeile erstellen.

```sh
python tools/help_editor.py --compile --compress data/help/help258.po HELP.MO
python tools/help_viewer.py HELP.MO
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
python build_iso.py --stage 30 --compress-help
python -m unittest -v tests.test_stage254 tests.test_help258 tests.test_help257 tests.test_help_editor256
```

Ohne --compress-help erzeugt der ISO-Build die ursprüngliche unkomprimierte Hilfe. Beim ISO-Build entsteht der mitgelieferte Katalog aus data/help/help258.po. Die Stage-Nummer 254 bezeichnet den Projektstand. Die Build-Option bleibt bei 30.
