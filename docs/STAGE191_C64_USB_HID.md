# ReactOS DE – Stage 191: C64 USB-HID und Maus

Basis: Stage 190 Fix 1 (GUI Audio). Die Audio-Erweiterungen aus Stage 190 bleiben unverändert. Stage 191 in diesem Archiv bezeichnet die C64-Eingabeerweiterung, nicht die separat vorgeschlagenen Multimedia-Erweiterungen.

## HID-Verwaltung

- Bis zu acht gleichzeitig verwaltete Boot-HID-Interrupt-IN-Endpunkte innerhalb der C64-Umgebung.
- Ein UHCI-Controller mit zwei Root-Ports, direkt angeschlossene Geräte und ein Hub-Level (bis zu acht Hub-Ports). Ein zusammengesetztes Gerät kann mehrere Boot-HID-Interfaces bereitstellen.
- Eindeutige USB-Geräteadressen; pro Endpunkt eigene Interface- und Endpunktnummer, Paketgröße, Poll-Intervall, DATA0/DATA1-Toggle, Queue Head, Transfer Descriptor und Reportpuffer.
- Pro Tastatur eigener Report- und Wiederholungszustand, pro Maus eigene Tastenzustände; Mausbewegungen werden an den gemeinsamen C64-Cursor weitergeleitet.
- Horizontal verkettete Queue Heads und faire Ereignisauswahl. NAK eines Endpunktes blockiert die anderen nicht. Fehler eines einzelnen Endpunktes deaktivieren ihn, nicht den gesamten Controller. Root-Port-Abziehen wird erkannt.
- DMA innerhalb des bereits reservierten physisch adressierbaren UHCI-Bereichs 0x190000–0x193FFF. Slot i hat QH bei 0x192000+i*0x100, TD bei QH+0x10, Reportpuffer bei QH+0x20.
- Andere Boot-Umgebungen behalten die bisherige HID-Auswahl. USB-Massenspeicher im bisherigen exklusiven Modus bleibt unverändert.

Grenzen: Boot-Keyboard und relative Boot-Mouse, ein Controller, ein Hub-Level, Konfigurationsdeskriptoren bis 256 Bytes, Enumeration beim Boot. Keine allgemeine HID-Report-ID-Verarbeitung, keine absolute USB-Tablet-Koordinaten, keine automatische Wiedereinbindung neu angeschlossener Geräte oder Hubs zur Laufzeit. USB-Hub-Interrupt-Status und per-Port-Hotplug sind noch nicht implementiert. Die tatsächliche USB-Hardware-/QEMU-Funktion ist noch nicht bestätigt.

## Textmodus

40 × 25 Zeichen, 16 × 16 physische Pixel pro Zeichen bei 800 × 600 RGB565. Relative X/Y-Bewegung wird bis zur nächsten Zellgrenze gesammelt. Der vorhandene blinkende Editiercursor bewegt sich um ganze Zeichen, ohne Scrollen über die Bildschirmgrenzen. Nur alte und neue Cursorzelle werden als dirty markiert. Der Mauszeiger verändert weder Bildschirm-RAM noch die Farbe der Zellen. Während eines BASIC-Programms einschließlich INPUT wird der Textcursor nicht per Maus verschoben, damit dessen Eingabezustand unverändert bleibt.

## Grafikmodus

VIC-II-Bitmap-Modus (Bit 5 in $D011). Der 12 × 16 Pixel große schwarz/weiße Zeiger bewegt sich pro physischem Bildschirmpixel. Das Bild liegt cursorfrei in `scene`; die Grafikkarte (`screen`) bildet den Frontbuffer. Alte und neue Zeigerrechtecke werden aus `scene` wiederhergestellt und der Zeiger auf dem Frontbuffer komponiert. Bei überlappenden Rechtecken wird die Vereinigung direkt komponiert. Keine dauerhaften Veränderungen am VIC-RAM; Clipping innerhalb des 640 × 400 Pixel großen skalierten C64-Bildes. Bei Rückkehr in den Textmodus verschwindet der Grafikzeiger, der blinkende Textcursor bleibt erhalten. Dies ist Dirty-Rectangle-Rendering mit bestehendem Software-Backbuffer, kein Hardware-Page-Flipping und keine VSync-Garantie.

## Build

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Interne Kennung Stage 191; der Build-Einstieg bleibt Stage 30.

## QEMU (PC / UHCI)

```sh
qemu-system-i386 -M pc -m 128 -vga std -boot d \
  -cdrom dist/reactos-de-stage30.iso \
  -usb \
  -device usb-kbd,bus=usb-bus.0,port=1 \
  -device usb-mouse,bus=usb-bus.0,port=2 \
  -debugcon file:stage191-usb.log -global isa-debugcon.iobase=0xe9
```

Anschließend C64 im Bootmenü auswählen. Falls QEMU bereits mit `-M pc` und `-usb` gestartet wird, die Parameter nicht doppelt hinzufügen. `usb-mouse` ist eine relative Maus, `usb-tablet` dagegen absolut und hier nicht unterstützt. Die Hostmaus wird von QEMU an das emulierte Gerät weitergeleitet; ein physisches USB-Passthrough ist nicht erforderlich.

### Acht HID-Endpunkte über einen Hub

```sh
qemu-system-i386 -M pc -m 128 -vga std -boot d \
  -cdrom dist/reactos-de-stage30.iso \
  -usb \
  -device usb-kbd,bus=usb-bus.0,port=1,id=kbd1 \
  -device usb-hub,bus=usb-bus.0,port=2,id=hub1 \
  -device usb-mouse,bus=usb-bus.0,port=2.1,id=mouse1 \
  -device usb-kbd,bus=usb-bus.0,port=2.2,id=kbd2 \
  -device usb-mouse,bus=usb-bus.0,port=2.3,id=mouse2 \
  -device usb-kbd,bus=usb-bus.0,port=2.4,id=kbd3 \
  -device usb-mouse,bus=usb-bus.0,port=2.5,id=mouse3 \
  -device usb-kbd,bus=usb-bus.0,port=2.6,id=kbd4 \
  -device usb-mouse,bus=usb-bus.0,port=2.7,id=mouse4 \
  -debugcon file:stage191-usb.log -global isa-debugcon.iobase=0xe9
```

QEMU-Monitor (`Ctrl+Alt+2`): `info usb`, danach mit `Ctrl+Alt+1` zur VGA-Anzeige zurück. Mehrere emulierte Mäuse/Tastaturen bedeuten nicht automatisch acht unabhängige physische Eingabegeräte des Hosts. QEMU-Dokumentation: https://www.qemu.org/docs/master/system/devices/usb.html

Erwartete Debugmeldungen (keine gemessene QEMU-Ausgabe): `USB UHCI READY`, `USB HID KEYBOARD READY`, `USB HID MOUSE READY`, `USB HID ENDPOINTS: 2` bzw. `8`, bei Mausbewegung `USB HID MOUSE EVENT OK`, `C64 MOUSE EVENT OK`.

## Manuelle C64-Tests

- Textmodus: Maus langsam bewegen; Cursor bleibt bis zum Erreichen einer Zeichenbreite an der gleichen Stelle. Maus nach rechts/unten bewegen; an der rechten/unteren Grenze kein Scrollen. Tastatur parallel verwenden.
- Grafikmodus mit `POKE 53272,24:POKE 53265,59` aktivieren. Maus bewegen; Zeiger bewegt sich pixelweise, ohne Spuren zu hinterlassen. Textmodus mit `POKE 53265,27:POKE 53272,20` wiederherstellen (gegebenenfalls blind eingeben).

## Verifikation

30 gezielte Hosttests bestanden: C64-Editor/BASIC/VIC/CIA/SID, UHCI-Altpfad, acht HID-Endpunkte im Register-/DMA-Modell, NAK-Fairness, Composite-Deskriptoren, Textcursor, Pixelmaus, Dirty-Rectangle-Wiederherstellung, Framebuffer-Guards und Workbench. Das alte UHCI-Hostmodell wurde für einen nicht unterstützten HID-Report-Descriptor-Request korrigiert (STALL statt Lesen über das Testarray hinaus).

```sh
python -m unittest -v test_c64_mouse191 test_c64185 test_c64186 \
  test_usb_console30.USBConsole.test_uhci_register_dma_model \
  test_usb_console30.USBConsole.test_hid_configuration_validation \
  test_retro30.Renderers.test_every_c64_pixel \
  test_retro30.Renderers.test_workbench_motion_and_usb_report
```

Nativer i386-Build erfolgreich. BIOS-/ISO- und QEMU-Gasttest nicht ausgeführt: NASM, QEMU und xorriso fehlen in der Entwicklungsumgebung.
