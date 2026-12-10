# ReactOS DE – Stage 192: Gemeinsame USB-HID-Verwaltung

Basis: Stage 191 C64 USB HID8. Build-Einstieg bleibt `--stage 30 --native`.

## Architektur

Ein einziger nativer UHCI-Treiber initialisiert beim Booten den gemeinsamen Pool von bis zu acht Boot-HID-Interrupt-IN-Endpunkten. Die Auswahl des aktuellen Bootziels beeinflusst nur die Weiterleitung der Ereignisse, nicht mehr die USB-Enumeration. Die vier Ziele werden getrennt gebootet; es laufen nicht vier Treiber gleichzeitig.

| Bootziel | Eingabe-Verarbeitung | HID-Endpunkte |
|---|---|---:|
| ReactOS DE GUI | `gfx_mouse_event`, `wm_input`, GUI-Tastaturpfad | 8 |
| Amiga Workbench | `retro_wb_event`, `retro_wb_key173` | 8 |
| C64 | dieselbe Retro-Brücke, Textcursor oder Bitmap-Maus | 8 |
| dBASE Text UI | `textui30_event` | 8 |

`usb30_boot` wird vor der Bootziel-Verzweigung aufgerufen. `usb30_idle` liest alle HID-Ereignisse über die native ABI und übergibt sie via `input_push` an die gemeinsame Input-Queue. `input_idle` verteilt sie an die aktive Umgebung. Der bestehende PS/2-Pfad und die jeweiligen Renderer bleiben erhalten. Die acht DMA-Slots ab `0x192000` und deren QH/TD/Reportpuffer sind in allen Zielen identisch. Mehrere USB-Mäuse steuern denselben Cursor; die Tastenzustände werden im HID-Pool vereinigt. Für kompatible Mäuse wird der relative Vier-Byte-Wheel-Report pro Interface anhand des Reportdeskriptors geprüft und aktiviert, ansonsten bleibt der Boot-Protokoll-Fallback. Der vorherige kompatible Vier-Byte-Boot-Report wird weiterhin dekodiert.

## QEMU

Dieselben Optionen für alle Bootziele verwenden:

```sh
-usb \
-device usb-kbd,bus=usb-bus.0,port=1 \
-device usb-mouse,bus=usb-bus.0,port=2
```

Für acht Endpunkte die Hub-Konfiguration aus [Stage 191](STAGE191_C64_USB_HID.md) benutzen; für jede Umgebung separat booten. Erwartete Debugmeldung: `USB HID ENDPOINTS: 8` bei acht erfolgreich enumerierten Endpunkten bzw. `2` bei einer Tastatur und einer Maus. `USB HID WHEEL REPORT READY` kennzeichnet einen geprüften Reportmodus. `info usb` im QEMU-Monitor zeigt die Geräte, nicht den Erfolg ihrer Gast-Treiberinitialisierung.

## Verifikation

45 gezielte Hosttests erfolgreich:

```sh
python -m unittest -v test_hid192 test_c64_mouse191 test_c64185 test_c64186 \
  test_usb_console30.USBConsole.test_uhci_register_dma_model \
  test_usb_console30.USBConsole.test_hid_configuration_validation \
  test_retro30.Renderers.test_every_c64_pixel \
  test_retro30.Renderers.test_workbench_motion_and_usb_report test_amiga182
```

Der Register-/DMA-Test wiederholt die Enumeration von acht Endpunkten (vier Mäuse, vier Tastaturen) für alle vier Bootziele, NAK-Fairness, Weiterbetrieb nach Root-Port-Disconnect, Wheel-Reportmodus mit Boot-Fallback und zusammengefasste Maustasten. Zwei weitere Tests kontrollieren die gemeinsame Boot-/Idle-Brücke und Verteilung im ASM-Quellcode (keine Ausführung des ASM in QEMU).

Nativer i386-Build: 121.580/196.608 Bytes Code, 241.052/262.144 Bytes BSS; 21.092 Bytes freie BSS-Reserve. Linker meldet wie zuvor ein RWX-LOAD-Segment.

Zusätzlicher breiter Testlauf (34 Tests, vor abschließender Wheel-Modell-Erweiterung): 32 bestanden, zwei bestehende Fehler. Beide Fehler wurden separat mit unveränderter Stage 191 reproduziert: `test_hid_qwertz_modifiers_and_repeat` erwartet ASCII 3 als erstes Ereignis, erhält aber das Ctrl-Make-Ereignis mit ASCII 0; `test_click_and_zorder_instructions` übergibt NASM-Präprozessoranweisungen an GNU as. Diese Altprobleme wurden nicht geändert.

## Grenzen

Ein UHCI-Controller mit zwei Root-Ports, eine Hub-Ebene, maximal acht Boot-HID-Interrupt-IN-Endpunkte insgesamt; nicht acht Controller oder acht Endpunkte je Umgebung. Keine automatische Hotplug-Neuanmeldung, kein allgemeines HID-Report-ID-Parsing, kein USB-Tablet und keine HID-Unterstützung über EHCI/xHCI. Die experimentellen USB-Storage-Builds bleiben exklusiv; gleichzeitiges UHCI-HID und USB-Massenspeicher wird hier nicht neu implementiert. Die Legacy-Bootinfo (40 Bytes) behält ihren Altpfad. Die Audiofunktionen sind unverändert. NASM, QEMU und xorriso fehlen: vollständiger BIOS-/ISO-Build und Gast-Laufzeittest bleiben offen.
