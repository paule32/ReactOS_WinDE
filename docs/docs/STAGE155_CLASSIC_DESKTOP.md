# Stage 155 – Klassischer ReactOS-DE-Desktop

Basis: Stage 154, additive Quellcode-Erweiterung. Der technische Build bleibt Stage 30.

## Startmenü und Desktop

Das Hauptmenü enthält Programs, Documents, Settings, Find, Help, Run und Shut Down. Der gelbe vertikale Schriftzug ReactOS DE 2026 liegt auf einem navyblauen Streifen. Hauptmenü und bis zu zwei kaskadierende Untermenüs verwenden gemeinsame Geometrie für Darstellung und Hit-Test. Untermenüs öffnen per Hover, Klick oder Rechts-Taste; Pfeiltasten und Enter navigieren/aktivieren, Links und Escape schließen Ebenen beziehungsweise das Menü. Die vorhandene Arial-Oberfläche bleibt erhalten, mit Bitmap-Fallback. Die Desktop-Verknüpfungen My Computer und My Documents öffnen den vorhandenen Explorer; Network Neighborhood und Recycle Bin zeigen informative Fenster, keine implementierten Netzwerkbrowser- bzw. Papierkorb-Dienste. Die bisherige verschiebbare Konsolenverknüpfung bleibt erhalten.

Die 18 eigenständig gezeichneten, austauschbaren BMP-Dateien liegen in `assets/start155/`. Format: 16×16, unkomprimiertes 24-bit BMP; Magenta ist transparent. Der Build erzeugt automatisch `src/kernel/wm/starticons155.inc` (RGB565). Die Darstellung nutzt 16×16 bzw. 32×32 Pixel. Es werden keine extrahierten Windows-Icons mitgeliefert.

Programs/Accessories bietet Font Viewer, System Information, New Window, Calculator und Help. Programs bietet zusätzlich den bestehenden MS-DOS Prompt und Windows Explorer sowie Text Editor. Der einfache Texteditor speichert pro Fenster bis zu 511 ASCII-Zeichen im RAM; kein Dateidialog oder persistentes Speichern. Der einfache Rechner verarbeitet vorzeichenbehaftete 32-bit Ganzzahlen und meldet Überlauf bzw. Division durch null. Paint, nicht implementierte Dateisuche, leeres StartUp und sicheres Herunterfahren bleiben deaktiviert. Run bietet eine Programmauswahl, keinen beliebigen EXE-Launcher.

## Fensterverwaltung

12 Handles, davon die bisherigen drei Spezialfenster (Explorer/Font Viewer teilen #1, Einstellungen #2, Konsole #3) und neun wiederverwendbare allgemeine Slots. Die neuen Fenster besitzen unabhängige Position, Größe, Wiederherstellungsgeometrie, Minimierungszustand und Client-Daten. Ein 1-MiB-RGB565-Scratch-Bereich dient abwechselnd den generischen Fensterflächen; Besitzerwechsel invalidiert dessen Cache. Der vorhandene Drag-Snapshot und die fokussierte Fensterfläche bleiben nutzbar. Es gibt keine zwölf vollständigen Grafikpuffer. Die Fenster-IDs und zulässige Masken wurden im WDM-Policy-Protokoll erweitert. Die eigentliche Compositor- und Client-Verarbeitung verbleibt im Kernel; generische Fenster sind keine unabhängigen Ring-3-Prozesse.

Die Taskleiste zeigt die lebenden Fenster inklusive minimierter Fenster und passt die Buttonbreiten an. Rechts steht HH:MM aus der RTC. Der Alt+Tab-Umschalter folgt dem zuletzt bestätigten Entwurf mit Titelbalken, bis zu vier Spalten und drei Zeilen, 32×32-Icons, hart geclipptem Titel, Auswahlrahmen, Window-N-of-M-Anzeige und Navigationspfeilen. Tab loslassen hält die Auswahl offen, Alt loslassen schließt die Vorschau vor der Aktivierung; Shift+Alt+Tab rückwärts, Escape abbrechen. Die bisherige dBASE-Textumgebung wird dadurch nicht geändert.

## Build

`python build.py --stage 30 --native && python build_iso.py --stage 30`

Tests: `python -m unittest -v test_desktop155 test_desktop154 test_resize_cursor test_compositor test_usb_console30 test_wdm153` (PE-Loader-Tests nach `python tools/build_shell54.py`). Die Host-Rasterprüfung führt ausgewählte echte Assembler-Routinen in einem GNU-as/x86-64-Testprozess aus. Sie ist kein BIOS-/VESA-/QEMU-Boot-Test. NASM, xorriso und QEMU waren hier nicht verfügbar. Siehe STAGE155_TEST_RESULTS.txt.
