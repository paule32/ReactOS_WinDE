# Stage 30 Fix 22 - dBASE-Editor: Scrollbars, grauer Mauszeiger und Fensterschatten

Basis: Stage 30 Fix 21. Änderungen ausschließlich an der nativen
80×25-Textumgebung (Bootziel 1), ihren Tests und der Dokumentation.
Bootloader, FAT32-/Registry-Code, Windows-Desktop, C64 und Amiga bleiben
unverändert. Kein neues Festplattenabbild erforderlich.

![Vorschau aus den tatsächlichen VGA-Zellen des Hostrenderers](images/stage30-fix22-textui.svg)

## Mauszeiger

Die bisher invertierte Zelle wird durch einen einheitlich dunkelgrauen
Vollblock (CP437 `0xDB`, VGA-Attribut `0x78`) ersetzt. Die Maus bleibt
auch auf Menü- und Statuszeile sichtbar. Der ursprüngliche Zeicheninhalt
wird bei jeder neuen Komposition rekonstruiert; kein schwarzes Symbol
im Mauszeiger und keine zurückbleibende Mausspur. Der echte blinkende
CRTC-Textcursor bleibt unabhängig davon erhalten.

## TScrollBar

In `src/native/textui/textui30.c` teilen Zeichnung und Hit-Tests die
native `TScrollBar`-Geometrie. Der horizontale Scrollbar beginnt nach
16 reservierten Zeichenzellen für die Zeilen-/Spaltenanzeige auf der
unteren Rahmenzeile. Der vertikale Scrollbar befindet sich auf der
rechten Rahmenspalte. Die rechte untere Ecke bleibt der Größenänderung
vorbehalten.

- Pfeile: um eine Zeile bzw. Spalte scrollen.
- Klick auf die freie Spur: seitenweise scrollen.
- Ziehen des proportionalen Schiebers: kontinuierliche Auswahl des Ausschnitts
  auf Zeichenzellenbasis. Bei minimaler Fensterhöhe ist der ein-Zellen-Schieber
  relativ ziehbar. Es gibt noch keine automatische Pfeil-Wiederholung.
- Der Scrollbereich wird aus Zeilenanzahl, längster Zeile und sichtbarer
  Clientfläche errechnet (inklusive legaler Einfügeposition hinter der Zeile).
- Wenn der gesamte Inhalt hineinpasst, bleibt der Scrollbar inaktiv.
- Scrollen verändert weder Dokument, Auswahl noch logische Cursorposition.
  Ein außerhalb der Ansicht liegender Hardwarecursor wird ausgeblendet.
  Die nächste Text- oder Cursoreingabe bringt ihn wieder ins Sichtfeld.
- Verschieben erhält den eingestellten Ausschnitt. Eine Größenänderung
  hält einen zuvor sichtbaren Cursor sichtbar; ansonsten wird die manuell
  eingestellte Ansicht nur auf die neuen Grenzen begrenzt.

## Fensterschatten und Z-Reihenfolge

Der Schatten ist ein um eine Spalte nach rechts und eine Zeile nach unten
versetztes Fensterrechteck, abzüglich des Fensters selbst. Jeder Schatten
wird vor dem zugehörigen Fenster von hinten nach vorn komponiert.

```
shadow_cell = (underlying_cell & 0x00ff) | 0x0700;
```

Das Originalzeichen (Low-Byte) bleibt exakt erhalten, einschließlich
CP437-Umlauten, Rahmen und Desktop-Muster `0xB0`. Das High-Byte erhält
hellgrauen Vordergrund auf schwarzem Hintergrund. Kein neues Schatten-
Muster, keine Abdeckung durch Vollblöcke. Nach dem Verschieben werden
alle zuvor überdeckten Zellen in ihren ursprünglichen Farben sichtbar.
Menü- und Statuszeile bleiben vom Schatten ausgenommen.

Damit auch echte Zeichen anderer Editoren sichtbar werden, unterstützt
Fix 22 bis zu drei unabhängige Editorfenster à 8192 Byte. F2 / File-New
öffnet ein zusätzliches Fenster; die vorhandenen Dokumente bleiben im
RAM erhalten. Mausklick auf eine sichtbare Fensterfläche aktiviert das
Fenster. F7 / Window-Next wechselt zum nächsten Fenster. Der Schatten
selbst ist kein Eingabeziel; Mausklicks können das darunterliegende
Fenster aktivieren. Bei drei offenen Fenstern wird ein weiterer New-Aufruf
mit einem Hinweis abgelehnt. F4 / Schließen fragt weiterhin vor dem
Verwerfen eines nichtleeren Dokuments nach. Zwischenablage ist gemeinsam;
Cursor, Auswahl, Text und Scrollposition sind pro Fenster unabhängig.

Die bisherige 24×5-Mindestgröße, 80×23-Maximalgröße und die erlaubte
Fensterverschiebung bis X=78 / Y=23 bleiben erhalten. Nur geänderte
VGA-Zellen werden an `0xB8000` übertragen. Das Modul wird wie bisher
in den Kernelbereich 0x120000–0x12FFFF eingebettet, ohne neues Bootlayout.

## Kompilieren und testen

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

`test_textui30.py`: sechs zusätzliche Hosttests für Mausblock und Restore,
vertikales und horizontales Scrollen (Pfeil/Seite/Schieber), Markierung
nach Scrollen, Schatten über echtem Text (auch CP437-Umlaut), Wiederherstellung
nach Verschieben, mehrere unabhängige Fenster, minimale Fenstergröße und
Clipping. Die bestehenden Editor-Tests wurden an die beabsichtigte Änderung
von New (weiteres Fenster statt Dokument ersetzen) und den Vollblockzeiger
angepasst; die Verwerfensabfrage beim Schließen bleibt getestet.

`test_boot.py` prüft zusätzlich die zweite Fensteröffnung mit F2 im Gast.
Die Vorschaugrafik enthält die realen Host-Zellwerte mit schematischer
Glyphendarstellung, kein QEMU-Screenshot. NASM/QEMU/xorriso fehlen hier;
der vollständige ISO-Build und die echte Gastbedienung sind offen.
Datei öffnen/speichern und weitere Turbo-Vision-Controls bleiben künftige
Erweiterungen.
