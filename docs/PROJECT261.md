# ReactOS DE · Project Manager 261

## Eigene Projekte

Die Schaltflächen unten im Projektfenster beziehen sich auf die Projektdatei. Das Menü File bezieht sich beim Speichern auf das aktive MDI-Fenster. Bei einem aktiven Editor speichert Strg+S also den Quelltext.

| Aktion | Bedienung und Ergebnis |
| --- | --- |
| Neues Projekt | **New Project** oder **File → New → Project**. Ordner und freien Namen angeben, etwa `C:/WORK/FIRST`. Der Dialog ergänzt `.PRJ` und erstellt eine leere Projektliste. |
| Bestehendes Projekt | **Open Project**. Eine PRJ-Datei doppelt anklicken oder auswählen und mit **Load** bestätigen. **File → Open** unterstützt weiterhin Projektdateien und Einzeldateien. |
| Speichern | Projektfenster aktivieren und **Strg+S** oder **File → Save** verwenden. |
| Unter neuem Namen speichern | **Save As...** im Projektfenster oder bei aktivem Projekt **File → Save As ...**. Zum Beispiel `C:/SECOND.PRJ` angeben. Künftig gelten Änderungen der Liste für SECOND.PRJ. Bereits vorhandene Ziele sind geschützt. |
| Projektordner ändern | **Project path** eingeben und mit Enter bestätigen oder **Browse...** verwenden. Vor einem Projektwechsel die Änderung mit Strg+S sichern. |

Für neue Projekte dient der Ordner der PRJ-Datei als Ausgangspunkt für relative Pfade. **Save As...** übernimmt den bisherigen Projektordner und die Dateiverweise. Beide Listen können dieselbe Quelldatei verwenden. Änderungen am Quelltext sind dann in beiden Projekten sichtbar. Für eine unabhängige Quelldatei im Editor **File → Save As ...** verwenden.

Projektdateien auf C: verwenden FAT-Kurznamen mit bis zu acht Zeichen vor der Erweiterung. Die bisherigen Formate DBIDE01 und DBIDE02 bleiben lesbar. Beim Programmstart ist weiterhin DBIDE.PRJ das Standardprojekt. Vor dem Wechsel geänderte Dokumente speichern oder schließen. Bei unlesbaren Projektdateien bleibt das aktive Projekt erhalten.

## Formulare und Programme

Der Editor reserviert Text, Syntaxattribute, Zeilenindex und Rückgängig-Daten nach Bedarf. In QEMU mit 128 MiB RAM wurden eine 4-MiB-Form und ein Programm von gut 466 KiB am Ende bearbeitet und nach dem Speichern byteweise überprüft. Die nutzbare Größe hängt von Speicher, 32-Bit-Adressraum und freiem Platz auf C: ab. Ab Stand 262 verwendet DBASEW.EXE dynamischen Speicher. Siehe DBASEW262.md.

Beim Speichern prüft der Dateidienst die bisherige Fassung, schreibt unter einem freien temporären Namen im Zielordner und liest die Daten zur Prüfung zurück. Eine vorhandene DB241.TMP bleibt erhalten. Der Zielordner muss existieren und genug Platz für die neue Fassung bieten.

Falls DB241.TMP nach einem früheren Fehler zurückblieb, zunächst bei beendetem QEMU eine Sicherung des Images erstellen. Die Datei kann unvollständig sein. Zum Prüfen im Gast im betreffenden Verzeichnis eine Kopie unter einem freien Namen erstellen, beispielsweise mit `COPY DB241.TMP RESCUE.PRG` oder für ein Formular mit `COPY DB241.TMP RESCUE.WFM`. Über **File → Open** die Kopie ansehen und mit der letzten gültigen Fassung vergleichen. Mit **Add** lässt sie sich ins Projekt übernehmen.

**Delete** im Kontextmenü kann unerreichbare WFM- und PRG-Verweise nach Bestätigung aus der Liste entfernen. Es wird dabei keine Datei vom Laufwerk gelöscht. Wenn die Projektdatei selbst nicht beschreibbar ist, gilt die Änderung zunächst für die aktuelle Sitzung. In diesem Fall über **Save As...** an einem beschreibbaren Ort sichern.

## DOS Prompt

Die sieben Ring-3-Programme liegen unter `/WIN32/APPS`. Die Namen funktionieren mit und ohne .EXE. Beispiele für freie Zielnamen und eine vorhandene DEMO.PRG im aktuellen Ordner auf C:

```text
MD WORK
MKDIR BACKUP
COPY DEMO.PRG WORK
MOVE WORK/DEMO.PRG BACKUP/DEMO.PRG
COPY D:/WIN32/PROJECT/FORM1.WFM WORK/SAMPLE.WFM
```

MD und MKDIR legen jeweils ein Verzeichnis unter einem bestehenden Ordner an. COPY und MOVE verarbeiten jeweils eine Datei. Als Ziel sind Dateinamen oder vorhandene Verzeichnisse erlaubt. Vorhandene Zieldateien bleiben geschützt. Beim Verschieben in einen anderen Ordner wird die Quelle nach erfolgreicher Prüfung der Kopie gelöscht. DEL, DELETE und RM löschen jeweils eine einzelne Datei direkt. Platzhalter und rekursives Löschen sind nicht vorgesehen. Schreiben erfolgt auf C:, COPY kann auch von der CD auf D: lesen.

## Bauen und prüfen

Die Quellbasis ist ReactOS_DE_Stage254_Project260_Source.zip. Für eine frische Installation das Ressourcenarchiv ReactOS_DE_Stage243_Resources.zip und das neue Quellarchiv in denselben übergeordneten Ordner entpacken. Im Ordner reactos-de ausführen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Die Tests für den Editor, die Projektverwaltung und die Dateibefehle verwenden unter Linux GCC. Der Test der sieben PE-Dateien setzt einen Build voraus.

```sh
python -m unittest -v tests.test_stage261
```
