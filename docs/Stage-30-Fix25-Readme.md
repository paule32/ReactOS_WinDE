# Stage 30 Fix 25 - dBASE DOS-Konsole und FAT32-Formatierung

Basis: Fix 24a. Die bestehenden Editor-, MO-Hilfe- und Button-Funktionen bleiben erhalten.

## Bedienung

F8 oder File > DOS Prompt öffnet eine schwarze VGA-Konsole im Arbeitsbereich.
Esc oder [X] schließt die Konsole, F1 öffnet die Hilfe, Pfeiltasten/Pos1/Ende/Entf
bearbeiten die Eingabe, Pfeil oben holt den letzten Befehl, Bild hoch/runter und
Mausrad scrollen den 128-Zeilen-Puffer. CP1252-Umlaute werden als CP437 angezeigt.

![Hostrenderer vor der Formatbestaetigung](images/stage30-fix25-dos.svg)

## Achtung: Datenverlust bei FORMAT

C: bezeichnet ausschließlich die primäre IDE-Slave-Festplatte (`if=ide,index=1`).
**Nicht das bisherige `reactos-de-hdd.img` formatieren, wenn die Daten, Fonts oder
Registry-Dateien erhalten bleiben sollen.** QEMU vollständig beenden. Ein neues
Testabbild lässt sich ohne Überschreiben einer vorhandenen Datei erzeugen:

```bash
python -c "open('dbase-format-test.img','xb').truncate(512*1024*1024)"
```

Im QEMU-Startkommando den bisherigen Festplattenparameter ersetzen:

```bash
-drive file=dbase-format-test.img,format=raw,if=ide,index=1
```

Bootmedium (ISO) wie bisher belassen. Bootziel 1 wählen, F8 drücken, `FORMAT C:`
eingeben. Die Konsole zeigt Ziel, Kapazität, Datenverlustwarnung und verlangt
`YES` oder `JA` gefolgt von Enter. Andere Antworten, leere Eingabe oder Esc
brechen ab, ohne Sektoren zu schreiben. Kapazität und Sektor 0 werden vor dem
ersten Schreibzugriff erneut geprüft. QEMU während des Formats nicht beenden.

`FORMAT complete. FAT32 verified, C: ready.` signalisiert den erfolgreichen
Rücklese- und Mount-Test. Bei Fehler nicht weiter auf das Abbild schreiben.

Der Quick-Formatter unterstützt 64 MiB bis 8 GiB, 512-Byte-Sektoren, einen
unpartitionierten Datenträger (Superfloppy), zwei FATs, 32 reservierte Sektoren,
Root-Cluster 2, Bootsektor/Backup 0/6 und FSInfo 1/7. Kleine Volumes nutzen
1 Sektor/Cluster, ab 540000 Sektoren 8. Nur ein vollständig leerer Sektor 0 oder
ein bereits gekennzeichnetes REDE-Superfloppy-Image wird akzeptiert. Eine leere
Bootsektor-Signatur allein garantiert nicht, dass die restliche Platte leer ist.
Unbekannte Datenträger und MBR/GPT-Images werden nicht automatisch umpartitioniert.
Der Formatvorgang löscht die Zuordnungstabellen und das Root-Verzeichnis,
aber überschreibt nicht alle alten Nutzdaten. Kein sicheres Datenlöschen.

Die primäre BPB wird vor Beginn ungültig gemacht und zuletzt veröffentlicht.
Jeder geschriebene Sektor wird rückgelesen; der vorhandene ATA-PIO-Treiber
führt einen Cache-Flush durch. Der abschließende FAT-Mount prüft die Spiegel.
Bei einem I/O-Fehler kann ein teilweise formatiertes Abbild zurückbleiben.
FORMAT läuft synchron; eine Busy-Meldung wird vor den PIO-Zugriffen gezeichnet.

## Befehle

| Befehl | Beispiel / Funktion |
|---|---|
| FORMAT | `FORMAT C:` - Quick-Format nach Bestätigung |
| DIR | `DIR`, `DIR C:\TEST` - Verzeichniseinträge und Attribute |
| MKDIR | `MKDIR C:\TEST` - Verzeichnis erzeugen |
| RMDIR | `RMDIR C:\TEST` - leeres Verzeichnis löschen |
| DEL | `DEL C:\TEST\A.TXT` - einzelne Datei löschen (nicht read-only) |
| ATTRIB | `ATTRIB +R A.TXT`, `ATTRIB -R A.TXT`, `ATTRIB A.TXT` - R/H/S/A setzen, löschen, anzeigen |
| ECHO | `ECHO Grüße` - Text ausgeben |
| ECHO mit Umleitung | `ECHO Grüße > A.TXT` - neue Datei mit CRLF erzeugen, kein Überschreiben |
| TYPE | `TYPE A.TXT` - bis 64 KiB CP1252-Text ausgeben |
| CLS / HELP / EXIT | Bildschirm leeren, Befehlsübersicht, zurück zur dBASE-UI |

Befehle sind case-insensitive. Pfade sind root-relativ oder C:-absolut; nur
8.3-Namen, keine Platzhalter, kein `..`, keine anderen Laufwerke oder DOS-Geräte.
Die Konsole ist kein vollständiger DOS-Emulator. Keine langen Dateinamen,
Umleitung mit Überschreiben, rekursives Löschen, CD oder Batch-Dateien.

## Integration

`src/native/textui/dos30.inc` implementiert Konsole, Parser und Befehle,
`format30.h` den Formatierer. Text-UI-Modul ABI 4; der vorhandene FAT32- und
ATA-Treiber sowie Freestanding-Runtime werden separat in das Textmodul gelinkt.
In Bootziel 1 wird die native Registry-Mount-/Autosave-Initialisierung nach
BSS-Löschung übersprungen; dadurch besitzt die Konsole exklusiven Zugriff auf C:.
Die anderen Startziele behalten die bisherige Registry-Initialisierung.
`tools/import_file.py` und `tools/repair_fat.py` akzeptieren auch 1 Sektor/Cluster.
Das 192-KiB-Kernel-Layout und der 352-KiB-Text-UI-Zustandsbereich bleiben gleich.

## Build

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
```

## Nachweis und Grenzen

Zehn neue Hosttests mit tatsächlichem Text-UI-C-Code und sektorbasierten
Raw-Abbildern prüfen Formatbestätigung, Abbruch, falsches Laufwerk, FAT-Spiegel,
Bootbackup, FSInfo, Root, Dateiimport, Dateibefehle, 64-MiB- und 512-MiB-Volumes,
I/O-Abbruch und Rücklesefehler. Die unabhängige Python-FAT-Prüfung validiert die
formatierte Struktur. Kein Test benutzt ein Benutzerabbild. GCC und Clang/LLD
linken die neuen Module als ELF32. NASM/QEMU/xorriso fehlen in der Testumgebung;
kein bestätigter QEMU-Gastformatvorgang. Ein Stromausfall während FAT-Updates
kann weiterhin beschädigte Metadaten hinterlassen.
