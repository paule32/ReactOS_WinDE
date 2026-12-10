# ReactOS DE – Stage 191: C64 USB-HID & Mouse Support

Ich habe die USB-HID-Verwaltung auf **acht gleichzeitig nutzbare HID-Endpunkte** erweitert und die Maussteuerung für den C64-Text- und Grafikmodus implementiert.

Als Grundlage dient Stage 190 Fix 1. Die bisherigen Audiofunktionen bleiben unverändert.

**ReactOS_DE_Stage191_C64_USB_HID8.zip**  
Vollständiger Quellcode · 2,02 MB · 1.009 Dateien  
11 geänderte · 5 neue · 0 entfernte Dateien  
**30 von 30 gezielten Hosttests bestanden**

[Stage 191 – vollständiges Projekt herunterladen](quellcode/ReactOS_DE_Stage191_C64_USB_HID8.zip)

[Technische Markdown-Dokumentation herunterladen](technisch/STAGE191_C64_USB_HID.md)

> Exporthinweis: Diese Datei enthält die Texte der beiden ursprünglichen Antworten. Interaktive Grafiken wurden als statische SVG-Darstellungen mit den ursprünglichen Standardwerten rekonstruiert. Die Test- und Statusangaben geben den damaligen Stand wieder; es wurden für diesen Dokumentationsexport keine neuen Softwaretests durchgeführt.

## 1. Implementierte Erweiterungen

| Funktion | Status |
|---|---|
| 8 unabhängige HID-Endpunkte | Implementiert |
| Gleichzeitiger Tastatur- und Mausbetrieb | Implementiert |
| Mehrere USB-Tastaturen | Implementiert |
| Mehrere USB-Mäuse | Implementiert |
| USB-Hub-Unterstützung | Eine Hub-Ebene |
| Composite-HID-Geräte | Implementiert |
| Unabhängige HID-Reportpuffer | Implementiert |
| Blockweise Textcursorbewegung | Implementiert |
| Pixelgenauer grafischer Mauszeiger | Implementiert |
| Double Buffering | Implementiert |
| Dirty Rectangle | Implementiert |
| Begrenzung auf den C64-Bildschirm | Implementiert |
| Automatisches Hotplugging | Noch offen |

## 2. USB-HID-Architektur

Der bisherige UHCI-Treiber konnte nur ein ausgewähltes HID-Gerät verwalten. Innerhalb der C64-Umgebung steht nun eine Verwaltung für acht unabhängige HID-Endpunkte zur Verfügung.

![USB-HID-Architektur](grafiken/191_01_usb_hid_architektur.svg)

Jeder HID-Endpunkt besitzt einen eigenen:

- USB-Geräteadress- und Interfacezustand.
- Queue Head (QH).
- Transfer Descriptor (TD).
- DMA-Reportpuffer.
- DATA0/DATA1-Toggle.
- Polling-Intervall.
- Tastatur-, Wiederholungs- beziehungsweise Maustastenzustand.

Die acht Queue Heads werden horizontal miteinander verkettet. Dadurch blockiert ein NAK eines USB-Gerätes nicht die Verarbeitung der anderen Geräte.

## 3. USB-DMA-Speicherverwaltung

Die bestehenden reservierten DMA-Speicherbereiche werden weiterverwendet.

```c
#define HID191_MAX  8u
#define HID191_BASE (DMA_BASE + 0x2000u)

#define HID191_Q(i) (HID191_BASE + (i) * 0x100u)
#define HID191_T(i) (HID191_Q(i) + 16u)
#define HID191_D(i) (HID191_Q(i) + 32u)
```

| HID-Slot | Queue Head | Transfer Descriptor | Reportpuffer |
|---:|---|---|---|
| 0 | `0x192000` | `0x192010` | `0x192020` |
| 1 | `0x192100` | `0x192110` | `0x192120` |
| 2 | `0x192200` | `0x192210` | `0x192220` |
| 3 | `0x192300` | `0x192310` | `0x192320` |
| 4 | `0x192400` | `0x192410` | `0x192420` |
| 5 | `0x192500` | `0x192510` | `0x192520` |
| 6 | `0x192600` | `0x192610` | `0x192620` |
| 7 | `0x192700` | `0x192710` | `0x192720` |

Insgesamt sind für die acht HID-Slots 2.048 Bytes innerhalb des bereits vorhandenen USB-DMA-Speichers vorgesehen. Eine Vergrößerung des reservierten physikalischen USB-Speicherbereiches ist daher nicht notwendig.

## 4. C64-Textmodus

Der blinkende Textcursor kann jetzt sowohl mit den Cursortasten der Tastatur als auch mit der Maus verschoben werden.

![C64-Textmodus mit blockweisem Cursor](grafiken/191_02_c64_textmodus.svg)

*Statische Veranschaulichung der ursprünglich interaktiven blockweisen Cursorbewegung. Standardposition: Spalte 0 / 39, Zeile 6 / 24. Die ursprüngliche Grafik enthielt Richtungstasten und eine Zurücksetzen-Funktion.*

Die C64-Textumgebung besitzt weiterhin die folgenden Abmessungen:

| Eigenschaft | Wert |
|---|---:|
| Zeichen pro Zeile | 40 |
| Zeilen | 25 |
| Original-Zeichengröße | 8 × 8 Pixel |
| Skalierte Zeichengröße | 16 × 16 Pixel |
| Skalierter C64-Bildschirm | 640 × 400 Pixel |
| Physikalische VESA-Auflösung | 800 × 600 Pixel |

### Blockweise Bewegung

Die relativen Mausbewegungen werden zunächst gesammelt. Erst wenn die Summe einer vollständigen Zeichenbreite beziehungsweise Zeichenhöhe entspricht, wird der Textcursor verschoben.

Beispielsweise:

| Relative Mausbewegung | Cursorbewegung | Rest |
|---:|---:|---:|
| +5 Pixel | 0 Zeichen | 5 Pixel |
| +7 Pixel | 0 Zeichen | 12 Pixel |
| +4 Pixel | 1 Zeichen | 0 Pixel |
| +35 Pixel | 2 Zeichen | 3 Pixel |

Der alte Cursorblock und der neue Cursorblock werden jeweils als dirty markiert. Der gesamte Bildschirm muss nicht erneut gezeichnet werden.

An den Bildschirmgrenzen bleibt der Cursor stehen. Durch reine Mausbewegungen wird kein Scrollvorgang ausgelöst.

Während eines laufenden BASIC-Programms einschließlich `INPUT` bleibt die Textcursorsteuerung dem Programm vorbehalten.

## 5. C64-Grafikmodus

Im VIC-II-Bitmap-Modus wird anstelle des blinkenden Textcursors ein grafischer, schwarz-weißer Mauszeiger eingeblendet.

![C64-Grafikmodus](grafiken/191_03_c64_grafikmodus.svg)

*Schematische Simulation des Grafikmodus (statische Standardposition X = 160 von 319, Y = 100 von 199). Im implementierten Renderer erfolgt die Bewegung pro physischem Bildschirmpixel.*

Der Mauszeiger besitzt eine Größe von 12 × 16 physikalischen Pixeln. Er wird unabhängig vom emulierten VIC-II-Bildinhalt dargestellt.

Insbesondere werden durch die Darstellung des Mauszeigers keine Änderungen am VIC-II-Bitmap-Speicher, am Color-RAM oder an den Sprite-Registern vorgenommen.

## 6. Double Buffering

Die vorhandene RGB565-Bildschirmoberfläche wird als mauszeigerfreier Backbuffer genutzt.

![Double Buffering – Backbuffer und Frontbuffer](grafiken/191_04_double_buffering.svg)

| Puffer | Verwendung | Speicherbedarf |
|---|---|---:|
| `scene` | Backbuffer ohne Mauszeiger | 960.000 Bytes |
| `screen` | Sichtbarer Framebuffer | Mindestens 960.000 Bytes |

Ein zusätzlicher vollständiger Hintergrundpuffer für den Mauszeiger wird nicht benötigt. Der bereits vorhandene Backbuffer enthält alle notwendigen Hintergrundinformationen.

## 7. Dirty-Rectangle-Verfahren

Bei jeder Mausbewegung werden die alte und die neue Position des Mauszeigers berücksichtigt.

![Dirty Rectangle – alte und neue Mausposition](grafiken/191_05_dirty_rectangle.svg)

*Berechnung für eine horizontale Mausbewegung ohne Clipping an den Bildschirmgrenzen. Die ursprünglich interaktive Grafik wird mit dem Standardwert 4,8 Pixel dargestellt; zusätzlich sind die Grenzfälle ohne Bewegung und mit getrennten Rechtecken angegeben.*

Bei überlappenden Rechtecken werden beide Bereiche vereinigt und direkt aus dem Backbuffer neu zusammengesetzt. Dadurch wird vermieden, dass der Mauszeiger zunächst vollständig gelöscht und anschließend an einer fast identischen Position neu aufgebaut wird.

### Vergleich der Rendering-Verfahren

![Vergleich der Rendering-Verfahren](grafiken/191_06_rendering_vergleich.svg)

| Rendering-Verfahren | Zu aktualisierende Pixel |
|---|---:|
| Vollständiger VESA-Bildschirm | 480.000 px |
| Vollständiger C64-Bildschirm | 256.000 px |
| Zwei getrennte Mausrechtecke | 384 px |
| Mausbewegung um einen Pixel (horizontal) | 208 px |

Bei zwei getrennten Mausrechtecken werden maximal 768 Bytes an RGB565-Pixeldaten aktualisiert, anstelle von 960.000 Bytes für den gesamten Bildschirm.

Das sind rechnerisch **99,92 % weniger zu aktualisierende Pixeldaten**. Es handelt sich dabei um einen Vergleich der Datenmengen, nicht um eine gemessene Steigerung der Bildwiederholrate.

## 8. Neue und geänderte Quelldateien

```text
src/
├── drivers/
│   ├── input/
│   │   └── inputtest.asm
│   └── usb/
│       ├── hid_keyboard.c
│       ├── hid_keyboard.h
│       ├── hid_multi191.inc       [NEU]
│       └── uhci.c
├── kernel/
│   ├── kernel.asm
│   └── wm/
│       └── retro30.asm
├── native/
│   └── retro/
│       ├── retro.c
│       ├── c64_basic185.inc
│       ├── c64_editor185.inc
│       └── c64_mouse191.inc       [NEU]
└── tests/
    ├── uhci_host.c
    └── uhci191_host.c             [NEU]

docs/
└── STAGE191_C64_USB_HID.md         [NEU]

test_c64_mouse191.py                [NEU]
README.md
```

## 9. QEMU – USB-Maus übergeben

Für QEMU empfehle ich zunächst eine USB-Tastatur und eine USB-Maus am UHCI-Controller.

### Minimale Erweiterung Deines Startscripts

```bash
-usb \
-device usb-kbd \
-device usb-mouse \
```

Damit wird die Maus Deines Windows-Hosts über ein emuliertes USB-HID-Gerät an ReactOS DE weitergeleitet.

Ein physikalisches USB-Passthrough ist dafür nicht erforderlich.

### Vollständiger QEMU-Aufruf

```bash
qemu-system-i386 \
    -M pc \
    -m 128 \
    -vga std \
    -boot d \
    -cdrom dist/reactos-de-stage30.iso \
    -usb \
    -device usb-kbd,bus=usb-bus.0,port=1 \
    -device usb-mouse,bus=usb-bus.0,port=2 \
    -debugcon file:stage191-usb.log \
    -global isa-debugcon.iobase=0xe9
```

Wichtig ist die Verwendung von `-M pc` für diese UHCI-Konfiguration.

| QEMU-Gerät | Koordinaten | Stage 191 |
|---|---|---|
| `usb-kbd` | Tastatur | Unterstützt |
| `usb-mouse` | Relativ | Unterstützt |
| `usb-tablet` | Absolut | Noch nicht unterstützt |
| `usb-hub` | USB-Hub | Eine Ebene |
| `qemu-xhci` | USB-3-Controller | Nicht für diesen HID-Pfad |

QEMU stellt bei der PC-Maschine mit `-usb` einen UHCI-Controller bereit. Dieser besitzt zwei Root-Ports. Über virtuelle USB-Hubs können zusätzliche Geräte angeschlossen werden. ([QEMU-USB-Dokumentation](https://www.qemu.org/docs/master/system/devices/usb.html))

## 10. QEMU – Acht HID-Endpunkte gleichzeitig

Für einen vollständigen Test der acht HID-Endpunkte kannst Du vier Tastaturen und vier Mäuse konfigurieren.

```bash
qemu-system-i386 \
    -M pc \
    -m 128 \
    -vga std \
    -boot d \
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
    -debugcon file:stage191-usb.log \
    -global isa-debugcon.iobase=0xe9
```

### Kontrolle der angeschlossenen USB-Geräte

Mit `CTRL+ALT+2` wechselst Du zum QEMU-Monitor.

Dort gibst Du folgenden Befehl ein:

```text
info usb
```

Mit `CTRL+ALT+1` gelangst Du zurück zur VGA-Darstellung.

Die acht virtuellen Geräte dienen zum Testen der USB-Enumeration und Endpunktverwaltung. Sie bedeuten nicht automatisch, dass QEMU acht voneinander unabhängige physische Eingabegeräte des Hosts verwendet.

Weitere Informationen: [Offizielle QEMU-USB-Dokumentation](https://www.qemu.org/docs/master/system/devices/usb.html).

## 11. Grafikmodus unter C64 BASIC testen

Nachdem Du die C64-Umgebung gestartet hast, kannst Du mit folgenden BASIC-Anweisungen den Bitmap-Modus aktivieren:

```basic
POKE 53272,24
POKE 53265,59
```

Oder als zusammenhängende Anweisung:

```basic
POKE 53272,24:POKE 53265,59
```

Der grafische Mauszeiger sollte nun erscheinen und sich pixelweise bewegen lassen.

Zurück zum Textmodus gelangst Du mit:

```basic
POKE 53265,27:POKE 53272,20
```

Die Anweisung muss gegebenenfalls blind eingegeben werden, da der Bitmap-Modus die normale Textdarstellung ersetzt.

## 12. USB-Debug-Ausgabe

Bei erfolgreicher Initialisierung aller acht HID-Endpunkte sollte die Datei `stage191-usb.log` unter anderem folgende Meldungen enthalten:

```text
REACTOS DE STAGE 191

USB UHCI READY
USB HID KEYBOARD READY
USB HID MOUSE READY
USB HID KEYBOARD READY
USB HID MOUSE READY
USB HID KEYBOARD READY
USB HID MOUSE READY
USB HID KEYBOARD READY
USB HID MOUSE READY
USB HID ENDPOINTS: 8

USB HID MOUSE EVENT OK
C64 MOUSE EVENT OK
```

Die letzte Meldung bestätigt, dass das Mausereignis bis zur C64-Eingabeumgebung weitergeleitet wurde. Dies ist die erwartete Debug-Ausgabe, noch kein aufgezeichnetes QEMU-Testprotokoll.

## 13. Build- und Testergebnisse

![Stage 191 – Testübersicht](grafiken/191_07_hosttests.svg)

### Native Speicherbelegung

![Stage 191 – native Speicherbelegung](grafiken/191_08_speicherbelegung.svg)

| Speicherbereich | Belegt | Gesamt | Frei | Auslastung |
|---|---:|---:|---:|---:|
| Nativer Codebereich | 121.292 | 196.608 | 75.316 | 61,69 % |
| Nativer BSS-Bereich | 241.052 | 262.144 | 21.092 | 91,95 % |

| Prüfung | Ergebnis |
|---|---|
| Nativer i386-Build | Erfolgreich |
| USB-Hub-Enumeration im Testmodell | Bestanden |
| 8 unabhängige HID-Endpunkte | Bestanden |
| NAK ohne Blockieren anderer Geräte | Bestanden |
| Composite-HID-Deskriptoren | Bestanden |
| Textcursorbewegung | Bestanden |
| Textcursor-Blinken | Bestanden |
| Pixelgenaue Mausbewegung | Bestanden |
| Wiederherstellung des Hintergrundes | Bestanden |
| Dirty-Rectangle-Clipping | Bestanden |
| C64-BASIC-Regressionstests | Bestanden |
| Amiga-Workbench-Maustest | Bestanden |
| USB-Massenspeicher-Treiberkompilierung | Erfolgreich |
| ZIP-Integritätsprüfung | Bestanden |
| Vollständiger BIOS-/ISO-Build | NASM fehlt |
| QEMU-Laufzeitprüfung | Noch ausstehend |

**Einschränkungen:** Die Verwaltung von acht HID-Endpunkten gilt zunächst für die C64-Umgebung. Unterstützt werden relative Boot-HID-Mäuse und Boot-HID-Tastaturen, ein UHCI-Controller und eine Hub-Ebene. Die automatische Wiederanmeldung neu angeschlossener Geräte zur Laufzeit fehlt noch. Das Double Buffering verwendet einen Software-Backbuffer und kein Hardware-Page-Flipping.

Außerdem wurde Stage 191 für diese C64-Erweiterungen verwendet. Die zuvor vorgeschlagenen Stage-191-Multimedia-Erweiterungen wurden in diesem Entwicklungsstand nicht zusätzlich implementiert.

## 14. Kompilieren unter MSYS2

Wie bisher:

```bash
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Die interne Versionskennung lautet **Stage 191**.

---

**Downloads:**

[ReactOS_DE_Stage191_C64_USB_HID8.zip – vollständiger Quellcode](quellcode/ReactOS_DE_Stage191_C64_USB_HID8.zip)

[STAGE191_C64_USB_HID.md – technische Dokumentation](technisch/STAGE191_C64_USB_HID.md)

---

# ReactOS DE – Stage 192: Gemeinsamer USB-HID-Controller

Ich habe die HID-Verwaltung aus Stage 191 auf sämtliche ReactOS-DE-Umgebungen ausgeweitet. Es wird nun ein gemeinsamer USB-HID-Treiber mit **acht unabhängigen HID-Endpunkten** verwendet.

Als verbindliche Grundlage wurde Stage 191 verwendet. Die bisherigen Audiofunktionen und Bildschirmrenderer bleiben unverändert.

**ReactOS_DE_Stage192_Shared_USB_HID8.zip**  
Vollständiger Quellcode · 2,02 MB · 1.011 Dateien  
6 geänderte · 2 neue · 0 entfernte Dateien  
**45 von 45 gezielten Hosttests bestanden**

[Stage 192 – vollständigen Quellcode herunterladen](quellcode/ReactOS_DE_Stage192_Shared_USB_HID8.zip)

[Technische Markdown-Dokumentation herunterladen](technisch/STAGE192_SHARED_USB_HID.md)

## 1. Unterstützte Umgebungen

| Funktion | ReactOS GUI | Amiga | C64 | dBASE |
|---|:---:|:---:|:---:|:---:|
| USB-Tastatur | ✓ | ✓ | ✓ | ✓ |
| USB-Maus | ✓ | ✓ | ✓ | ✓ |
| 8 HID-Endpunkte | ✓ | ✓ | ✓ | ✓ |
| USB-Hub | ✓ | ✓ | ✓ | ✓ |
| Mehrere Tastaturen | ✓ | ✓ | ✓ | ✓ |
| Mehrere Mäuse | ✓ | ✓ | ✓ | ✓ |
| Composite-HID | ✓ | ✓ | ✓ | ✓ |
| Mausrad-Ereignisse | ✓ | ✓ | ✓ | ✓ |
| PS/2-Fallback | ✓ | ✓ | ✓ | ✓ |

Die Mausrad-Ereignisse werden vom gemeinsamen Treiber bereitgestellt. Ihre Verwendung hängt von der jeweiligen Benutzeroberfläche ab.

## 2. Gemeinsame Treiberarchitektur

![Gemeinsame Treiberarchitektur](grafiken/192_01_treiberarchitektur.svg)

Der USB-Treiber wird bereits vor der Initialisierung der jeweiligen grafischen Umgebung geladen.

Damit gibt es keine getrennten HID-Treiber mehr für die aktuellen Bootziele. Lediglich die Verarbeitung der Maus- und Tastaturereignisse unterscheidet sich.

## 3. Zentrale Änderung im UHCI-Treiber

Datei:

```text
src/drivers/usb/uhci.c
```

### Bisher – Stage 191

```c
multi191 = bi[1] == REDE_BI_TARGET_SIZE &&
           bi[10] == 3;
```

Die Verwaltung mehrerer HID-Endpunkte wurde ausschließlich für das C64-Bootziel aktiviert.

### Jetzt – Stage 192

```c
/* All four current boot targets use
 * the same endpoint pool and ABI.
 */
multi191 = bi[1] == REDE_BI_TARGET_SIZE;
```

Damit gelten für alle vier regulären Bootziele dieselben Controller-, DMA- und Endpunktstrukturen.

Die bisherigen Bootziel-Kennungen bleiben erhalten:

```asm
%define BOOT_TARGET_TEXTUI  1
%define BOOT_TARGET_DESKTOP 2
%define BOOT_TARGET_C64     3
%define BOOT_TARGET_AMIGA   4
```

## 4. Gemeinsame HID-Endpunkte

![USB-HID Endpoint Pool](grafiken/192_02_endpoint_pool.svg)

*Beispielbelegung mit vier Tastaturen und vier Mäusen. Die tatsächliche Belegung erfolgt dynamisch bei der USB-Enumeration.*

Jeder Endpunkt verfügt weiterhin über eigene USB-Adressen beziehungsweise Interfacezuordnungen, Queue Heads, Transfer Descriptors, DMA-Reportpuffer und Polling-Zustände.

Mehrere USB-Mäuse steuern gemeinsam den Mauszeiger der aktiven Umgebung.

Auch die Maustasten werden zusammengeführt. Hält beispielsweise eine Maus die linke Maustaste und eine andere die rechte Maustaste gedrückt, bleiben beide Zustände erhalten. Das Loslassen einer Taste beeinflusst nicht den Tastenzustand der anderen Maus.

## 5. Mausdarstellung der einzelnen Umgebungen

![ReactOS DE GUI, Amiga Workbench, C64 Textmodus und Grafikmodus](grafiken/192_03_mausdarstellungen.svg)

| Umgebung | Darstellung |
|---|---|
| **ReactOS DE GUI** | Pixelgenauer Mauszeiger, bestehender Window Manager und Compositor. |
| **Amiga Workbench** | Relative Mausbewegung, Fensterverschiebung und Mausrad. |
| **C64 Textmodus** | Blockweise Verschiebung des blinkenden Textcursors. |
| **C64 Grafikmodus** | Pixelgenauer Mauszeiger mit Double Buffering und Dirty Rectangle. |

*Schematische Darstellungen der Benutzeroberflächen, keine QEMU-Screenshots.*

Die jeweilige Mausdarstellung bleibt unabhängig vom USB-HID-Treiber.

## 6. Gemeinsame Input-Queue

Die Ereignisse werden über eine einheitliche 16-Byte-Struktur an den Kernel übergeben.

```c
typedef struct
{
    u32 type;
    u32 scan;
    u32 ascii;
    u32 flags;
} hid_event;
```

![16-Byte-Input-Ereignis](grafiken/192_04_input_queue.svg)

| Typ | Bedeutung |
|---:|---|
| 1 | Tastaturereignis |
| 2 | Mausereignis |

Für Mausereignisse enthalten `scan` und `ascii` die vorzeichenbehafteten relativen X- und Y-Bewegungen.

Das Feld `flags` enthält die Maustasten und den Mausradwert.

## 7. QEMU-Konfiguration

Du benötigst künftig keine unterschiedlichen QEMU-Konfigurationen für ReactOS DE, C64 oder Amiga.

Für alle Umgebungen kannst Du dieselben Parameter verwenden:

```bash
-usb \
-device usb-kbd,bus=usb-bus.0,port=1 \
-device usb-mouse,bus=usb-bus.0,port=2 \
```

### Acht HID-Endpunkte

```bash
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
```

Zusätzlich empfehle ich für die Diagnose:

```bash
-debugcon file:stage192-usb.log \
-global isa-debugcon.iobase=0xe9
```

Du kannst anschließend im Bootmenü jede der vier Umgebungen auswählen, ohne die USB-Konfiguration zu ändern.

## 8. Geänderte Quelldateien

```text
reactos-de/
├── src/
│   ├── drivers/
│   │   └── usb/
│   │       ├── uhci.c
│   │       └── hid_multi191.inc
│   ├── kernel/
│   │   └── kernel.asm
│   └── tests/
│       ├── uhci_host.c
│       └── uhci191_host.c
├── docs/
│   └── STAGE192_SHARED_USB_HID.md   [NEU]
├── test_hid192.py                   [NEU]
└── README.md
```

Die bereits vorhandene Input-Queue und die Ereignisverteilung mussten nicht neu implementiert werden. Sie unterstützen bereits alle vier Umgebungen.

## 9. Build- und Testergebnisse

![Stage 192 – Testübersicht](grafiken/192_05_hosttests.svg)

### Speicherbelegung

![Stage 192 – native Speicherbelegung](grafiken/192_06_speicherbelegung.svg)

| Speicherbereich | Belegt | Gesamt | Frei | Auslastung |
|---|---:|---:|---:|---:|
| Nativer Codebereich | 121.580 | 196.608 | 75.028 | 61,84 % |
| Nativer BSS-Bereich | 241.052 | 262.144 | 21.092 | 91,95 % |

Gegenüber Stage 191 ist der native Code lediglich um **288 Bytes** gewachsen. Der BSS-Speicherbedarf ist unverändert.

### Testergebnisse im Detail

| Prüfung | Ergebnis |
|---|---|
| Nativer i386-Build | Bestanden |
| Acht HID-Endpunkte in allen Bootzielen | Bestanden |
| Gleichzeitige USB-Mäuse und Tastaturen | Bestanden |
| USB-Hub-Enumeration | Bestanden |
| Unabhängige Maustastenzustände | Bestanden |
| Mausrad-Reportmodus | Bestanden |
| NAK-Fairness | Bestanden |
| Gemeinsame Ereignisverteilung im Quellcode | Bestanden |
| C64-Renderer | Bestanden |
| Amiga-Renderer | Bestanden |
| ZIP-Integritätsprüfung | Bestanden |
| QEMU-Laufzeitprüfung | Ausstehend |

Bei einem zusätzlichen, breiteren Testlauf wurden zwei bereits in Stage 191 vorhandene Testprobleme festgestellt: die erwartete Reihenfolge eines Ctrl-Tastaturereignisses und die Verarbeitung von NASM-Präprozessoranweisungen durch den GNU-Assembler. Beide Probleme sind unverändert und wurden nicht durch Stage 192 verursacht.

**Einschränkungen:** Der gemeinsame Treiber unterstützt weiterhin einen UHCI-Controller, eine Hub-Ebene und insgesamt acht HID-Endpunkte. Automatisches Hotplugging, EHCI-/xHCI-HID-Unterstützung und gleichzeitiger Betrieb mit dem experimentellen exklusiven USB-Massenspeicherpfad sind noch nicht implementiert.

Mangels NASM, QEMU und xorriso konnte ich den vollständigen BIOS-/ISO-Build und den tatsächlichen Gastbetrieb nicht überprüfen.

## 10. Kompilieren

Wie bisher unter MSYS2:

```bash
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Die interne Versionskennung lautet jetzt **Stage 192**.

## 11. Nächste sinnvolle Erweiterungen – Stage 193

- Eigenständiger PE32-Kerneltreiber `USBHID.SYS`.
- Eigenständiger USB-Controller-Treiber `UHCI.SYS`.
- Unterstützung mehrerer USB-Controller.
- EHCI- und xHCI-HID-Unterstützung.
- Dynamische HID-Endpunktverwaltung.
- Automatisches USB-Hotplugging.
- Gleichzeitiger HID- und USB-Massenspeicherbetrieb.
- USB-Tablet mit absoluten Koordinaten.
- USB-Joystick-Unterstützung für C64 und Amiga.
- Emulation der beiden C64-Control-Ports.
- Amiga-Maus- und Joystick-Port-Emulation.
- `USBVIEW.EXE` als grafische USB-Geräteverwaltung mit Controller-, Hub-, Geräte- und Endpunktbaum.

---

**Downloads**

[ReactOS_DE_Stage192_Shared_USB_HID8.zip – vollständiges Projekt](quellcode/ReactOS_DE_Stage192_Shared_USB_HID8.zip)

[STAGE192_SHARED_USB_HID.md – technische Dokumentation](technisch/STAGE192_SHARED_USB_HID.md)
