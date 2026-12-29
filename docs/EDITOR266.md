# Project 266 – Makros aus verschachtelten Includes

Die PRG- und WFM-Editoren des Project Managers und der dBASE-Textumgebung lesen externe Makrodefinitionen aus aktiven #include-Anweisungen. Der GUI-Editor verwendet WIN32, der Texteditor DOS32. Grau markierte Zeilen liegen im inaktiven Zweig. Das Dokument bleibt unverändert.

## Bedienung

Die Vorschau aktualisiert sich beim Öffnen, bei Änderungen an den Direktiven sowie nach einem Verzeichniswechsel über Save As. Die gelesenen Direktiven werden pro Dokument zwischengespeichert. **Strg+R** im Quelltexteditor liest die externen Dateien erneut vom Datenträger, etwa nach Änderungen durch einen anderen Editor. Der ungespeicherte Haupttext bleibt dabei erhalten.

## Beispiel zum Ausprobieren

Den Inhalt von examples/env266 zusammen mit der Verzeichnisstruktur auf das FAT32-Laufwerk kopieren. MAIN.PRG im Project Manager unter Programs hinzufügen und F5 drücken. In der Textumgebung dieselbe Datei über Ctrl+O öffnen.

| Datei | Wirkung |
| --- | --- |
| MAIN.PRG | Setzt PROJECT und lädt INC/CONFIG.INC. |
| INC/CONFIG.INC | Prüft PROJECT und bindet über das Makro SETTINGS die Datei SUB/FLAGS.INC ein. |
| INC/SUB/FLAGS.INC | Definiert GUI_MODE nur mit WIN32 und lädt ../SHARED.INC. |
| INC/SHARED.INC | Definiert LEVEL und READY und entfernt PROJECT. |

In der GUI ist die Zeile mit „dBASE Text“ grau, im Texteditor die Zeile mit „ReactOS DE GUI“. Beide zeigen „Nested includes loaded“ als aktiv. F2 führt das Beispiel aus. Zum Test der Aktualisierung LEVEL in SHARED.INC auf 2 setzen, speichern und im Haupteditor Strg+R drücken. Jetzt wird „Missing configuration“ aktiv.

## Regeln und Grenzen

- Ein relativer Pfad beginnt im Verzeichnis der Datei mit der jeweiligen #include-Anweisung. Absolute Pfade und die bestehenden 8.3-Regeln für FAT gelten wie im Interpreter.
- #define und #undef gelten in Quellreihenfolge. Alle geladenen Dateien eines Durchlaufs teilen die Makros. Jede Datei besitzt einen eigenen Stapel für Bedingungen. Inaktive Includes und auskommentierte Direktiven werden übersprungen.
- Die Vorschau verwendet die Makroexpansion und die Auswertung von #if-Ausdrücken des Präprozessors. Sie führt keine Programme aus. Für den Vergleich mit __DATE__ und __TIME__ hat die Vorschau keine Laufzeituhr.
- Eine Datei darf mehrfach eingebunden werden. Rückverweise auf die gerade ausgewertete Dateikette werden übersprungen. Die Vorschau verarbeitet bis zu 32 Dateiebenen einschließlich Hauptdatei, 128 verschiedene Dateien und 256 benutzerdefinierte Makros. Pro Durchlauf werden maximal 4096 Include-Aufrufe ausgewertet.
- Fehlende oder nicht lesbare Dateien liefern der Vorschau keine Makros. Die Fehlerdiagnose beim Ausführen bleibt Aufgabe des Interpreters. Nach einer Korrektur Strg+R drücken.

## Build und Test

Basis ist Project 265. Bei einer frischen Installation wie bisher das Ressourcenarchiv aus Stage 243 in denselben übergeordneten Ordner entpacken. Im Ordner reactos-de neu bauen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Integrationstests für beide Editoren unter Linux mit GCC und Clang ausführen.

```sh
python -m unittest -v tests.test_stage266 tests.test_stage265 tests.test_stage264 tests.test_stage218
```
