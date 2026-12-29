# Project 273 · Grafischer Form Designer

Der Form Designer ist eine zweite Ansicht des WFM-Editors in DBIDE.EXE. Er baut auf Project 272 auf. Entwurf und Quelltext verwenden dieselbe Datei, denselben Änderungsverlauf und denselben Speicherdialog. Es wird keine zusätzliche Layoutdatei benötigt.

## Erste Schritte

1. Im Project Manager **File → New → Form** wählen. Alternativ in **Forms** die Taste **Einfg** drücken. Das neue MDI-Fenster zeigt den Entwurf.
2. **+ PUSHBUTTON** anklicken. Ein Klick in die graue Formularfläche setzt einen Button mit einer Standardgröße von 106 × 26 Pixeln. Alternativ zum Zeichnen die linke Maustaste gedrückt halten, ein Rechteck aufziehen und loslassen. Die Zeichenrichtung ist frei.
3. Den Button in der Mitte greifen und mit gedrückter linker Maustaste verschieben. Die acht quadratischen Griffe an Ecken und Kanten ändern seine Größe. Die untere Leiste zeigt Namen und Pixelwerte während der Bewegung. Die Punkte dienen der Orientierung. Eine Rasterbindung gibt es nicht.
4. Über **Source F4** die WFM öffnen. Zum Ändern der Beschriftung den Text in Anführungszeichen im Aufruf von NEW PUSHBUTTON bearbeiten. Ereignisse wie OnClick lassen sich im Quelltext ergänzen. **F4** kehrt zum Entwurf zurück.
5. Mit **Strg+S** speichern und mit **F2** starten. Beim ersten Speichern den Namen und das Zielverzeichnis wählen. Die bisherige Übersetzung zu WFO bleibt erhalten.

Für bestehende Dateien unter **Forms** die gewünschte WFM auswählen und **Design F4** anklicken. **F5** öffnet die Quelltextansicht. Die Schaltfläche **Form Design F4** befindet sich dort rechts unten. Ein Doppelklick auf das Projektsymbol startet die Datei weiterhin.

## Bedienung

| Aktion | Bedienung |
| --- | --- |
| Platzierung vorbereiten | + PUSHBUTTON oder Einfg |
| Auswahlmodus | Select oder Klick auf die freie Formularfläche nach dem Platzieren |
| Verdeckten Button auswählen | Tab oder Umschalt+Tab |
| Laufende Mausbewegung abbrechen | Esc |
| Eine Änderung zurücknehmen oder wiederholen | Strg+Z oder Strg+Y |
| Selbst erzeugten Button entfernen | Delete oder Entf |
| Große Entwürfe verschieben | Mausrad und Scrollleisten |
| Hilfe anzeigen | F1 |

DBIDE übernimmt eine Mausbewegung erst beim Loslassen als eine einzelne Änderung. Ein Klick auf einen Button im Entwurf löst kein OnClick-Ereignis aus. Zum Testen der Ereignisroutinen dient F2. Beim Verkleinern des Designerfensters bleibt die Größe des Formulars erhalten.

## Speicherung und Grenzen

- Der Designer unterstützt ein statisch beschriebenes Formular je WFM mit CLASS … OF FORM oder dem älteren Muster f = NEW FORM() vor f.ReadModal() bzw. f.Open(). Die Formulargröße wird in der Quelle über Width und Height geändert.
- Die Größe des Formulars umfasst den Rahmen und die Titelleiste. Die Button-Koordinaten beziehen sich auf die linke obere Ecke der Clientfläche, wie in Project 272. Die grafische Laufzeit überträgt maximal 16 Buttons pro Formular.
- Der Designer liest einfache NEW PUSHBUTTON-Aufrufe, direkte Zuweisungen und WITH-Blöcke. Der aktive GUI-Zweig wird ausgewertet, ohne Benutzercode auszuführen. Bei nicht unterstützten Konstruktionen wie berechneten Abmessungen bleibt der Quelltexteditor verfügbar. Dynamisch erzeugte Steuerelemente, Makros, Includes und Methoden lassen sich nur zur Laufzeit vollständig auswerten.
- Neue Buttons erhalten freie Namen wie PushButton1 und einen eigenen WIN32-Abschnitt. Bereits vorhandene Zahlenwerte in einfachen WIN32-Blöcken werden direkt aktualisiert. Für gemeinsame oder fehlende Angaben fügt der Designer bei Bedarf einen WIN32-Block hinzu. Die Zeichenblockwerte für DOS32 bleiben erhalten.
- Automatisches Löschen ist auf unveränderte, vom Designer erzeugte Blöcke ohne weitere Referenz auf den Buttonnamen beschränkt. Für handgeschriebene Komponenten, eigene Ereignisse oder zusätzliche Referenzen die Quelle mit F4 bearbeiten.
- Die Statusanzeige der Laufzeit und deren zusätzliche Schaltfläche Close gehören nicht zum Formularentwurf.

## Build und Test

Wie bei Project 272 werden für den vollständigen Build die separaten Stage-243-Ressourcen benötigt. Im Ordner reactos-de ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Der Hosttest benötigt Linux, Python und GCC.

```sh
python3 -B -m unittest -v tests.test_stage273 tests.test_stage272 tests.test_stage240.Project240.test_clients
```

Der Test steuert die MDI-Nachrichten von DBIDE, liest die Dateien nach dem Speichern erneut und führt sie über den Quelltextpfad von DBASEW aus. Er prüft unter anderem alle acht Griffe, Rückgängig und Wiederholen, Scrollen, den ursprünglichen OnClick-Handler sowie den Erhalt der DOS32-Zeilen und der CRLF-Zeilenenden des Beispiels.
