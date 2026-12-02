# Stage 30 Fix 24 – GNU-MO-Hilfe und gedrückte Dialogbuttons

Basis: Stage 30 Fix 23. Alle bisherigen Projektdateien bleiben erhalten.
Die Änderung betrifft die dBASE-Textumgebung (Bootziel 1). Die Windows-,
C64- und Amiga-Pfade, der Bootloader und FAT32 bleiben unverändert.

## GNU MO und eigene Hilfedateien

`src/apps/dbase/help.po` enthält die vorgegebene UTF-8-Beispielhilfe mit
`index`, `navigation` und dem Anker `verweise`; zusätzlich ist ein Thema
`editor` für die bisherigen Tastenkürzel enthalten. Die zugehörige
`src/apps/dbase/help.mo` ist bereits mitgeliefert. Der native Parser in
`src/native/textui/mo30.h` prüft die GNU-MO-Signatur (0x950412de),
Revision 0, beide Byte-Reihenfolgen, Tabellen-, Hashbereichs-, Stringgrenzen
und NUL-Terminierung aller Einträge. Lookup erfolgt anhand des exakten
msgid, nicht anhand der Reihenfolge oder eines vorausgesetzten Hashes.

Dein eigener Python-PO-Compiler kann weiterhin verwendet werden. Speichere
seine Ausgabe als `src/apps/dbase/help.mo`. Alternativ steht der kleine,
optionale PO-Compiler `tools/build_help.py` für einfache singuläre
UTF-8-msgid/msgstr-Einträge mit mehrzeiligen Strings zur Verfügung:

```sh
python tools/build_help.py src/apps/dbase/help.po src/apps/dbase/help.mo
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Die MO-Datei wird beim Build als unveränderte Bytefolge in das Text-UI-Modul
eingebettet (`tools/build_textui.py`). Der eigentliche GNU-MO-Parser und
Markup-Interpreter laufen im 32-Bit-Kernel. Kein FAT32-Abbild und keine
libintl-/gettext-Runtime im Gast erforderlich. Eine neue MO-Datei benötigt
aktuell einen Neubau von Bootabbild und ISO; sie wird nicht von C: geladen.
Das Build-Script kompiliert die PO-Datei nicht eigenmächtig erneut. Das
mitgelieferte `help_default.inc` ist der feste Beispielkatalog für den
Standalone-Hosttest, nicht die Quelle des produktiven Builds.

Unterstützte Hilfe-Auszeichnungen (`src/native/textui/help30.inc`):

| Markup | Funktion |
| --- | --- |
| `<b>Überschrift</b>` | heller Vordergrund (VGA-Intensität) |
| `<link>'navigation'</link>` | Link zu msgid `navigation` |
| `<ref>'navigation' #verweise</ref>` | Link zu Thema und Anker |
| `<anchor id="verweise"></anchor>` | unsichtbare Zielmarke an Textposition |
| `<anchor id="#verweise"></anchor>` | dieselbe Zielmarke, `#` optional |

Die Verlinkungen werden als lesbare Topic-Namen (bei Referenzen mit Anker)
dargestellt. Mit Mausklick oder Tab/Enter folgt die Hilfe dem Ziel. Der
Anker wird in den sichtbaren Ausschnitt gescrollt, soweit die vorhandenen
Dokumentgrenzen dies zulassen. Fehlende Themen/Anker oder fehlerhaftes
Markup werden in der Titelleiste gemeldet, ohne das bisherige Thema zu
verlieren. Zurück speichert bis zu 16 Topic-/Scrollpositionen.

## F1-Hilfefenster

Cyanfarbener Hintergrund, helle Überschriften, blau dargestellte Links;
markierter Link weiß auf dunkelblau. UTF-8 wird in die verfügbaren
CP437-Glyphen umgesetzt, inklusive der sieben deutschen Sonderzeichen.
F1 oder Help -> Controls öffnet `index`. Das separate, lesende Hilfefenster
ist modal zur Editoroberfläche; die 32 Dokumente bleiben unverändert.

- Oberen Rahmen ziehen: Fenster verschieben.
- Rechte untere Ecke ziehen: Fenstergröße ändern (min. 32x8 Zellen).
- Vertikale Scrollbar in der rechten Rahmenspalte, horizontale in der
  unteren Rahmenzeile; Pfeile, Seitenscroll und Schieber wie im Editor.
- Mausrad: drei Zeilen je Rastung; Pfeiltasten und Bild auf/ab scrollen.
- Tab: nächster Link, Enter: folgen; Backspace oder Back-Button: zurück.
- Esc, F1 oder Close-Button: schließen. Ohne ausgewählten Link schließt
  Enter das Fenster.

## Dialog- und Hilfe-Buttons

Unbetätigt: hellgrauer Hintergrund, schwarze Schrift (Attribut 0x70).
Der untere Schatten ist der obere Halbblock `0xDF`; der rechte Schatten
ist jetzt der Vollblock `0xDB` eine Spalte rechts und eine Zeile tiefer.
Der Schatten benutzt schwarzen Vordergrund auf der Dialoggrundfarbe.

Beim Drücken der linken Maustaste wird der Button um genau eine Spalte
und eine Zeile verschoben und ohne Schatten gezeichnet. Die ursprüngliche
logische Trefferfläche bleibt während des Drückens gültig, damit der
Button nicht allein durch seine optische Verschiebung abbricht. Solange
sich der Zeiger dort befindet, bleibt der Button gedrückt. Verlassen der
Fläche verwirft den Druckvorgang endgültig, auch wenn der Zeiger vor dem
Loslassen zurückkehrt. Nur Loslassen innerhalb der ursprünglichen Fläche
löst die Aktion aus. Tastaturaktionen bleiben unabhängig davon möglich.

## Speicher und Grenzen

Das Text-UI-Modul bleibt bei 0x120000 mit 64 KiB Ladebudget innerhalb des
192-KiB-Kernelabbilds. Version der privaten TUI1-Schnittstelle: 3 (ältere
Bootabbilder werden vom ISO-Builder abgelehnt). Der separate NOLOAD-Zustand
bei 0x55000000 wird auf 352 KiB / 88 Seiten erweitert. Er umfasst zwei
Hilfe-Parsepuffer, den Hilfetext, Link- und Ankermetadaten zusätzlich zu den
bisherigen 32 Dokumenten. Die bestehenden Datenträger-LBAs bleiben gleich.

Grenzen: 40 KiB MO-Datei, 8192 darstellbare Zeichen pro Topic, maximal 64
Links und 64 Anker pro Topic. Keine automatische Sprachumschaltung,
Pluralformauswertung oder vollständige HTML-/Unicode-Darstellung.
Revision 1 wird abgewiesen; die Hilfe benutzt UTF-8 und bei mehreren
NUL-getrennten Übersetzungen die erste. Fett ist im VGA-Textmodus durch
Farbintensität, nicht durch einen neuen Font realisiert. Unbekannte Tags
werden als normaler Text angezeigt.

## Prüfung

- 164 Tests insgesamt, 163 bestanden, 1 übersprungen (NASM nicht verfügbar).
- Neun neue Tests: GNU-MO-Kompatibilität mit Python gettext, Little-/Big-
  Endian, korrupte Header/Tabellen, UTF-8, Topic- und Ankerwechsel,
  Scroll-/Resize-/Move-Funktionen, Button-Capture/Abbruch und Schatten.
- GCC und Clang/LLD erzeugen erfolgreich freestanding ELF32 i386. Das
  Text-UI-Binärmodul mit dem Beispielkatalog misst 19634 (GCC) bzw.
  22339 Bytes (Clang), der i386-Zustand 321440 bzw. 321412 Bytes.
- `test_boot.py` erwartet nach F1 `TEXTUI HELP OPEN`; bei nicht lesbarem
  Index/ungültigem Katalog `TEXTUI HELP CATALOG ERROR`.

Der volle NASM-/ISO-Build und die Darstellung im QEMU-Gast bleiben offen,
da NASM, QEMU und xorriso in der Testumgebung fehlen.

**Nachtrag:** Die hier beschriebene ursprüngliche Vollblock-Schattenform
wurde in [Fix 24a](Stage-30-Fix24a-Readme.md) durch zwei Halbblöcke ersetzt.
