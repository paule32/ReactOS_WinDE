# Project 300 - Globaler asynchroner Transfer-Scheduler

Basis: Project 299 (P299-PE-Kompression, HDF bis 256 MiB, Boot-Layout 448 KiB).

## Bedienung

- NC32 (WIN32 und DOS32): F5 Copy, F6 Move, F8 Delete nach Bestätigung in die globale Warteschlange eintragen. F4 Rename bleibt unmittelbar. F9 öffnet/schließt die Warteschlange, Pfeiltasten bzw. Home/End wählen einen Slot. P pausiert, R setzt fort, C bricht den gewählten Auftrag ab. ESC schließt die Warteschlangenansicht, nicht den Auftrag. F10 beendet NC32 außerhalb der Warteschlangenansicht. Ein Auftrag läuft beim Schließen von NC32 weiter.
- Explorer: F5/F6 übertragen wie bisher zum Ziel; nach Bestätigung wird der Auftrag eingereiht. F9 zeigt den gewählten Auftrag in der Statuszeile, Up/Down wählt den Slot, P/R/C steuert ihn, ESC schließt die Ansicht. Explorer unterstützt weiterhin C: und D: als Quellen, C: als beschreibbares Ziel; USB ist in NC32 verfügbar.
- Amiga: COPY/MOVE über Shell bzw. Workbench werden eingereiht; `TRANSFERS` listet IDs und Status, `PAUSE 1`, `RESUME 1`, `CANCEL 1` steuern den angegebenen Auftrag. Der virtuelle Pfad C:/AMIGA/ADF und das HDF-Limit 256 MiB bleiben unverändert. IMPORT, EXPORT, DELETE sowie FORMAT bleiben synchron.

## Architektur und ABI

Ein einziger Supervisor besitzt bis zu 16 Auftragsdatensätze. IDs sind monoton steigend (kein Wrap). Bei voller Belegung durch laufende, pausierte oder wartende Aufträge wird Submit abgewiesen. Beendete Einträge bleiben bis zur Wiederverwendung des Slots erhalten; der älteste beendete Eintrag wird zuerst ersetzt. Die Abarbeitung erfolgt nach Auftrags-ID, wartende pausierte Aufträge werden übersprungen; eine Pause des aktiven Auftrags hält den seriellen Worker an. Es gibt keinen parallelen schreibenden Job. Die Warteschlange wird erst beim ersten Auftrag dynamisch angelegt, hält keine Zeiger auf User-Adressräume und lebt bis zum Supervisor-Ende. Die Warteschlange ist nicht persistent nach einem Neustart.

`R54_TRANSFER300` (bestehendes `RedeFsCall`) verwendet einen 848 Byte großen `rede_transfer300`-Datensatz, ABI 1, und die Kommandos SUBMIT, LIST, QUERY, PAUSE, RESUME, CANCEL. Der Supervisor prüft den User-Puffer und kopiert sämtliche Parameter. Dateisystem-Adapter verwenden ausschließlich native Puffer, die niemals aus einem User-Zeiger konstruiert werden. Lokal sichtbare Aufträge sind global, RDP-HOME-Dateisystembenutzer erhalten keinen Zugriff auf die Queue-ABI. RDP darf nicht als getestet betrachtet werden.

States: EMPTY, QUEUED, RUNNING, PAUSED, CLEANING, DONE, ERROR, CANCELLED. Die Queue erfasst 64-Bit-übertragene Bytes (zwei 32-Bit-Wörter), Dateien/Verzeichnisse, durchschnittliche KiB/s, aktuellen FAT-Dateipfad und Offset/Größe. Amiga liefert Byte-/Gesamtzähler und Rate aus seinem privaten Worker-Protokoll. Die Rate basiert auf der RTC und enthält Pausenzeiten; keine ETA.

FAT32 verwendet den bereits getesteten `fat_transfer298.h`-Worker mit 32 KiB Daten- und 32 KiB Prüfpuffer, serieller rekursiver Verarbeitung bis 24 Ebenen, temporärem Ziel, Verifikation und Veröffentlichung ohne Überschreiben. ISO9660 ist nur Quelle. Der C:-Mount-Epoch und USB-Mediengeneration werden geprüft. Die Amiga-Kopie verwendet einen separat gehaltenen, kataloggeprüften FILEOP.EXE-Prozess mit APP70_START/STEP/STOP; der Zustand bleibt in dessen VM, nicht im Fenster. Die temporär angelegten Image-Blöcke werden erst bei erfolgreicher Veröffentlichung in das Zielverzeichnis übernommen. Verfügbare Amiga-Dateien bleiben in ADF/HDF.

Die Tick-Funktionen laufen im bestehenden Supervisor-/GUI-/Workbench-Idle-Kontext, nie im Hardware-ISR. Pro Tick wird ein Arbeitsschritt ausgeführt. Diese Konstruktion ist anwendungsasynchron und kooperativ, nicht präemptiv: Ein einzelner Datenträgerzugriff, Verzeichnis-Metadatenoperationen oder Amiga-Commit kann blockieren. Kein neuer DMA-Treiber, kein Kernelthread und keine parallele Schreib-I/O.

## Integrität und Grenzen

- Keine automatisch überschriebenen Ziele. MOVE löscht die Quelle erst nach erfolgreich veröffentlichter, verifizierter Kopie. Cancel vor Veröffentlichung räumt das temporäre Ziel auf, soweit das Medium noch verfügbar ist. Bei Abziehen oder I/O-Fehler kann ein temporäres Ziel verbleiben; bei Abbruch nach Veröffentlichung kann ein teilweise entfernter Quellbaum verbleiben, das Ziel bleibt erhalten. DELETE ist nicht transaktional und nicht rückgängig zu machen. Amiga-interne Commit/Löschphase kann nicht mitten im Schritt abgebrochen werden.
- Aktive FAT-Quell-, Ziel- und temporäre Pfade und ihre Vorfahren/Nachfahren sind gegen kollidierende Schreiboperationen über die Shell-/USB-/DOS-Dateiservices geschützt. Amiga-Worker schützt während des aktiven Auftrags den Image-Trägerpfad vor konkurrierenden Shell-Schreibzugriffen; der Worker selbst darf schreiben. Keine universelle Dateisperre für alle direkten Legacy- oder Raw-Storage-Zugriffspfade. Nicht gleichzeitig externe Schreibzugriffe am gemounteten Image durchführen.
- FORMAT, explizite C:-Neuprüfung und reguläres Power-Off werden bei ausstehenden Aufträgen abgewiesen. C64-Wechsel ist bei ausstehenden Aufträgen nicht möglich, da dort kein Transfer-Idle-Worker vorhanden ist. Bei anderen Umgebungswechseln gelten weiterhin die bestehenden Prozess-/Fenster-Leerlaufbedingungen. Vollständiges Supervisor-Ende verwirft die Queue. Bei einem Crash ist keine garantierte Wiederaufnahme oder vollständige temporäre Bereinigung möglich. Keine Journalisierung.
- Keine separate Taskbar-Anwendung; Queue ist in NC32, Explorer und der Amiga-Shell bedienbar. Keine accountübergreifenden RDP-Warteschlangen. Kein USB im Explorer oder in Amiga, kein universeller dateisystemübergreifender FAT↔Amiga-Queue-Job. Bestehende IMPORT/EXPORT/DELETE bleiben unverändert.

## Tests

`python -m unittest tests.test_project300 tests.test_project298 tests.test_project297 tests.test_usb69 -v`

9 Host-Testfälle bestanden (1 neuer Queue-Test, 8 bestehende Tests). Der neue Test verwendet reale FAT32-/USB-Servicefunktionen mit simulierten Medien und echten privaten User-Adressräumen: FIFO, Weiterlaufen nach Zerstören des aufrufenden Adressraums, Pause/Resume, Cancel und Cleanup, Quellpfad-Schutz, Kopie mit Bytevergleich, rekursiver Move/Delete, Namenskollision, Warteschlangengrenze, USB-Medienwechsel. Der Amiga-Scheduler wurde mit einem simulierten Prozesscallback geprüft. Die unveränderten ADF/OFS/FFS-Tests prüfen 256 MiB Images, 34 MiB Datei und den echten FAT32-Carrier mit unverändertem Bootsektor. Kein nativer Amiga-Worker-Laufzeittest.

Acht geänderte IA-32 PE32-Anwendungen (SHELL32, CONSOLE, NCT32, NC32, CMD, EXPLORER, AMISHELL, AFILEOP) wurden mit Clang/lld-link kompiliert/gelinkt und mit P299 gepackt; unveränderte Runtime-Objekte und Bibliotheken des Project-299-Testbuilds wurden wiederverwendet. Der Supervisor mit aktualisiertem PE-Hashkatalog, RDP16- und USB-Konfiguration wurde mit neu kompilierten geänderten Übersetzungseinheiten und den unveränderten Project-299-Objekten gelinkt (239714 Bytes). Native Kernelkomponente mit neu kompiliertem retro.c und bisherigen unveränderten Objekten gelinkt: 134996 Bytes, BSS 242076 Bytes. Die vollständige NASM-Kernelgröße und das komprimierte BIOS-Image wurden nicht neu erzeugt. Die gelinkten Testdateien sind nicht Bestandteil des Source-ZIP.

Mangels NASM, QEMU und xorriso kein vollständiger ISO-Build und keine native Reaktionszeitmessung. Vor realem Test Diskimage sichern.

## Build

```bash
export REDE_DISKCACHE_MIB=16
python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
```
