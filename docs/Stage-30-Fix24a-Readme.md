# Stage 30 Fix 24a – Feinjustierung der Button-Schatten

Basis: Stage 30 Fix 24. Alle bisherigen Projektdateien bleiben erhalten.
Die bestätigte Schattengeometrie gilt für sämtliche Buttons in den
Message-Dialogen und dem cyanfarbenen Hilfefenster. MO-Parser, Hilfeinhalte,
Klicklogik und übrige Oberflächen bleiben unverändert.

## Darstellung

`src/native/textui/textui30.c`, gemeinsame Funktion `button()`:

- Rechts neben dem hellgrauen Button, auf derselben Zeile: CP437 `0xDC`
  (unterer Halbblock, ▄).
- Eine Zeile tiefer: CP437 `0xDF` (oberer Halbblock, ▀) von der zweiten
  Buttonspalte bis einschließlich der Spalte rechts neben dem Button.
- Kein Vollblock (`0xDB`) mehr im Button-Schatten. Die untere Kante ist
  durchgehend eine halbe Zeichenzelle hoch. Der Bereich unterhalb dieser
  Kante bleibt in der Grundfarbe des jeweiligen Dialogs.
- Beim Drücken: Button wie bisher um eine Spalte und eine Zeile versetzen,
  ohne Schatten. Bei Verlassen der ursprünglichen Trefferfläche wird der
  Klick verworfen; erst eine gültige Freigabe löst die Aktion aus.

Die Schattenattribute bleiben `0x80` für graue Dialoge und `0x30` für
cyanfarbene Hilfe. Fensterschatten und Mauszeiger sind von dieser Korrektur
nicht betroffen.

## Test und Build

- 165 Hosttests ausgeführt, 164 bestanden, 1 übersprungen (NASM fehlt).
- Neuer Zelltest prüft die exakte Halbblock-Geometrie der Yes/No- und
  Close/Back-Buttons, unveränderte Nachbarzellen, den Druckzustand und
  Wiederherstellung nach Abbruch. Bestehende Tests prüfen auch verschobene
  Dialoge und die unveränderte Release-/Cancel-Logik.
- Text-UI-Modul erfolgreich mit GCC (19634 Bytes) und Clang/LLD (22319
  Bytes) als ELF32 i386 gebaut, keine undefinierten Symbole. Der bisherige
  64-KiB-Ladebereich und die private ABI-Version 3 bleiben unverändert.
- NASM, QEMU und xorriso fehlen; vollständiger ISO- und Gasttest offen.

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```
