# Stage 238 - Explorer, Icons und Fensterverwaltung

Verbindliche Basis: ReactOS_DE_Stage237.zip. Keine Aenderung der dBASE- und Amiga-Oberflaechen.

## Explorer

- Linke Auswahl und geoeffnetes Verzeichnis getrennt. Einfacher Klick markiert nur; Doppelklick aktiviert den Ordner und aktualisiert die Dateiliste. Scrollen der linken Liste aendert weder den rechten Listeninhalt noch dessen Scrollposition.
- Ring-3-Modell erzeugt beim Scrollen nur die betroffenen Zeilen; der Supervisor kopiert nur die zugehoerige Pane-Struktur und Metadaten. Unveraenderte Scrollpositionen werden nicht erneut gesendet.
- Der vorhandene RGB565-Desktoppuffer und der Front-Shadow dienen als Double Buffering. Der Explorer zeichnet den jeweiligen Listenbereich und veroeffentlicht ausschliesslich geaenderte Pixelspannen innerhalb des Dirty Rectangle. Cursorzeilen behalten die bestehende sichere Behandlung. Bei Menues, Geometrie- und Fokuskonflikten erfolgt ein regulaerer Paint.

## Icons

Beim Aufbau der ICO- und BMP-Ressourcen werden bei vollstaendig opaken Bildern zusammenhaengende rein weisse oder schwarze Randflaechen mit ausreichender Randabdeckung als transparent behandelt. Vorhandene Alpha-Masken haben Vorrang. Abgeschlossene Details innerhalb des Symbols bleiben erhalten. Transparenz wird im RGB565-Cache durch den vorhandenen Farbkey dargestellt. Originale Windows-ICO-Dateien lagen nicht vor; Tests verwenden synthetische Pixel und die vorhandenen Projektressourcen.

## Fensterverwaltung

- SHELL54: 128 Handles statt 12, 125 allgemeine wiederverwendbare Slots (4..128), drei reservierte Legacy-Slots. Slot 1 bleibt nach den Boot-Selbsttests unsichtbar/frei; Slot 2 und 3 sind fuer Legacy-Fenster reserviert.
- Fokus, Z-Order, Minimierung, Maximierung, WDM-Cycle und Panel-Dispatch auf die erweiterten Handles angepasst. WDM-Wire bleibt 68 Bytes; nur Cycle verwendet a,b,c,d,flags als 129-Bit-Maske inklusive ungenutztem Bit 0. Kernel und Userland gemeinsam neu bauen.
- Taskleiste und Alt+Tab zeigen Seiten mit bis zu 12 Eintraegen. Prozessverwaltung hat 272 Slots. Tatsaechlich gleichzeitig startbare Anwendungen haengen vom verfuegbaren Speicher ab. Legacy-Modus ohne SHELL54 bleibt bei 12 Slots.
- Compositor nutzt weiterhin wiederverwendbare Cache-Surfaces und reserviert nicht fuer jedes Fenster einen vollen Framebuffer.

## Tests

23 gezielte Hosttests erfolgreich: Explorer-Modelle, Pane-Painter, echte RGB565-Publikation mit unveraendertem rechten Bereich, Fenster-Handle 128 inklusive Wiederverwendung, Minimierung/Maximierung, WDM-Bitgrenzen, Task-Snapshot, transparente Randflaechen, Stage-237-Regressionen. PE32-Anwendungsbuild mit --pack-pe und Ring-3-Supervisor (clang) erfolgreich. Kein vollstaendiger NASM-Kernel-/ISO-Build und kein QEMU-Laufzeitnachweis in der Testumgebung; keine gemessenen FPS-Werte.

```sh
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
```
