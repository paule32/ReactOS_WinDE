# Stage 30 Fix 15 – C64-Zeichen-ROM und interaktive Amiga-Workbench

Verbindliche Basis: `reactos-de-stage30-fix14.zip`. Originales Bootmenü,
`src/reference/boot2.asm`, PNG-Reader, Windows-Fensterverwaltung, Netzwerk,
Registry und FAT32 bleiben erhalten. Die früheren Retro-Zeichenroutinen
bleiben als statischer Rückfall im Quellcode.

## C64 (Bootziel 3)

![Tatsächliche C64-RGB565-Hostausgabe](images/stage30-fix15-c64.png)

Die unveränderte, vom Nutzer bereitgestellte ROM-Datei wird direkt gelesen:

```
src/apps/c64/chargen-901225-01.bin
```

Sie muss exakt 4096 Bytes enthalten: zwei Bänke à 256 Zeichen mit acht
Zeilenbytes je Zeichen. Der Build prüft die Größe und übernimmt alle
4096 Bytes unverändert. Die Ausnahme in `.gitignore` erlaubt das gezielte
Einchecken der ROM-Datei; die übrigen generierten `.bin`-Dateien bleiben
ignoriert. Eine eigene gültige ROM-Datei am selben Pfad kann verwendet werden.

VESA-Modus 0x114 (800 × 600, RGB565, linearer Framebuffer), wie beim Desktop.
Die aktive Fläche misst 640 × 400 Pixel und beginnt bei (80, 100). Es ergeben
sich 40 Spalten × 25 Zeilen = 1000 Zeichen. Jedes 8×8-ROM-Zeichen wird ohne
Filter in 16×16 Pixel skaliert: ein gesetztes ROM-Bit wird zum 2×2-Pixelblock.
Die Zeichenfolge läuft von Index 0 bis 511 und wird dann wiederholt. Beide
Bänke einschließlich Grafik- und inverser Zeichen werden unverändert
verwendet. Es erfolgt keine ASCII- oder PETSCII-Umkodierung.

```c
for (u32 cell = 0; cell < 1000; cell++) {
    u32 x = 80 + (cell % 40) * 16;
    u32 y = 100 + (cell / 40) * 16;
    const u8 *glyph = rom + (cell & 511u) * 8;
    // Acht Zeilen und acht Bits; jedes Bit zeichnet vier RGB565-Pixel.
}
```

Die komplette Ansicht wird im RAM aufgebaut und erst dann angezeigt.
Nach dem BitBlt werden die 256 temporären Speicherseiten freigegeben.
Es handelt sich zunächst um eine Zeichensatz-Demo, nicht um einen C64-Emulator
oder einen interaktiven BASIC-Eingabeeditor.

## Workbench (Bootziel 4)

![Tatsächliche Workbench-RGB565-Hostausgabe](images/stage30-fix15-workbench.png)

![Workbench-Menü während gedrückter rechter Maustaste](images/stage30-fix15-workbench-menu.png)

Nach dem bisherigen PNG-Startbild und 300 PIT-Ticks (ca. drei Sekunden)
wird die neue Oberfläche angezeigt. Sie ist an das Referenzbild aus Fix 14
angelehnt: blauer Hintergrund, weiße Statuszeile, schmale Bitmap-Schrift,
Workbench-1.3- und Prefs-Fenster, RAM-Disk und Workbench-Diskette, klassische
Drawer-, Shell-, Trashcan- und Prefs-Icons. Die Speicheranzeige verwendet
beim Start tatsächlich freie Kernel-Seiten × 4096, keine emulierte Amiga-RAM-Größe.
Die Abbildungen oben sind Ausgaben der echten C-Routinen im Hosttest, keine
QEMU-Screenshots. Der Mauszeiger ist eine eigene 16×16-Pixel-Maske mit schwarzer
Kontur, roter/oranger Füllung, weißer Lichtkante und Hotspot an der Pfeilspitze.

Bedienung:

- Linksklick auf Icon: auswählen. Doppelklick innerhalb von 50 PIT-Ticks:
  passendes Fenster öffnen. Workbench- und Prefs-Fenster sind eigenständig.
- Titelleiste links: schließen; rechte Gadgets: Tiefenwechsel/Vordergrund.
  Titelleiste dazwischen ziehen: Fenster verschieben; Position wird begrenzt.
- Rechte Maustaste halten: Workbench-, Disk- und Special-Menü erscheinen.
  Über Titel und Einträge bewegen; beim Loslassen über einem Eintrag wird
  die Aktion ausgelöst. Außerhalb loslassen bricht ab.
- Workbench: Open, Close, Redraw. Disk: Open RAM Disk, Open Workbench,
  Close Drawer. Special: About, Reset Layout, Redraw.

Die permanent gemappte 1-MiB-Surface hält das saubere Bild. Bei reiner
Mausbewegung wird nur das alte 16×16-Rechteck restauriert und der neue
Cursor mit Randclipping gezeichnet. Änderungen an Fenstern oder Menüs
lösen eine vollständige RAM-Komposition aus. Windows-Compositor und
Windows-Menüaktionen sind auf den Retro-Bootzielen nicht aktiv.
Der alte Fix-14-Pfad hatte `gfx_active` deaktiviert; die neue Input-Verteilung
ruft auf dem Amiga-Ziel direkt `retro_wb_event` statt Windows-Hit-Tests auf.

Die Menüs sind eine funktionsfähige Annäherung, kein vollständiger Nachbau
aller AmigaOS-1.3-Menübefehle. Die Scrollbars und Größengadgets sind vorerst
optisch; geöffnete Zusatz-Drawer/Programme zeigen eine Vorschau. Ein
Amiga-Dateisystem, echter Shell-Interpreter oder 68000-Emulator sind noch
nicht vorhanden.

## Nativer USB-HID-Boot-Mouse-Treiber

Der UHCI-Treiber kann nun neben dem bisherigen Boot Keyboard auch ein
Boot-Mouse-Interface (USB-Klasse 3, Subklasse 1, Protokoll 2) erkennen.
Er liest Interrupt-IN-Reports mit mindestens drei Bytes (Buttons, signed
X, signed Y); ein optionales Wheel-Byte wird ignoriert. Die Events gehen
über dieselbe 16-Byte-Input-Queue wie PS/2, beim Abziehen wird ein eventuell
gehaltener Button freigegeben. Der Hosttest prüft den Controller/TD-Ablauf
mit einem simulierten UHCI-Register- und DMA-Modell, einschließlich NAK,
kurzem IN-Paket und Disconnect.

Bewusste Begrenzung: Der bisherige Treiber verwaltet genau ein Gerät zur
Zeit. Amiga-Bootziel 4 sucht eine direkt am UHCI-Root-Port angeschlossene
Boot-Maus, die übrigen Ziele suchen wie bisher eine USB-Tastatur. PS/2 bleibt
als Rückfall. USB-Hubs, xHCI/EHCI, absolute Tablets, Hotplug-Neuerkennung,
USB-Tastatur und USB-Maus gleichzeitig am nativen Controller sowie ein
allgemeiner HID-Report-Descriptor-Parser sind noch nicht implementiert.

## Boot- und Speicherlayout

- Unveränderte Kernel- und Native-Grenzen: je 64 KiB, BSS 128 KiB.
- Amiga-PNG-Slot: LBA 337–592 (maximal 256 Sektoren).
- C64-ROM-Slot: LBA 593–601 (9 Sektoren einschließlich Header und Padding).
- BIOS lädt ROM nur für Ziel 3 bei 0x78000 (Header `C64R`, Größe 4096,
  danach ROM). PNG und ROM benutzen dieselbe konventionelle RAM-Region,
  sind aber gegenseitig exklusiv. BIOS-Speichergrenze wird geprüft.
- Native API: `RET1` bei Offset 0x8c; `retro_c64_draw`, `retro_wb_start`,
  `retro_wb_mouse` bei 0x90/0x94/0x98. Bestehende Offsets bleiben gleich.
- Retro-Surface bei `COMP_BOOT_END`, nicht gleichzeitig mit Windows-Desktop
  und temporärem PNG-Puffer in Benutzung.

## Build / QEMU

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Für die Amiga-USB-Maus das bisherige QEMU-Kommando um `-usb -device usb-mouse`
ergänzen (statt `-device usb-kbd`, falls nur die Amiga-Maus getestet wird).
`-machine pc -vga std` verwenden; keine USB-Tablet-Emulation. Im Bootmenü 3
für den C64 bzw. 4 für Amiga. Bei Windows kann weiter `-usb -device usb-kbd`
verwendet werden. FAT32-Abbild und Compiler-Umgebungsvariablen ändern sich nicht.

```sh
python test_boot.py dist/reactos-de-stage30.iso --stage 30 --c64-rom --qemu /ucrt64/bin/qemu-system-i386.exe
python test_boot.py dist/reactos-de-stage30.iso --stage 30 --amiga-usb-mouse --qemu /ucrt64/bin/qemu-system-i386.exe
```

Erwartete Debugmarker: `C64 ROM DISPLAY OK`; `AMIGA PNG DISPLAY OK`,
`AMIGA WORKBENCH DISPLAY OK`; `USB HID MOUSE READY`, `USB HID MOUSE EVENT OK`,
`AMIGA WORKBENCH MOUSE OK`. Bei Asset-/Surfacefehler ist der alte statische
Fallback möglich; der Gasttest akzeptiert diesen nicht als Erfolg.

## Testergebnisse

`python -m unittest discover -v`: 99 Tests, 98 bestanden, 1 übersprungen
(NASM nicht installiert). Fünf neue Tests für ROM-Payload, Boot-/ABI-Verträge,
480000 RGB565-Pixel, Mauscursor/USB-Report und Workbench-Fenster-/Menüaktionen.
Der in Fix 14 fehlgeschlagene isolierte GNU-x86-Test wurde korrigiert
(NASM-Adressimmediates müssen in der Host-Testbrücke explizit übersetzt werden).
Die alte Workbench-Zeichenroutine wird weiterhin getestet.

Native ELF-i386-Builds: GCC Stage 28/29 je 18035 Bytes Code/Konstanten,
117716 Bytes BSS; Stage 30 GCC 58934 / 125252, Clang 63288 / 124932 Bytes.
Keine undefinierten Symbole; ABI-Offsets mit den tatsächlichen gelinkten
Symboladressen verglichen. Clang lässt nur noch rund 2 KiB Code-Reserve.

Der vollständige NASM-Kernel-/ISO-Build, die Hardware-DMA-Kommunikation in
QEMU und die tatsächliche Gastdarstellung konnten hier mangels NASM, QEMU
und xorriso nicht ausgeführt werden. Die neuen Gasttests sind vorbereitet.
