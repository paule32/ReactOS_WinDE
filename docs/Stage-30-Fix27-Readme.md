# Stage 30 Fix 27 - DOS DIR, Dateimetadaten und aktuelles Verzeichnis

Verbindliche Basis: `reactos-de-stage30-fix26.zip`. Der Benutzer hat die
FORMAT-C:-Gastfunktion in Fix 26 als funktionsfaehig bestaetigt. ATA-Treiber,
Formatierungsalgorithmus, Bootlayout, Editor und Hilfe bleiben unveraendert.
Ein bereits formatiertes REDE-FAT32-Abbild kann weiterverwendet werden;
kein erneutes FORMAT erforderlich. C: bleibt der primaere IDE-Slave.

## DIR

Beispiel aus dem Hosttest mit einem 512-MiB-Abbild, einer 1234-Byte-Datei
und einem Unterverzeichnis (Datum kontrolliert injiziert):

```text
C:\>dir
2026-12-01  A    TEST.TXT     1.234 Bytes
2026-12-01  A    TEST         <DIR>
Directory used: 1.234 Bytes
Disk free:      535.789.568 Bytes
```

- FAT32-Aenderungsdatum (DIR-Eintragsbytes 24/25) im Format YYYY-MM-DD.
  Fehlendes oder ungueltiges Datum wird als `----------` ausgegeben.
- ECHO-Dateien und MKDIR-Verzeichnisse erhalten bei Erstellung das Datum
  der Gast-CMOS-Uhr. Die Datumsauslese ist begrenzt und doppelt abgetastet;
  Uhrzeit wird hier nicht gespeichert. Neue DOS-Verzeichnisse erhalten
  zusaetzlich zum Directory-Bit das Archive-Bit. Bestehende Attribute
  werden unveraendert ausgelesen. Der Hostimport uebernimmt das
  Aenderungsdatum und die Aenderungszeit der Quelldatei.
- Feste Attributspalten A (Archive), R (Read-only), H (Hidden), S (System);
  nicht gesetzte Bits sind Leerzeichen. ATTRIB selbst behält seine bisherige
  Bindestrichdarstellung. Dateinamen bleiben im FAT-8.3-Kurzformat.
- Dateilaenge in Bytes mit Punkten als Tausendertrennzeichen. Verzeichnisse
  werden als `<DIR>` dargestellt; geloeschte Eintraege, Volume-Label,
  LFN-Metadateneintraege sowie . und .. sind nicht Teil der Liste.
- Directory used ist die Summe der logischen Dateigroessen unmittelbar
  im gelisteten Verzeichnis, ohne rekursive Unterverzeichnisse und ohne
  Cluster-Rundung. Disk free ist die tatsaechlich freie Datenclusterzahl
  mal Clusterlaenge. FSInfo-Werte werden nicht als verlaesslich angenommen.
  Beide Summen sind 64-Bit-Werte. DIR ist ein reiner Lesezugriff.
- Die neue sequenzielle Verzeichnisiteration liest jeden Verzeichnissektor
  einmal, erkennt zyklische Ketten und summiert auch mehr als 2048 Eintraege.
  Die vorhandene Konsole behaelt weiterhin nur 128 Zeilen Scrollback;
  bei langen Listen wird darauf hingewiesen. FAT-Lesefehler ergeben
  keine erfundenen freien Bytewerte, Verzeichnisfehler keine Teilsumme.

## Aktuelles Verzeichnis

`CD TEST`, `CD ..` / `CD..`, `CD \` / `CD\`, `CD C:\TEST` und `CD`
(Anzeige des aktuellen Pfads) werden unterstuetzt. DIR ohne Argument
verwendet den aktuellen Pfad; DIR mit Pfad wechselt ihn nicht. Auch ECHO,
TYPE, MKDIR, RMDIR, DEL und ATTRIB loesen relative Pfade gegen dieses
Verzeichnis auf. Der Prompt zeigt den aktuellen Pfad; ein sehr langer
Pfad wird in der Eingabezeile von links gekuerzt. Nach erfolgreichem FORMAT
wird das aktuelle Verzeichnis auf C:\ zurueckgesetzt. Das aktuelle
Verzeichnis und seine Eltern duerfen nicht per RMDIR geloescht werden.

## Build und Test

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

181 Hosttests bestanden, einer wegen fehlendem NASM uebersprungen (182
insgesamt). Sieben neue DIR-Tests decken Datum, Attribute, Byteformat,
aktuelle und relative Verzeichnisse, freie Cluster, unbekannte Daten,
veraltete FSInfo, mehr als 4 GiB freien Platz, mehr als 2048 Eintraege,
Zyklen und Lesefehler ab. GCC-i386-Build des nativen Moduls und des
Textmodusmoduls sowie Clang/LLD-i386-Build des Textmodusmoduls erfolgreich.
Das grafische native Modul wurde mit GCC neu gebaut und ist byteidentisch
zur Fix-26-Basis. QEMU, NASM und ISO-Erstellung stehen lokal nicht zur
Verfuegung; neuer Gasttest einschliesslich echter CMOS-Auslese bleibt offen.
