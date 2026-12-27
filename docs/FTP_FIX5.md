# Stage 321 Fix 5 – FTP-Uploads und Desktop-Eingabe

Basis ist das vollständige Quellcodearchiv von Stage 321 Fix 4.

Bei STOR werden die temporäre Datei, die Datenblöcke bis 32 KiB und die
abschließende Umbenennung als Aufträge an den Supervisor übergeben. Er kopiert
die Daten aus dem FTP-Prozess und arbeitet jeweils einen FAT32-Auftrag auf
einem separaten Kernelstack ab. Nach begrenzten ATA-Arbeitsschritten und bei
längeren Gerätewartezeiten kehrt die Kontrolle in die normale Kernel-Idle-Schleife
zurück. Dort laufen Eingabe, Fensterbewegung und Bildausgabe regulär weiter.
Der FTP-Hintergrunddienst wird auch während einer Fensterbewegung aufgerufen.
Der FTP-Dienst sendet 226 erst nach erfolgreichem Abschluss der Umbenennung.

Der Worker bleibt kooperativ. Zugriffe auf dasselbe ATA-Laufwerk können auf
den laufenden Auftrag warten. Abbruch und Aufräumen können weiterhin synchron
sein. Auf einem gemischten Build mit einem älteren Native-Modul ohne die
neue ATA-Abstimmung führt der Worker seine Aufträge synchron aus. Erstelle
deshalb Kernel, Native-Modul und FTP-Anwendung aus demselben Quellbaum.

## Build in MSYS2/MINGW32

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Bisherige Build-Optionen können wie gewohnt ergänzt werden. FTPSRV STATUS
identifiziert den Dienst als `FTP Stage 321 Fix 5`.

## Prüfung

40 Host-Tests bestanden. Zwei vorhandene Clang-Tests wurden übersprungen.
Der neue Test kompiliert und linkt den IA-32-Stackwechsel. Die Ausführung mit
simuliertem ATA-Gerät erfolgte über das AMD64-Testgegenstück. Geprüft wurden
unter anderem wiederholtes Fortsetzen bei wartendem Flush, kopierte
Upload-Daten, konkurrierende ATA-Zugriffe, Abbruch und Veröffentlichung.
Das Native-Modul wurde mit gepacktem PE gebaut. Der IA-32-Supervisor wurde
mit Testkatalogen für die PE- und Treibermodule kompiliert und gelinkt.
Ein vollständiger ISO-Build und ein QEMU-Laufzeitvergleich stehen aus.
