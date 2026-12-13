# Stage 214 – gemeinsame Registry, native VGA-Glyphen und formatierter Druck

## Registry

Eine logische Registry, zwei redundante Dateien auf C: `C:\WIN32\HIVESA.R32`
(primär) und `C:\WIN32\HIVESB.R32` (Backup). Beide enthalten die vollständige
bisherige CM-Struktur (32 Schlüssel und 32 Werte, max. 64 Byte pro normalem Wert).
Drucker- und Display-Einstellungen befinden sich unter HKCU\SOFTWARE.
PrintPort ist REG_DWORD; bestehende Zeichenkettenwerte können gelesen werden.
Eine große FTP-Konfigurations-Registry-Region (max. 32767 Byte) befindet sich
in denselben Dateien; CM und FTP besitzen unabhängige Generationen/CRC32.
Keine atomare Transaktion über beide Regionen. Jede Region wird einzeln
zuerst in der älteren Kopie, danach in der anderen Kopie geschrieben. Der
Commit-Header wird zuletzt geschrieben; jeder Commit wird zurückgelesen.
Beim Lesen wird die jüngste gültige Kopie gewählt; eine veraltete Kopie
wird nach Möglichkeit repariert. Schreibfehler und defekte Datenträger können
nicht vollständig abgefangen werden. Bei nicht lesbarer Registry kein
absichtliches Überschreiben der betroffenen Region. Bei zwei ungültigen
CM-Kopien wird nach vorhandenen alten Hives gesucht, andernfalls Standardwerte.

Beim ersten Zugriff werden die bisherige `HIVES.R32`, `PRINT.R32`,
`DISPLAY.R32` und gegebenenfalls ältere `HIVEA.DAT`/`HIVEB.DAT` eingelesen.
Die alten Dateien werden nach erfolgreichem Commit beider neuen CM-Kopien
entfernt. FTP `C:\DBASE\SHARE.INI` wird beim ersten Laden durch den FTP-Dialog
oder FTPSRV übernommen und bei erfolgreicher redundanter Speicherung gelöscht.
Ein nicht erfolgreich migrierter Altbestand kann verbleiben. Laufzeitwerte
wie flüchtige NIC-Konfiguration werden nicht neu persistent gemacht.
Vor dem ersten Start das Diskimage bei beendetem QEMU sichern. Token und
FTP-Konfiguration sind nicht verschlüsselt. C: muss beschreibbar sein.

## Bildschirm

Die sieben Modi bleiben bestehen. Die 25-Zeilen-Modi verwenden die
vorhandenen 8x16-Glyphen. Für 43/50/60 Zeilen liest der Real-Mode-Bootloader die
nativen 8x8-ROM-Glyphen mit INT 10h/1130h (BH=3/4) vor dem Protected Mode.
Kein Downsampling oder Stretching eines 80x25-Textbildes. 132 Spalten werden
mit 8-dot VGA-Zellen programmiert. Bei fehlendem ROM-Font wird ein hoher
Modus nicht erzwungen. QEMU -vga std empfohlen. Ältere Ring-3-Programme mit
festen 80x25-Flächen werden wie bisher ohne Skalierung eingebettet. Eine
separate Zoom-/Skalierungsoption des Host-Fensters liegt außerhalb des Gastes.
Diese direkte VGA-Programmierung ist kein universeller VBE-Modusaufruf.

## Formatierter Text

UTF-8-Datei mit Endung `.RPT` (XML-Teilformat, kein HTML/RTF) im dBASE-Editor
speichern und Ctrl+P drücken oder in der Konsole `PRINT RICH C:\TEST.RPT`.
`PRINT AUTO` erkennt `.RPT` automatisch. WINSPOOL.DRV akzeptiert `RICH`
als Datentyp und legt Pnnnnnnn.RPT in C:\SPOOL an. Die lokale Warteschlange
und das RP1-Protokoll unterstützen den neuen Typ.

```xml
<print><b>Fett</b> <i>Kursiv</i> <u>Unterstrichen</u> <s>Durchgestrichen</s><br/>
H<sub>2</sub>O und x<sup>2</sup><br/>
<color value="#FF0000">Rot</color> <color value="black">Schwarz</color>
</print>
```

Tags sind verschachtelbar. `<br/>` erzeugt einen Zeilenwechsel, `<page/>`
einen Seitenwechsel. Normale Zeilenumbrüche bleiben erhalten. XML-Zeichen
als `&amp;`, `&lt;`, `&gt;` schreiben. Farben in RGB-Hex oder als bekannte
englische Farbnamen; Standard ist Schwarz. Keine externen Ressourcen,
DTD, HTML oder Skripte. Normale `.TXT`/`.PRG` bleiben unverändert, auch bei
spitzen Klammern im Text. RAW bleibt RAW. RICH ist keine visuelle WYSIWYG-
Bearbeitung im Gast, sondern formatierte Ausgabe am Host. Beispieldatei:
`docs/examples/TEST.RPT`.

Windows (bestehendes Print-Token in der Umgebung wie bisher setzen):

```powershell
py tools\printserver214.py --queue "office=Microsoft Print to PDF" --archive "./tmp/svr"
```

Der alte Einstiegspunkt `printserver209.py` funktioniert ebenfalls mit
aktualisierten Modulen. Der Server rendert Rich-Text mit Windows GDI/ctypes
(CreateFontW, SetTextColor, TextOutW, TA_BASELINE), 10pt Consolas, 7pt für
hoch-/tiefgestellt, um 3pt versetzte Grundlinie, automatischer Zeilen- und
Seitenumbruch. PDF mit bisherigem Zeitstempel-Dateinamen; danach optional
physische Ausgabe auf einem geeigneten Drucker. Keine neue Benutzerabfrage.
Der Windows-Druckertreiber entscheidet über tatsächliche Farbausgabe.
