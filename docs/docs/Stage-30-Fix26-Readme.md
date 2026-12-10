# Stage 30 Fix 26 - FORMAT C: ATA-PIO diagnostics and timing

Basis: unveraendertes Benutzerarchiv Fix 25 (1). Alle DOS-Befehle, Editor,
Hilfe, Button-Geometrie und das Bootlayout bleiben erhalten. C: bleibt
exklusiv der primaere IDE-Slave (`if=ide,index=1`); keine MBR-Formatierung.

## Aenderungen

- Textmodus-ATA: Alternate-Status-Polling, regulaeres Statusregister erst bei
  erreichter Phase lesen; nach IDENTIFY-Datentransfer vier Statuslesevorgaenge.
- Begrenztes Abschlussbudget fuer WRITE/FLUSH: 16 Millionen statt einer
  Million Polls. Das ist keine garantierte Zeitdauer in Sekunden.
- ATA-Fehlerdiagnose mit Kommando, Status, Error, LBA, Phase und Ursache.
  Phase 0=Completion, 1=Data, 2=Select. Ursache 1=kein gueltiger Status,
  2=Device Fault, 3=ERR, 4=Polling-Timeout, 5=ungueltiger Zugriff.
- Formatdiagnose unterscheidet Bestaetigungspruefung, Preflight, reservierte
  Sektoren, FAT-Tabellen, Root, FSInfo, Bootsektoren und finalen Mount.
  WRITE, READ BACK und COMPARE werden separat gemeldet. Bei einem Fehler
  waehrend eines ATA-Zugriffs liefert ATA LBA den tatsaechlichen Sektor;
  bei finalem Mount ohne ATA-Fehler ist die angezeigte LBA 0 nicht zwingend
  der fehlerhafte FAT-Sektor. Fortschritt fuer verifizierte Metadaten.
- Kein automatisches Wiederholen destruktiver Schreibzugriffe; vorhandene
  Schutzpruefungen und Schreibsperre bleiben bestehen. Die grafische native
  ATA-Variante bleibt aus Platz- und Regressionsgruenden auf Fix 25.

## Gasttest

QEMU zuerst beenden; ausschliesslich ein neues, leeres Testabbild verwenden:

```sh
python -c "open('dbase-format-test26.img','xb').truncate(512*1024*1024)"
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Bisherige Festplattenoption ersetzen (nicht die Registry-/Font-Platte
formatieren): `-drive file=dbase-format-test26.img,format=raw,if=ide,index=1`.
Bootziel 1, F8, `format c:`, `YES`. Bei Fehler die gesamte Ausgabe inklusive
Phase/Operation/LBA und gegebenenfalls ATA CMD/STATUS/ERROR notieren.
Bei Erfolg `dir`, `echo Hallo > TEST.TXT`, `type TEST.TXT` pruefen.

## Nachweis und Grenzen

174 Hosttests erfolgreich, einer uebersprungen (175 insgesamt). Danach
17 gezielte Tests erneut erfolgreich, einschliesslich simulierter
FLUSH-Busy-Phase laenger als das alte Polling-Budget, ERR/ABRT-Diagnose,
Schreibfehler und Ruecklesevergleich. GCC 14.2: native und Text-UI gebaut;
Clang 17/LLD: Text-UI gebaut. Das grafische native Modul ueberschreitet
mit dem lokalen Clang 17 bereits in der unveraenderten Fix-25-Basis die
64-KiB-Grenze (identischer Linkerfehler); GCC-Build funktioniert.
QEMU, NASM und ISO-Erstellung nicht verifiziert. Die konkrete Ursache des
Benutzerfehlers ist ohne Gastdiagnose nicht sicher bestimmt. Fix 26 behebt
nachweislich das zu kurze Polling-Budget im simulierten Langzeit-FLUSH-Fall,
ist aber noch keine bestaetigte Gast-Laufzeitbehebung.
