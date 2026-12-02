# Stage 30 Fix 28 - dBASE DOS-Konsole mit fortlaufendem Prompt

Verbindliche Basis: `reactos-de-stage30-fix27.zip`. FAT32, ATA-PIO, DIR,
aktuelle Verzeichnisse, Editor, Hilfe und Bootlayout bleiben unveraendert.
Vorhandene formatierte Festplattenabbilder koennen weiterverwendet werden.

## Bedienung

- Der Prompt wird unmittelbar unter der letzten Ausgabe gezeichnet, nicht
  in einer fest reservierten letzten Bildschirmzeile. Die 22 Textzeilen
  (VGA-Zeilen 2 bis 23, nullbasiert) werden komplett genutzt.
- ENTER uebernimmt den Befehl einmal in den Textverlauf, kopiert ihn in
  einen separaten Parserpuffer und setzt Eingabe, Cursorposition und
  Historiennavigation vor der Ausfuehrung zurueck. Ausgaben und der naechste
  Prompt folgen ohne gegenseitiges Ueberschreiben. Ist das Fenster voll,
  folgt die Ansicht automatisch dem unteren Rand.
- 32 abgeschlossene Textzeilen plus die aktuelle Promptzeile im Ringpuffer.
  PgUp/PgDn und Mausrad zeigen aeltere Zeilen ohne Eingabeoverlay; der Cursor
  ist in der gescrollten Ansicht verborgen. Eine Eingabe kehrt zur aktuellen
  Zeile zurueck.
- Separat 32 zuletzt ausgefuehrte, nichtleere Befehle im Speicher.
  Pfeil oben/unten navigiert vor/zurueck; ein zuvor eingegebener Entwurf
  wird beim Zurueckkehren zur neuesten Position wiederhergestellt.
  Bestaetigungsantworten von FORMAT sind keine Befehle in der Historie.
- ESC loescht die aktuelle Eingabe, setzt den Cursor hinter den Prompt und
  schliesst nicht mehr das Fenster. Bei FORMAT-Bestaetigung bleibt ESC ein
  sicherer Abbruch ohne Schreibzugriff. EXIT oder [X] schliesst die Konsole.
- CLS loescht Bildschirm und Text-Scrollback und setzt den Prompt auf die
  erste Textzeile zurueck. Arbeitsverzeichnis, Befehlsverlauf und Daten auf
  C: bleiben erhalten. Die Titelleiste und Statuszeile bleiben sichtbar.
- FORMAT-Fortschritt erscheint an der Position der naechsten Ausgabezeile;
  der eigentliche Formatter und die Fehlerdiagnose sind unveraendert.

Beispiel nach CLS:

```text
C:\>echo OK
OK
C:\>
```

## Dateien und Testnachweise

- `src/native/textui/dos30.inc`: Textverlauf, Eingabe, Befehlshistorie,
  Cursorposition, ESC, CLS, Statusleiste und FORMAT-Fortschrittsdarstellung.
- `test_dos30.py`: bestehende Tests an die dynamische Promptposition
  angepasst; drei zusaetzliche Tests fuer Cursor/CLS/ESC, exakt 32 Befehle
  und exakt 32 abgeschlossene Textzeilen mit Scrollback.
- `dist/textui/`: neu gebautes GCC-ELF32-Modul und Binaerdatei.
- `docs/tests/stage30-fix28-*.log`: 20 DOS-Hosttests erfolgreich; 184 von 185
  Hosttests erfolgreich, ein NASM-Test uebersprungen. GCC und Clang/LLD
  i386-Textmodus-Builds erfolgreich (39576 und 43688 Bytes). Das 64-KiB
  Codelimit und das 352-KiB-Zustandslimit bleiben eingehalten.

NASM und QEMU fehlen lokal; kein neuer ISO-/Gasttest durchgefuehrt.

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```
