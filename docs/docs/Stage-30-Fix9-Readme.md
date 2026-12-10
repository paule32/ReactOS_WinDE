# Stage 30 Fix 9 - Bootloader-Menue mit Cursor-Tasten und Zielauswahl

## Ziel

Fix 9 erweitert den Stage-30-Bootpfad um ein interaktives Textmodus-Menue, das sich am gelieferten dBASE-2026-Screenshot orientiert. Die Auswahl erfolgt ueber **Pfeil hoch/runter** und **Enter**; die lokale Uhrzeit wird oben rechts laufend aktualisiert.

## Menuepunkte

1. **Start dBase 2026 Text-Mode 80x25**  
   Startet den Kernel im Textmodus und zeigt einen Turbo-Vision-aehnlichen Hintergrund mit Menuezeile, Statuszeile sowie blau/gelbem Farbschema.
2. **Start dBase 2026 Graphics-Mode 800x600**  
   Startet den vorhandenen Desktop wie bisher im Grafikmodus.
3. **Start Commodore C-64 Simulator**  
   Startet den Grafikmodus und zeigt einen C64-inspirierten Startbildschirm.
4. **Start Commodore AMIGA 500 Simulator**  
   Startet den Grafikmodus und zeigt einen Amiga-500-inspirierten Startbildschirm.

Die Zifferntasten **1..4** bleiben als Direktwahl zusaetzlich erhalten.

## Technische Aenderungen

### `src/include/bootinfo.inc`

- `BI_SIZE` von 40 auf 44 Byte vergroessert.
- Neues Feld `BI_TARGET` bei Offset 40.
- Neue Zielkonstanten:
  - `BOOT_TARGET_TEXTUI`
  - `BOOT_TARGET_DESKTOP`
  - `BOOT_TARGET_C64`
  - `BOOT_TARGET_AMIGA`

### `src/loader.asm`

- Neues textbasiertes Bootmenue direkt im Loader.
- VGA-Textmodus-Zeichenroutinen fuer:
  - Bildschirm loeschen
  - Boxen fuellen
  - Texte an Positionen ausgeben
  - Uhranzeige aktualisieren
- Auswahlverwaltung mit Up/Down/Enter.
- VESA-Initialisierung fuer die Ziele 2 bis 4.
- Rueckfall mit Fehlhinweis, falls 800x600x16 nicht verfuegbar ist.
- Weitergabe des gewaehlten Ziels an den Kernel ueber `BI_TARGET`.

### `src/kernel/kernel.asm`

- Validierung und Defaulting von `BI_TARGET`.
- Textmodus-Ziel 1 rendert eine eigene Turbo-Vision-aehnliche Oberflaeche.
- Grafikziele 3 und 4 zeichnen eigene Splash-/Preview-Bilder.
- Das bisherige Desktop-Bootverhalten bleibt fuer Ziel 2 erhalten.
- Die fortlaufenden Text-Debug-Updates im Idle-Pfad werden fuer das neue Textziel unterdrueckt, damit die dargestellte Oberflaeche stabil stehen bleibt.

## Hinweise / aktueller Stand

- Die Grafikziele 3 und 4 sind **Preview-/Splash-Darstellungen**, keine vollstaendigen Emulatoren.
- In dieser Arbeitsumgebung wurde **kein NASM- oder QEMU-Gasttest** ausgefuehrt, da die benoetigten Werkzeuge hier nicht installiert sind.
- Vorhandene Stage-30-Fix-8-Funktionalitaet (schwarzer Bildschirm bis zur ersten fertigen Desktop-Komposition) bleibt fuer den Desktoppfad erhalten.
