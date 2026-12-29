# Project 275 · Form Designer mit drei Werkzeugfenstern

Grundlage ist Project 274. Öffne im Project Manager **Forms → Design F4** oder **File → New → Form**. Die drei Fenster beginnen am linken Rand des Designers.

![Vorschau der Zeichenbefehle aus dem Hosttest](../examples/designer275/preview.png)

Die Vorschau wurde aus den Zeichenbefehlen von DBIDE für das Beispiel unter `examples/designer275/FORM1.WFM` gerendert. Schrift und Fensterrahmen können im Gast abweichen. Zum Ausprobieren die WFM unter einem freien 8.3-Namen auf das FAT-Laufwerk kopieren und über **Forms → Add** einbinden. Das mitgelieferte CD-Beispiel bleibt unverändert.

## Andocken und auswählen

- Die blaue Titelleiste eines Werkzeugfensters ziehen. Am linken oder rechten Rand loslassen, um es dort anzudocken. In der Mitte bleibt es frei beweglich. Ein Doppelklick auf die Titelleiste wechselt zwischen frei und links angedockt. Esc bricht eine laufende Bewegung ab.
- Die Taste mit dem Minus klappt ein Fenster ein. Das Plus klappt es wieder aus. Bei geringer Höhe verschieben **Up** und **Down** den Stapel. Das Layout bleibt während der Arbeit am geöffneten Dokument beim Wechsel mit F4 erhalten.
- Der **Object Inspector** zeigt die FORM mit ihren Komponenten. Die Wurzel lässt sich aufklappen. Die Pfeile blättern durch längere Listen. Die Auswahl im Baum und auf dem Formular ist gekoppelt. Tab und Umschalt+Tab wechseln die Auswahl. Ein Klick in die freie Formularfläche wählt die FORM aus.
- **Properties / Events** zeigt links die Eigenschaft oder das Ereignis und rechts das Eingabefeld. Ein Klick markiert den bisherigen Wert. Enter oder ein Klick außerhalb übernimmt die Eingabe, Esc verwirft sie. Tab springt zur nächsten Eigenschaft. Strg+Z und Strg+Y arbeiten mit dem Änderungsverlauf der WFM.

## Properties

Die Auswahl der FORM zeigt ihre Werte für Left, Top, Width, Height und Text. Left und Top beziehen sich auf den virtuellen Desktop, bei Komponenten auf die Clientfläche der FORM. Width und Height der FORM schließen Rahmen und Titel ein. Beispielsweise kann man 84 × 72 Pixel eingeben. Die Größen müssen positiv sein und dürfen 16384 Pixel nicht überschreiten. Bei einer sehr kleinen FORM ohne nutzbare Clientfläche lassen sich die Maße im Inspector korrigieren.

Für CheckBox und RadioButton gibt es zusätzlich Checked mit 0 oder 1. ListBox hat einen nullbasierten ItemIndex. Bei ListBox trennt ein senkrechter Strich die Einträge im Feld Text, etwa `Berlin|Dresden|Hamburg`. Bei der sichtbaren Table trennt er die Spaltenüberschriften.

## Events

1. Einen PushButton platzieren oder im Baum auswählen.
2. **Events** anklicken. Ein Doppelklick in das leere Feld rechts von **OnClick** verbindet das Ereignis mit der Komponente und öffnet den WFM-Editor. Die Schreibmarke steht in der neuen Prozedur.
3. Zwischen PROCEDURE und RETURN die gewünschte Aktion einfügen. F4 zeigt wieder den Entwurf, Strg+S speichert und F2 startet das Formular.

```dbase
  THIS.PushButton1.OnClick = class::PushButton1_onClick
  PROCEDURE PushButton1_onClick
    ? "Button angeklickt"
    RETURN
```

Der Name lässt sich auch manuell ohne Klammern oder Präfix eingeben. Enter legt eine noch fehlende Routine an. Bei einer vorhandenen Routine springt der Doppelklick zu ihrer Deklaration. Ein leeres Feld löst die Verbindung, der bisherige Prozedurtext bleibt erhalten. Für die FORM und die fünf visuellen Typen steht OnClick zur Verfügung. Die nicht visuellen Datenbankobjekte haben keine Mausereignisse.

## Objects Palette

Komponente anklicken und auf der FORM platzieren oder mit gedrückter linker Maustaste aufziehen. Die acht Griffe ändern die Größe. Der Designer unterstützt bis zu 16 Komponenten je WFM.

| Tab | Einträge | Verhalten |
| --- | --- | --- |
| Standard | PushButton, CheckBox, RadioButton, ListBox, Table | Sichtbare Elemente. RadioButtons derselben FORM bilden eine Gruppe. Table erzeugt TABLEGRID mit Spaltenüberschriften und einem leeren Raster. |
| Database | Session, DataSource, Table, Query | Im Designer als Symbole platzierbar. Die GUI-Laufzeit erzeugt nicht sichtbare Objekte. Table verwendet die Klasse TABLE. |
| Custom | Leer | Für eigene Komponenten vorgesehen. |

Datenbankverbindungen, automatische Datenbindung, Abfrageausführung und Registrierung eigener Komponenten sind nicht Bestandteil dieser Version. Die Komponenten aus der Palette werden in WIN32-Abschnitten der WFM gespeichert. Gemeinsame Zeichenmaße des DOS32-Zweigs bleiben erhalten. Die statische Analyse unterstützt wie bisher eine FORM pro WFM und einfache Zahlenwerte. Die Anordnung der Werkzeugfenster ist keine Eigenschaft der gespeicherten Anwendung.

## Build und Test

Mit den separaten Ressourcen der Projektbasis DBIDE, DBASEW und DBRUN zusammen neu bauen und das neu erstellte ISO booten.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Hosttests mit Linux und GCC im Projektverzeichnis ausführen.

```sh
python3 -B -m unittest -v tests.test_stage275 tests.test_stage274 tests.test_stage273 tests.test_stage272 tests.test_stage267
```
