# Stage 30 Fix 21 – FAT32-Spiegelprüfung und Offline-Reparatur

Basis: Stage 30 Fix 20. Keine Datei des bisherigen Archivs entfernt.

## Gemeldeter Fehler

`tools/import_file.py` bricht mit `ValueError: FAT mirrors differ` ab.
Die beiden FAT32-Kopien sind nicht bytegleich. Die Prüfung findet vor
jeglichem Import-Schreibzugriff statt; die Schriftdatei ist nicht die Ursache.
Die tatsächliche Ursache am Benutzerabbild ist unbekannt, da das Abbild
nicht vorliegt. Eine mögliche Ursache ist ein Schreibabbruch zwischen den
beiden FAT-Aktualisierungen.

## Sicheres Vorgehen (QEMU vollständig beenden)

```sh
python tools/repair_fat.py reactos-de-hdd.img
```

Dieser Aufruf liest nur. Er prüft das REDE-Bootformat, die Geometrie,
beide FAT-Tabellen, reservierte Einträge, gültige Clusterlinks, alle
von Root und Unterverzeichnissen erreichbaren Ketten, Schleifen,
Crosslinks und Dateigrößen. Er zeigt die ersten 12 unterschiedlichen
Einträge sowie die Anzahl abweichender FAT-Sektoren und Einträge an.

```sh
python tools/repair_fat.py reactos-de-hdd.img --output reactos-de-hdd-repaired.img
```

Die Reparatur erzeugt ausschließlich eine **neue** Datei. Das Original
wird nur lesend geöffnet und bleibt vollständig erhalten. Die Zieldatei
muss noch nicht existieren; ausreichend freier Speicher für eine komplette
Abbildkopie ist erforderlich. Das Werkzeug kopiert das Abbild und schreibt
in der Kopie beide FATs aus der ausgewählten Quelle. Es synchronisiert
und liest die resultierenden Tabellen erneut ein. Die Daten außerhalb
der FAT-Kopien werden nicht absichtlich verändert.

Automatische Auswahl:

- Genau eine FAT besteht die Strukturprüfung: diese FAT wird verwendet.
- Beide FATs bestehen die Prüfung und haben identische erreichbare
  Dateiketten: nur bei äquivalenten Links oder eindeutig zusätzlicher
  Allocation in einer FAT wird automatisch ausgewählt. Nicht referenzierte
  Allocation wird dabei nicht freigegeben.
- Bei zwei plausiblen, aber unterschiedlichen erreichbaren Dateiketten
  oder anderen widersprüchlichen Allokationen wird die automatische
  Reparatur verweigert. `--source-fat 1` bzw. `--source-fat 2` ist eine
  ausdrückliche Auswahl einer strukturell gültigen Kopie, keine Garantie
  der inhaltlichen Richtigkeit; erst nach Untersuchung verwenden.
- Besteht keine Kopie die Prüfung, wird keine neue Datei erzeugt.

Die Prüfung ist keine allgemeine FAT32-Dateisystemreparatur und keine
Datenrettung. Sie prüft insbesondere keine Dateiinhalte, repariert keine
kaputten Directory Entries, rekonstruiert keine verlorenen Ketten und
bereinigt keine verwaisten Cluster. Sie ist auf REDE-Superfloppys mit
512-Byte-Sektoren, 4-KiB-Clustern, zwei gespiegelten FATs und Root-Cluster 2
begrenzt. Auch ein strukturell gültiger Zustand kann unvollständige
Dateiinhalte enthalten. QEMU und andere Programme dürfen das Abbild
während Prüfung, Kopie und Import nicht geöffnet haben.

Nach erfolgreicher Reparatur:

```sh
python tools/import_file.py reactos-de-hdd-repaired.img /c/Windows/Fonts/arialbd.ttf --name ARIALBD.TTF
```

Mit dem reparierten Abbild als IDE-Primary-Slave starten, z. B. bestehende
`-drive file=reactos-de-hdd.img,format=raw,if=ide,index=1`-Option ersetzen durch
`-drive file=reactos-de-hdd-repaired.img,format=raw,if=ide,index=1`.
Erst wenn die vorhandenen Dateien und Registry geprüft wurden, die
reparierte Kopie als neues Arbeitsabbild verwenden. Original aufbewahren.

## Nativer FAT32-Treiber

- `fat_mount` vergleicht beide FAT-Kopien vollständig vor dem Mount.
  Ein Unterschied oder FAT-Lesefehler liefert `FAT_MOUNT_MIRROR` (-2).
  Damit wird keine Hive-Datei erzeugt oder überschrieben, solange keine
  sichere FAT-Grundlage vorliegt.
- `setnext` liest und vergleicht den zu aktualisierenden Sektor beider
  FATs vor dem Schreiben. Auf Fehler bei Lesen, Vergleichen oder Schreiben
  wird der Schreib-Callback der Volume-Struktur gesperrt. Es gibt keine
  ungesicherten Reparaturversuche und keine weitere Allocation auf einer
  möglicherweise auseinanderlaufenden Tabelle. Neu mounten erst nach
  Offline-Prüfung.
- Die Registry liefert bei einer im Betrieb gesperrten FAT `-9`.
  Die bestehende Backoff-/Logik aus Fix 18 bleibt aktiv.
- Die FAT-Metadatenaktualisierung ist weiterhin nicht atomar gegenüber
  Stromausfall oder hartem QEMU-Abbruch. Ein zweiter FAT-Schreibfehler
  kann weiterhin einen Unterschied hinterlassen; die Sperre verhindert
  Folge-Schreibzugriffe, nicht den ursprünglichen Fehler.
- Die zusätzlichen vollständigen FAT-Lesezugriffe können den Start etwas
  verlangsamen. Die Dauer im Gast wurde nicht gemessen.

Debugmeldungen:

```
NATIVE FAT32 MIRROR ERROR - OFFLINE CHECK REQUIRED
NATIVE REGISTRY SAVE ERROR: FAT WRITES LOCKED - REBOOT AFTER OFFLINE CHECK
```

`import_file.py` behält seine strikte Spiegelprüfung und verweist jetzt
auf das Offline-Werkzeug. Es gibt keine Option zum Umgehen der Prüfung.

## Build / Tests

```sh
python -m unittest -v test_fat_mirror21
python -m unittest discover -v
python build.py --stage 30 --native
python build_iso.py --stage 30
```

140 von 141 Hosttests bestanden; ein NASM-Test übersprungen.

16 neue Tests: read-only Diagnose, Wiederherstellung aus FAT1 und FAT2,
Erhaltung alter Datei- und Abbildbytes, erfolgreicher anschließender Import,
verwaiste Allocation, mehrdeutige Ketten, Crosslinks und Unterverzeichnisse,
Überschreibschutz, Mount-Fehler, Vergleich vor dem Schreiben, Fehler bei
beiden FAT-Schreibphasen, gesperrte Hive-/Registry-Aktualisierung und
normale Allocation.

GCC und Clang/LLD erzeugen weiterhin ELF32-i386; Clang-Codegröße 65056 Bytes
bei unverändertem 65536-Byte-Ladebudget (480 Bytes nominelle Reserve).
NASM, QEMU und xorriso fehlen in der Host-Testumgebung. Die tatsächliche
Reparatur des Benutzerabbilds und der Gaststart sind nicht bestätigt.
