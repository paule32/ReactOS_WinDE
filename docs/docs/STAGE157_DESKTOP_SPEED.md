# Stage 157 - Schnellere Desktopdarstellung und ISO-Ressourcen

Verbindliche Basis: `ReactOS_WinDE_stage156_source.zip`. Der 800x600-RGB565-Desktop, die 12 Fensterplaetze und die bisherigen Funktionen bleiben erhalten.

## Ressourcen

Host (relativ zum Repository):

- `data/icons/*.ico`: Original-Icons. Der Ordner `assets/start` wird nur als Kompatibilitaetsquelle verwendet, wenn `data/icons` nicht existiert; in Stage 157 ist `data/icons` bereits angelegt. `REDE_START_ICON_DIR` kann die Quelle explizit ueberschreiben.
- Optional `data/icons/icons.json`: Zuordnung der 18 bestehenden Rollen (z.B. `{"programs":"Programs95.ico","console":"MSDOS.ico"}`). Gleiche Rollennamen werden automatisch erkannt; nicht zugeordnete Originaldateien bleiben im ISO, fehlende Rollen erhalten die eingebetteten BMP-Ersatzgrafiken.
- `data/fonts/Microsoft Sans Serif.ttf`: bevorzugte Systemschrift. `micross.ttf` bleibt als alternativer Name akzeptiert. `REDE_FONT_DIR` kann den Ordner ueberschreiben. Die proprietaere Schriftdatei ist nicht Bestandteil des Archivs.

Einmalig auf dem Host mit ICO- bzw. TTF-Ressourcen: `python -m pip install Pillow`. Der normale Build bleibt:

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Das ISO-Staging kopiert die Original-ICOs nach `/data/icons/` und erzeugt dort `desktop16.rgb` und `desktop32.rgb` (Magic `IC57`, 18 fest zugeordnete RGB565-Bilder, Farbwert 0xf81f transparent). Es nutzt vorzugsweise die jeweilige echte ICO-Aufloesung, sonst eine skalierte Variante. Beide Pakete werden beim Mounten des ISO einmalig geprueft und in vorhandene reservierte Compositor-Speicherbereiche geladen. Die Anwendung zeichnet die Ressourcen aus diesen Paketen, nicht per ICO-Dekodierung waehrend eines Redraws. Der NASM-Kernel enthaelt nur die bisherigen BMP-Fallbacks. Ohne ISO-Pakete bleibt er funktionsfaehig. Um die ICOs zu aendern, das ISO mit den neuen Quelldateien erneut erstellen.

Der Font wird bevorzugt als `/data/fonts/Microsoft Sans Serif.ttf`, alternativ `/data/fonts/micross.ttf`, vom nativen Fontmodul in den vorhandenen UI-Atlas geladen. Zusaetzlich erzeugt das ISO-Staging den separat optimierten Startmenue-Schriftzug `ReactOS DE 2026` aus genau derselben ausgewahlten TTF-Datei. Dabei wird mit dreifacher Aufloesung bei bis zu 24px Zielgroesse rasterisiert, um 90 Grad gedreht und mit LANCZOS auf eine 24x240-A8-Maske verkleinert. Keine nachtraegliche Verdoppelung der 13px-Glyphen. `brand.a8` (Magic `BR57`, 5760 Coverage-Bytes) wird einmalig aus `/data/fonts` geladen. Der Renderer mischt den gelben Text in den navyfarbenen Hintergrund mit 32 Coverage-Stufen. Bei fehlender Maske bleibt der alte TTF-/Bitmap-Pfad erhalten.

## Grafikoptimierungen

- Fenster-Cache: Focus-Gueltigkeit vergleicht den aktiven/inaktiven Zustand je Fenster, statt bei jeder Aenderung der globalen Fokus-ID alle Oberflaechen zu invalidieren.
- Generische Fenster: Der vorhandene 1-MiB-Puffer besteht aus vier 256-KiB-Slots fuer kleine Fenster. Hash-Kollisionen verdraengen gezielt einen Owner. Ein groesseres Fenster kann weiterhin die gesamte 1 MiB nutzen; die kleineren Slots werden dann invalidiert. Es werden keine zusaetzlichen Grafikseiten angefordert.
- Vollstaendig vom fokussierten, opaken Fenster verdeckte Fenster werden beim normalen Redraw uebersprungen. Der Drag-Pfad zeichnet weiterhin alle darunterliegenden Fenster fuer eine korrekte Hintergrundwiederherstellung.
- Gepackte Fenster-Blits kopieren DWORDs und bei ungerader Breite das verbleibende WORD. Clipping und Quellstride bleiben erhalten.
- Das Startmenue erhaelt einen Fast-Path: Cache der unteren 600x256 Pixel unter allen drei Panels (300 KiB) im vorhandenen Drag-Hintergrundspeicher, nur wenn keine konkurrierende Operation laeuft. Oeffnen, Hover und Schliessen ohne Anwendungsaktion restaurieren diesen Bereich und zeichnen nur Start-Button und Menue-Panels. Taskliste und Anwendungsoberflaechen werden dabei nicht neu gerendert. Dirty-Code 4 nutzt die bestehende partielle VESA-Publikation mit Cursor-Behandlung; bei konkurrierenden Aenderungen, Drag oder anderen Overlays gilt der sichere Voll-Redraw. Der Shared-Cache wird beim normalen Redraw invalidiert.
- ICO-Renderer: geclippte Zeilen direkt in RGB565 statt einzelner Rechteck-Aufrufe pro Bildpixel. 16px und 32px nutzen die passenden ISO-Ressourcen.
- Alpha-Renderer: transparente Coverage-Pixel werden uebersprungen und deckende Pixel ohne Blend-Arithmetik kopiert; Zwischenwerte bleiben identisch zur bisherigen 32-Stufen-Mischung.

Diagnose: `comp_render_count` zaehlt rekonstruierte Oberflaechen, `sm_fast_frames157` schnelle Startmenue-Frames, `comp_written_bytes152` veroeffentlichte Pixelbytes. ISO-Ressourcen melden `UI157 ISO ICON CACHE READY` und `UI157 SMOOTH BRAND READY`; der Systemfont meldet weiterhin `UI156 MICROSOFT SANS SERIF READY`.

## Verifikation und Grenzen

53 gezielte Hosttests erfolgreich, darunter die neuen realen x86-Raster-/State-Tests und ISO-Staging-Tests:

```sh
python -m unittest -v test_desktop157 test_desktop156 test_desktop155 test_desktop154 test_wdm153 test_compositor test_resize_cursor test_ui_font30 test_console_ui30 test_boot_video30 test_window_frame test_usb_console30
```

Native i386-Modul: Image 69660/196608 Bytes; BSS 120612/196608 Bytes. PE32-Anwendungsbuild sowie freistehender GCC-i386-Supervisor inkl. Loader (91810 Bytes an Testbasis 0x111000) erfolgreich; GNU LD meldet wie bisher RWX-Segmentwarnung. Die echten Microsoft-Sans-Serif- und Benutzer-ICO-Dateien standen nicht zur Verfuegung. Die Tests verwenden Liberation Sans und temporaere PNG-in-ICO-Testdateien mit unterschiedlichen 16/32px-Bildern. Die originale Schrift wird nicht mitgeliefert.

NASM, xorriso und QEMU fehlen in dieser Umgebung. Der gesamte Kernel, die ISO-Erstellung und Gastlaufzeit sowie ein Geschwindigkeitsbenchmark sind damit nicht bestaetigt. Die 12-Fenster-Verwaltung bleibt Kernel-basiert; es gibt keinen neuen WDM-Ring-3-Renderer. Bei vielen grossen oder kollidierenden Fenstern muss der Compositor weiterhin Oberflaechen neu rendern. GitHub und der aus der Basis uebernommene Workflow wurden nicht veraendert.
