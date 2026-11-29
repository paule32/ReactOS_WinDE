# Stage 30 Fix 11 - Verbindliche Boot2-Menuebasis

## Basis

Projektstand: `reactos-de-stage30-fix10.zip`. Die vom Benutzer gelieferte
`boot2.asm` ist fuer Gestaltung, Texte und Auswahlsteuerung des Bootmenues
die verbindliche Quelle. Das unveraenderte Original liegt bytegenau unter
[`src/reference/boot2.asm`](../src/reference/boot2.asm). Die tatsaechlich
assemblierte Menueimplementierung liegt in `src/include/boot2_menu.inc`.
Sie enthaelt die originalen CP437-Zeichen, Positionen, Farbattribute,
SHARE-WARE-Zeilen, RTC-Ausgabe sowie die Up-/Down-/Enter-Routinen.
`src/loader.asm` bindet diese Datei ausschliesslich ab Stage 30 ein.

## Bewusst beibehalten

- 80 x 25 VGA-Textmodus, blau/weisses Raster, gelbe Doppelrahmen,
  graue obere und untere Leiste, gruene Auswahl, SHARE WARE in fuenf Zeilen.
- Originale vier Menuebezeichnungen und Koordinaten.
- RTC-Uhr im Format HH:MM:SS bei Zeile 0, Spalte 71 (nullbasiert).
- Originale Navigation mit Pfeil hoch/runter und Enter.
- Stage 30 Fix 10: Zifferntasten 1 bis 4 als Direktwahl.

## Integration in den bestehenden Bootpfad

| Bereich | Gelieferte boot2.asm | ReactOS DE Stage 30 |
| --- | --- | --- |
| Loaderadresse | 0x0500 | 0x8000 |
| Datentraeger | BIOS EDD / INT 13h AH=42h | bestehende El-Torito-Diskettenemulation mit CHS |
| Kerneladresse | 0x80000, vier Einsprungadressen | 0x10000, ESI zeigt auf BootInfo bei 0x4000 |
| RAM-Disk | nicht vorhanden | 0x20000 |
| Native Module | nicht vorhanden | 0x40000 |
| Grafikauswahl | separate VESA-Modi | gepruefter RGB565-LFB 800x600 fuer Ziele 2-4 |
| Speicher/A20 | eigene Routinen | bestehende E820-, A20-, GDT- und PM-Uebergabe |

Die Ziele 1-4 werden wie in Fix 10 ueber BI_TARGET an den Kernel uebergeben.
Alle Kernel-, C-, FAT32-, USB-, Netzwerk-, Registry- und Desktop-Quellen
sind gegenueber Fix 10 unveraendert. Ziele 3 und 4 bleiben die bisherigen
Splash-Previews, keine vollstaendigen Simulatoren. Der C64-Pfad verwendet
weiterhin 800x600 RGB565, nicht den 640x400x8-Modus der Originaldatei.

Kleine technische Anpassungen im uebernommenen Menue: VGA-Schreibzugriffe
verwenden ES statt wiederholt DS umzuschalten; der RTC-Aufruf sichert
Register/Segmente; HLT vermeidet Busy Waiting; der erste Eintrag ist sofort
markiert (menuFlag=1 statt 5). Nach einem VESA-Fehler wird das Originalmenue
mit bisheriger Auswahl und Fehlermeldung wieder gezeichnet. Die Uhr laeuft
auch in der Fehleranzeige weiter. Der Textcursor ist im Menue verborgen.

## Bauen und starten

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Bisherige QEMU-Parameter und FAT32-Image weiterverwenden. Fuer die lokale
Host-Uhrzeit QEMU um `-rtc base=localtime` ergaenzen. Das Menue liest die
BIOS-RTC; es berechnet keine eigene Zeitzonen- oder Sommerzeitumrechnung.

## Tests

`python -m unittest discover -v`: 84 Tests, davon 83 bestanden und ein
NASM-Test mangels NASM uebersprungen. Neue Tests vergleichen die
Originaltexte und den SHA-256-Wert des Originalquellcodes, pruefen lokale
NASM-Labels einschliesslich des neuen Includes und fuehren die uebersetzten
Menueinstruktionen auf x86-64 gegen einen simulierten VGA-Textpuffer aus.
Der Hosttest prueft Rahmen, Attribute, Navigation, Direktwahl, Enter,
Uhrformat, Mitternachtswechsel, RTC-Fehler und Puffergrenzen. BIOS- und
Grafikzugriffe sowie die vier Ziel-Einspruenge sind dabei Teststubs.
Vollstaendiger NASM-/ISO-/QEMU-Build bzw. Gasttest bleibt offen.
