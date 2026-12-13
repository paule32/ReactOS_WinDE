# Stage 240 – dBASE Project Manager

Basis ist ReactOS_DE_Stage239(1).zip. Die Build-Stufe bleibt 30. Das ZIP enthält den vollständigen Quellstand und unter `bin/Stage240` Kopien der beiden PE32-Dateien aus der gepackten ISO. Beide Programme verwenden die private ReactOS-DE-ABI. Der Supervisor prüft die Binärdateien anhand des beim Build erzeugten Katalogs. Zum Ausführen die passende ISO verwenden.

## Start

Im Bootmenü den zweiten Eintrag **Start dBase 2026 Graphics-Mode** auswählen. Danach **Start → Program → dBASE Project Manager** öffnen. Der Explorer kann das Programm auch unter `D:/WIN32/APPS/DBIDE.EXE` starten. Ein direkter Start von `DBASEW.EXE` öffnet das Beispielformular. Sein File-Menü wechselt zwischen Formular und Programm.

Für eine neue, leere Testplatte und die heruntergeladene ISO im Projektverzeichnis diese Befehle verwenden. Der erste Befehl erzeugt ein neues Image und überschreibt keine vorhandene Datei. Bei einer bestehenden ReactOS-DE-Platte nur den zweiten Befehl mit ihrem tatsächlichen Namen ausführen.

```sh
python tools/make_hdd.py project240.img
qemu-system-i386 -m 256 -boot d -cdrom ReactOS_DE_Stage240.iso -drive file=project240.img,format=raw,if=ide,index=1
```

Die ISO reicht zum Ausprobieren der Beispiele. Speichern benötigt ein beschreibbares ReactOS-DE-FAT32-Abbild mit REDE2026-Kennung als primären IDE-Slave. Die Anwendung formatiert keine Datenträger.

## Projekt und Bedienung

Baum und Register sind synchron. Doppelklick auf das Dateisymbol oder Enter öffnet die Auswahl. Die Beispielpfade sind fest vorgegeben. Für jeden Namen hat die Datei im Stammverzeichnis von C Vorrang vor `D:/WIN32/PROJECT`. Die Vorlagen auf der ISO liegen im Quellbaum unter `data/project`.

| Kategorie | Vorgabe | Aktion |
| --- | --- | --- |
| Forms | form1.wfm | ReadModal, Schaltfläche „Say hello“ und OnClick-Ausgabe |
| Programs | program1.prg | Interpreter führt die Berechnung 21 × 2 aus |
| Tables | table1.dbf | Tabellendesigner mit ID und NAME |
| Queries | query1.qry | SQL-Textvorschau |
| Reports | report1.rep | Berichtsvorschau als Text |
| Graphics | graphic1.bmp | Vorschau für einfache 32 × 32 RGB-Bitmaps mit 24 Bit |
| Misc | readme.txt | Textvorschau |

Eigene Quellen unter denselben Namen verwenden. Beispiel für eine bisher nicht vorhandene Datei auf einer **bei beendetem QEMU** bearbeiteten Testplatte

```sh
python tools/import_file.py project240.img meinprogramm.prg --name PROGRAM1.PRG
```

- Titel ziehen verschiebt ein Kindfenster. Doppelklick auf die Titelleiste maximiert oder stellt wieder her. Ein minimiertes Kind unten an der Titelleiste anklicken oder im Window-Menü wählen.
- Bei Überhang mit den Pfeilen, dem Schieber oder dem Mausrad durch die Arbeitsfläche scrollen. Window enthält die laufende Fensterliste, Cascade und Restore all.
- File öffnet und schließt Dokumente. Edit wechselt je nach aktivem Fenster zwischen Kategorien, Feldaktionen und erneutem Ausführen. F10 aktiviert das Menü. F1 öffnet die Hilfe. Esc schließt das aktuelle Menü oder Kindfenster.
- DBASEW benutzt den vorhandenen Parser aus `src/userland/dbasec/parser.c`. Pro WFM bzw. PRG kann gleichzeitig eine eigene Instanz laufen. Erneutes Ausführen desselben Eintrags startet ihn neu. Das Formularbeispiel über „Close“ beenden, um die Ausführung hinter ReadModal fortzusetzen. Das X beendet die Sitzung.
- Die Dateien verwenden die bereits implementierte dBASE-Teilmenge. Pro Quelle sind 64 KiB vorgesehen. Im Laufzeitfenster erscheinen das aktuelle Formular mit bis zu 16 PushButtons bzw. die letzten 12 Ausgabezeilen. Weitere Formulare eines Skripts werden nacheinander dargestellt. Die vier Vorschaukategorien sind schreibgeschützt.

## DBF Level 5

**Add field** oder Einfügen legt ein Feld an. Der erste Buchstabe ersetzt den vorgeschlagenen Namen. Mit Tab oder Pfeiltasten zur nächsten Zelle springen. Ein Klick auf Type wechselt den Typ. In der Typzelle kann man alternativ den Typbuchstaben eingeben. **Delete field** entfernt die aktuelle Zeile. Mit F2 oder **Save DBF** in `C:/TABLE1.DBF` speichern.

| Typ | Länge | Nachkommastellen |
| --- | --- | --- |
| C – Zeichen | 1 bis 254 | 0 |
| N – Numerisch, F – Float | 1 bis 20 | 0 bis 15 mit Platz für Ziffer und Punkt |
| D – Datum | 8 | 0 |
| L – Logisch | 1 | 0 |

Maximal 255 Felder, Namen mit bis zu 10 Zeichen, maximal 4000 Bytes einschließlich Löschmarkierung pro Satz. Das Format verwendet 0x03, 32-Byte-Feldbeschreibungen, 0x0D als Headerende und 0x1A als Dateiende. Es werden nur leere Tabellen ohne Memo- und Indexdateien angelegt oder geändert. Vor dem Ersetzen wird der beim Öffnen gelesene Inhalt erneut verglichen. Die temporäre Datei heißt DB240.TMP. Bei ungespeicherten Änderungen fragt der Designer vor dem Schließen nach.

## Erstellen und prüfen

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
python -m unittest test_stage240 -v
```

Ohne Kompression beim ersten Befehl `--pack-pe` weglassen. Die lokal gebaute ISO heißt `dist/reactos-de-stage30.iso`.

Der PE-Client in `src/userland/win32/mdi240.c` verwaltet MDI, Menüs, TTreeList, TTabWidget und TIconList. Der Supervisor in `src/kernel/userland/boot/mdi240.inc` startet die Interpreter und überprüft die Zeichenbefehle. `src/kernel/wm/mdi240.asm` zeichnet auf die vorhandene lokale RGB565-Fläche und leitet Mausereignisse weiter.

Getestet mit beiden Buildvarianten. Der ungepackte Durchlauf mit den Tests für Desktop, Explorer, Menü, Editor, Boot-Dateien, Loader und Stage 240 ergab 55 bestandene Tests. Beim gepackten Build bestanden 54 Tests. Der alte Test `test_wdm153.PEChain.test_actual_loader` scheitert mit gepackten DLLs, da sein Hostmodell keinen DLL-Einstieg ausführt. Er wurde mit dem ungepackten Build geprüft. Die gepackte ISO wurde zusätzlich in QEMU mit PS/2-Maus, Tastatur und REDE-Testplatte ausgeführt. Die mitgelieferte Basis enthält keine Microsoft-TTF-Dateien. Die ISO verwendet die Bitmap-Ersatzschrift.

Im Gast geprüft wurden Programmstart, WFM-Ereignis, PRG-Berechnung von ISO und C, Verschieben, Mausrad und Scrollbalken, Minimieren und Maximieren, Fensterliste, Feldbearbeitung, Speichern, erneutes Öffnen und der Schließen-Dialog. Eine unabhängige Prüfung der gespeicherten Testtabelle ergab ID N(8), NAME C(32), PRICE N(12,2), DATE D(8), OK L(1), Kopflänge 193 und Satzlänge 62.
