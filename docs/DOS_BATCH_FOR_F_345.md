# Stage 345 – Textdateien mit FOR /F lesen

Für eine einfache semikolongetrennte Datei `DATEN.TXT` liest diese
Batch-Schleife das erste und das dritte Feld jeder Zeile.

```bat
FOR /F "tokens=1,3 delims=;" %%A IN (DATEN.TXT) DO ECHO %%A %%B
```

Die Ergebnisse stehen ab der angegebenen Schleifenvariable in
aufeinanderfolgenden Variablen. Im Beispiel enthält `%%A` das erste
Feld und `%%B` das dritte. Direkt am DOS-Prompt werden `%A` und `%B`
mit jeweils einem Prozentzeichen geschrieben.

| Schreibweise | Wirkung |
| --- | --- |
| `tokens=2` | Liest das zweite Feld. Ohne `tokens=` gilt das erste Feld. |
| `tokens=1,3-4` | Liest das erste, dritte und vierte Feld. |
| `tokens=1,*` | Liest das erste Feld und den restlichen Zeilentext in die nächste Variable. |
| `tokens=*` | Liest den Zeilentext ab dem ersten Zeichen, das kein Trennzeichen ist. |
| `delims=,;` | Verwendet jedes angegebene Zeichen als Trennzeichen. Standard sind Leerzeichen und Tabulator. |
| `delims=` | Liest die vollständige Textzeile als ein Feld, einschließlich führender und nachgestellter Leerzeichen. |

Aufeinanderfolgende Trennzeichen werden wie bei DOS als eine
Feldgrenze behandelt. `FOR /F` liest damit einfache getrennte Textdateien.
Optional kann `USEBACKQ` bei Dateinamen in Anführungszeichen angegeben
werden. `IN (...)` kann mehrere Dateinamen enthalten. Der Interpreter
liest sie nacheinander. Befehlsausgaben und wörtliche Strings sind in
dieser Datei-Variante kein Eingabemedium.

Leere Zeilen und Kommentarzeilen mit `;` am ersten Zeichen nach
führenden Trennzeichen werden übersprungen. Ebenso werden Zeilen
übersprungen, wenn das erste angeforderte Feld fehlt. Fehlende weitere
Felder ergeben leere Variablenwerte. CRLF, LF und eine letzte Zeile ohne
Zeilenumbruch werden verarbeitet.

Die Textdatei wird in kleinen Blöcken eingelesen. Pro Zeile sind 511 Bytes
möglich. Wie bei anderen Batch-Schleifen zählen verarbeitete Zeilen zum
gemeinsamen Limit von 1024 Schritten. Fehlende und unlesbare Dateien
werden im DOS-Prompt gemeldet.
