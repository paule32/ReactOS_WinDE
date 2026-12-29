# Stage 346 – Kopfzeilen und Kommentare mit FOR /F

Diese Batch-Schleife überspringt die ersten beiden Zeilen jeder Datei.
Sie liest anschließend das erste und dritte semikolongetrennte Feld.
Zeilen mit `#` als erstem Zeichen nach führenden Trennzeichen werden
ausgelassen.

```bat
FOR /F "skip=2 eol=# tokens=1,3 delims=;" %%A IN (DATEN.TXT) DO ECHO %%A %%B
```

- `skip=n` zählt die tatsächlichen Zeilen ab Dateianfang, einschließlich
  Leer- und Kommentarzeilen. Bei mehreren Eingabedateien beginnt die
  Zählung für jede Datei neu. Der Standardwert ist `0`.
- `eol=Zeichen` legt ein einzelnes Kommentarzeichen fest. Standard ist
  das Semikolon. Ein Kommentarzeichen innerhalb eines Feldes bleibt
  Bestandteil des Feldes.
- `skip=` erwartet eine nichtnegative Dezimalzahl im 32-Bit-Bereich.
  `eol=` erwartet genau ein Zeichen ohne Leerzeichen oder Tabulator.
  Ungültige Angaben ergeben `ERRORLEVEL=1`.

Übersprungene Zeilen zählen zum gemeinsamen Limit von 1024 Schritten.
Direkt am DOS-Prompt verwendest du `%A` und `%B`.
