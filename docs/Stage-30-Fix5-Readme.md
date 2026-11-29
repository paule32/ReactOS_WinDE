# Stage 30 Fix 5: Fenster, Eingabeaufforderung und USB-HID

Basis: `reactos-de-stage30-fix4.zip`. Alle bisherigen Dateien bleiben erhalten. Die 64-KiB-NASM-Kernelgrenze, das FAT32-Abbild und die bisherige native Schnittstelle bleiben erhalten; neue native Funktionen werden additiv angehaengt.

![Schematische Ansicht von Desktop, Konsole und USB-Eingabepfad](images/stage30-fix5-usb-console.svg)

## Bedienung

- Doppelklick auf eine normale Titelleiste maximiert, ein erneuter Doppelklick stellt die urspruengliche Geometrie wieder her. 500 ms Zeitfenster und 4 Pixel Abstand; Rand-, Schaltflaechen- und Drag-Ereignisse werden nicht als Titelleisten-Doppelklick gezaehlt.
- Das kleine Symbol links in jeder Titelleiste oeffnet das Systemmenue (RESTORE, MINIMIZE, MAXIMIZE, CLOSE). Die Menueschaltflaechen rechts und die acht Resize-Zonen bleiben vorhanden.
- Das MS-DOS-Prompt-Symbol befindet sich links unter den Startfenstern. Mit gedrueckter linker Maustaste verschieben, per Doppelklick oeffnen. Die Position bleibt waehrend der Sitzung erhalten, nicht ueber Neustarts.
- Die Konsole ist ein eigener dritter Fensterslot. Explorer/Font Viewer und Settings bleiben unabhaengig. Minimieren erhaelt den Konsolenzustand; Schliessen/EXIT verwirft ihn, ein erneutes Oeffnen startet bei `C:\>`.
- Schwarzer Client, graue 5x7-Bitmap-Schrift (alle 95 druckbaren ASCII-Zeichen), 6x9-Zellen, 256 logische Historienzeilen, dynamischer Zeilenumbruch bei Resize. Die vertikale Scrollbar besitzt Pfeile, Seitenbereiche und einen ziehbaren Thumb. PageUp/PageDown und Pfeiltasten scrollen ebenfalls. Backspace und Escape bearbeiten/loeschen die aktuelle Eingabe.

## DOS-artiger Kommandointerpreter

| Kommando | Funktion |
|---|---|
| `date` / `time` | CMOS/RTC-Datum (TT.MM.JJ) bzw. Uhrzeit anzeigen; keine Aenderung der RTC |
| `dir [Pfad]` | FAT32-Verzeichnis und Dateigroessen auflisten |
| `cd [Pfad]` | Pfad anzeigen/wechseln, einschliesslich `..` und absoluter C-Pfade |
| `echo Text` | Text ausgeben |
| `type Datei` | Textdatei anzeigen (maximal 16 KiB je Aufruf) |
| `cls` | Historie leeren |
| `help` / `ver` / `exit` | Hilfe, Versionsangabe, Konsole schliessen |

`C:` verweist auf den nativen REDE-FAT32-Datentraeger. Ohne diesen bleiben lokale Kommandos nutzbar und Dateikommandos zeigen einen Fehler. FAT32-8.3-Namen, maximal 4096 Eintraege pro DIR, maximal 127 Eingabezeichen. Keine externen DOS-/PE-Programme, Wildcards, Pipes, Umleitungen oder MS-DOS-Emulation in diesem Stand.

## Nativer USB-HID-Treiber

`src/drivers/usb/uhci.c` erkennt einen PCI-UHCI-Hostcontroller (Klasse 0C0300, Bus 0), aktiviert I/O und Bus Mastering, deaktiviert die BIOS-USB-Legacy-SMI-Emulation und initialisiert den Root-Port. Die Frame List, Queue Head und Transfer Descriptors liegen in einem 16-KiB-DMA-Bereich von `0x190000` bis exklusiv `0x194000`, ausserhalb des RTL8139-Bereichs und innerhalb der PMM-Reserve. E820 wird vor dem Zugriff geprueft.

Die Enumeration benutzt EP0-Control-Transfers: Device Descriptor, SET_ADDRESS, Configuration Descriptor, SET_CONFIGURATION, HID SET_PROTOCOL(boot), optional SET_IDLE. Nur ein direkt angeschlossenes Low-/Full-Speed-Boot-Keyboard mit Interrupt-IN-Endpunkt wird akzeptiert. `hid_keyboard.c` prueft Deskriptoren und dekodiert 8-Byte-Boot-Reports in die vorhandene 16-Byte-Ereignisstruktur (Typ, Set-1-Scan, ASCII, Flags). QWERTZ, Shift, Caps Lock, AltGr fuer ASCII-Sonderzeichen, Tastenwiederholung, Enter/Backspace und Navigation. Modifier/Loslassen werden intern verfolgt; die HID-Schicht liefert Make-Ereignisse, keine vollstaendige generische HID-API.

`usb30.asm` pollt ausserhalb des IRQ-Handlers und sperrt IRQs nur beim Einfuegen in die gemeinsame Input-Ringqueue. PS/2 bleibt als Rueckfall und fuer die Maus erhalten. Ist die Konsole fokussiert, werden deren Tastaturereignisse vor den globalen Explorer-/Font-Shortcuts verarbeitet. Keine USB-Hubs, HID-Maus, OHCI/EHCI/xHCI, generische HID-Reports, LED-Ausgabe, mehrere USB-Keyboards oder erneute Enumeration nach Abziehen. Bei Disconnect/Controllerfehler stoppt der Treiber und PS/2 bleibt verfuegbar. Nicht-ASCII-Zeichen sind noch nicht implementiert.

## Build und Start

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Bestehende Clang-/LLD-/Objcopy-Variablen und `reactos-de-hdd.img` weiterverwenden. Fuer den USB-Pfad in QEMU die folgenden Optionen zum bisherigen Kommando ergaenzen:

```sh
-usb -device usb-kbd
```

Auf der QEMU-PC-Maschine wird so eine emulierte USB-Tastatur bereitgestellt. Die physische Hosttastatur kann ueber das QEMU-Fenster eingeben; das ist kein physischer USB-Passthrough. Auf realer Hardware ist ein UHCI-Controller erforderlich.

```sh
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 128 -vga std \
  -drive file=reactos-de-hdd.img,format=raw,if=ide,index=1 \
  -cdrom dist/reactos-de-stage30.iso -boot d \
  -netdev user,id=net0,restrict=on -device rtl8139,netdev=net0 \
  -usb -device usb-kbd -no-reboot -no-shutdown -debugcon stdio
```

Erwartete Debug-Marker: `USB UHCI READY`, `USB HID KEYBOARD READY`, beim physischen QWERTZ-Z `USB HID KEY Z OK`. `USB UHCI NOT FOUND` oder `USB HID BOOT KEYBOARD NOT FOUND` sind nicht fatal. `CONSOLE OPEN` beim Oeffnen der Konsole.

## Speicher und ABI

Dritter 1-MiB-Fensterpuffer `COMP_WIN3=0x54500000`, Konsolenzustand `0x54600000`, Viewport `0x54610000`. Stage-30-Compositor-Reserve nun 0x620000 Bytes; alte Control- und Font-Cache-Adressen unveraendert. Native API +0x4C/+0x50/+0x54/+0x58 (Console init/key/scroll/view), +0x5C HID1-Signatur, +0x60/+0x64 (USB start/poll). GCC-i386: 37552 Bytes Code/Konstanten, 125052 Bytes BSS; Clang/LLD-i386: 39764 Bytes Code/Konstanten, 124758 Bytes BSS; alle passen in die vorhandenen nativen Bereiche. Stage 28/29 C-Builds bleiben bei 18035 Bytes Code/Konstanten und 117716 Bytes BSS.

## Verifikation und bekannte Grenzen

`python -m unittest discover -v`: 66 Tests, 65 bestanden, ein NASM-Test uebersprungen. Neue Tests: reale HID-Deskriptorverarbeitung, QWERTZ/Modifier/Repeat, USB-HID-Reports bis zum Kommandointerpreter, echte FAT32-DIR/CD/TYPE-Operationen, RTC-Formatierung, Scrollback, ASCII-/Surface-Layout, x86-Doppelklick-/Z-Order-Instruktionen und simuliertes UHCI-Register-/DMA-Modell mit Enumeration, Interrupt-IN, NAK und Disconnect. Das Modell ist kein echter USB-Hardwaretest. Native Verlinkung mit GCC und Clang erfolgreich. NASM, QEMU und xorriso fehlen in der Testumgebung; NASM-Gesamtbuild, USB-Controller-Hardware und GUI-Darstellung im Gast sind nicht bestaetigt.

Vorbereiteter expliziter QEMU-USB-Test (mit installiertem NASM/QEMU und gebauter ISO):

```sh
python test_boot.py --stage 30 --usb-keyboard --no-network --qemu /ucrt64/bin/qemu-system-i386.exe dist/reactos-de-stage30.iso
```

Er verlangt neben der bisherigen Eingabe-Selbstpruefung den USB-Enumerationsmarker und den spezifischen USB-Z-Eingabemarker. Der optionale USB-Test wurde noch nicht im Gast ausgefuehrt und ist noch nicht verpflichtend fuer den Release-Workflow.
