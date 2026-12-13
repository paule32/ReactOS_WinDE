# Stage 235 · dBASE-Netzwerkmenü

Basis ist ReactOS_DE_Stage234.zip. Die Änderungen an der grafischen
FTP-Verwaltung aus Stage 234 bleiben enthalten.

## Fehlerbild und Ursache

Im gemeldeten Log startet Stage 233 mit der Meldung
`SH55 ISO UNAVAILABLE - BUNDLE FALLBACK`. Der BIOS-Start war erfolgreich,
aber der Gast konnte die CD anschließend nicht als ISO9660 einbinden.
Die Shell kam aus dem Bootabbild. Dort fehlten die Einstellungsprogramme.
Die pauschale Meldung über ISO und Prozessplätze war deshalb irreführend.
Der Auslöser des fehlgeschlagenen Mounts auf dem Windows-Host ist offen.

## Änderungen

* dBASE versucht das ATAPI-Laufwerk erneut und prüft am zweiten IDE-Kanal
  auch die Slave-Position. Nach einem Start ohne ISO versucht die Shell
  beim Öffnen einer Anwendung erneut, die CD einzubinden.
* Im Menü **= → Network** starten DNS Settings, NIC A Settings, NIC B Settings,
  FTP Settings und Print Manager weiterhin als eigene Ring-3-Programme.
  Beide Adapter verwenden NICSET.EXE mit unterschiedlicher Auswahl.
* Das BIOS lädt das komprimierte SH54-Paket in das bestehende 128-KiB-Fenster.
  Es enthält zusätzlich DNSSET.EXE, NICSET.EXE, FTPSET.EXE, PRINTSET.EXE
  und WINSPOOL.DRV. Die temporäre Entpackung ist auf 256 KiB begrenzt.
  Die Prüfsummen und die SHA-256-Prüfung der Einstellungsprogramme bleiben aktiv.
* Für die DNS-Funktionen steht network.kmod in einem separaten Bereich hinter
  dem Bootcodec bereit. Der Loader prüft vor dem Laden, ob das BIOS mindestens
  636 KiB konventionellen Speicher meldet. Der Kernel vergleicht den SHA-256-Wert
  mit seinem Modulverzeichnis, bevor er das Modul aktiviert.
* Ein Startfehler nennt die betroffene Einstellungs-EXE und unterscheidet
  unter anderem Lesefehler, fehlende DLLs und belegte Prozessplätze.

Das Ersatzpaket dient der Konfiguration. Zum Starten des FTP-Dienstes
über FTPSRV.EXE und für die übrigen Programme unter /DBASE/NET wird weiterhin
das reguläre Medium benötigt. FTP Apply speichert zuerst und versucht
anschließend den Dienst zu starten. Ohne das Medium kann dieser zweite
Schritt fehlschlagen. Für dauerhafte Einstellungen muss C: beschreibbar sein.
Die Option --iso-only verzichtet absichtlich auf das Ersatzpaket.

## Build unter MSYS2

```bash
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
```

QEMU mit `-cdrom dist/reactos-de-stage30.iso -boot d` starten. Im Debuglog
muss `REACTOS DE STAGE 235` stehen. Beim normalen Start folgt
`SH55 ISO9660 MOUNT OK`. Beim Ersatzstart bestätigt
`NET92 NETWORK.KMOD ACTIVE` den DNS-Dienst. Wird eine CD später erfolgreich
eingebunden, erscheint `SH235 ISO9660 REMOUNT OK`.

## Regressionstest

```bash
python -m unittest -v test_stage235 test_iso55 test_stage226 test_stage232
```

Für den gezielten Test ohne CD das vom Build erzeugte Bootabbild als
Diskette starten. Die übrigen QEMU-Optionen können beibehalten werden.
Für Schreibtests empfiehlt sich eine Kopie des Datenlaufwerks.

```bash
-drive file=reactos-de-stage30.img,format=raw,if=floppy,readonly=on -boot a
```

In QEMU wurden alle fünf Menüpunkte mit und ohne PE-Kompression ohne CD
geöffnet. Bei der gepackten Variante wurden zusätzlich DNS-Änderung und
erneutes Öffnen, regulärer CD-Start und späteres Einlegen der CD getestet.
Die älteren NASM-Targets 28 und 29 überschreiten wie in Stage 234 ihr
Kernelbudget. Das betrifft den oben genannten Stage-30-Build nicht.
