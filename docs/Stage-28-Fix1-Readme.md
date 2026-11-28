# Stage 28 Fix 1 - Windows-95-Stil und gepufferter Desktop

Basis: `reactos-de-stage28.zip`. Der Anwender hat gemeldet, dass die vorherige Version ohne Compilerfehler gebaut wird und der Desktop den gruenen Bildschirm ersetzt. Die neue Fassung ist noch nicht im Gast bestaetigt. Stage 29 (Explorer) bleibt ein eigener spaeterer Schritt.

![Compositor](images/stage28-compositor.svg)

## Cursor und klassische Oberflaeche

- 10 x 14 Pixel statt 8 x 12, 1 Pixel schwarze Aussenkontur, gelbgruene Fuellung (#9ACD32 / RGB565 0x9E66), transparenter Rest. Der Hintergrundspeicher fasst 280 Bytes. Die Mausposition bleibt an den Bildschirmgrenzen geklemmt; logische und gezeichnete Position sind getrennt.
- Desktop #008080 / 0x0410 (klassisches Windows-95-Tuerkis; Stage 28 hatte diesen Wert bereits). Helle Testhintergruende werden nicht fuer den neuen Desktop benutzt.
- Fenster- und Taskleistenflaechen #C0C0C0 / 0xC618, aktive Titelleiste #000080 / 0x0010, inaktive Titelleiste #808080 / 0x8410. Zweistufige erhabene/versenkte Rahmen mit Licht- und Schattenkanten. Fenster 1 hat einen weissen versenkten Clientbereich, Fenster 2 eine graue Dialogflaeche. Taskbutton und Startbutton sind bei aktiver Auswahl versenkt. Die Checkbox hat ein weisses versenktes Quadrat und eine gezeichnete Markierung.
- Kein pixelgenauer Nachbau von Windows 95: der bisherige 5x7-Testfont, feste Fenster und fehlende native Win32-Controls bleiben bestehen.

## Compositor

Die bisherige Funktion `wm_paint` hat den sichtbaren VESA-Framebuffer zuerst geloescht und dann alle Fenster nacheinander gezeichnet. Jetzt werden die Grafiken im supervisor-only RAM zusammengesetzt. `comp_element_begin` und `comp_element_end` waehlen einen lokalen, gepackten RGB565-Zeichenpuffer und kopieren dessen fertigen Inhalt in die uebergeordnete Surface. Die Transaktionen duerfen nicht verschachtelt werden. Die drei bestehenden Dialog-Controls haben eigene feste Slots, ebenso die Fenster-Titelleisten, Schliessen-Schaltflaechen, Beschriftungen, Taskleiste, Startbutton, Taskbuttons, Menue und Menuezeilen, Status und Desktopbeschriftung.

`comp_window` speichert beide Fenster in lokalen Surfaces und verwendet sie beim Verschieben erneut. Nur Fokus- oder Dialogzustandsaenderungen fuehren zum erneuten Zeichnen der betreffenden Fenster. Alle Fenster und Shell-Elemente werden in Z-Order auf `COMP_DESK` zusammengesetzt. `COMP_SHADOW` enthaelt die zuletzt veroeffentlichten Pixel ohne Cursor. `comp_present` vergleicht die RAM-Zeilen und uebertraegt nur geaenderte Zeilen in den sichtbaren VESA-Framebuffer unter Beruecksichtigung des Hardware-Pitches. Die alte Cursorposition wird erst vor dem ersten sichtbaren Schreibzugriff entfernt; nach der Veroeffentlichung wird der Cursor an der aktuellen Position gezeichnet. Unveraenderte Frames ohne Cursorbewegung beruehren den sichtbaren Framebuffer nicht.

`input_idle` verarbeitet bis zu 32 Ereignisse pro Durchlauf. `wm_input` setzt nur ein Dirty-Flag. Der Desktop wird einmal am Ende des Eingabebatches zusammengesetzt; rein bewegte Mauszeiger loesen keinen Desktop-Neuaufbau aus. Positionen ohne Aenderung werden beim Ziehen ignoriert.

## Speicher

Der Kernel bleibt bei 48 KiB. Der Compositor reserviert 1024 physische PMM-Seiten und bildet sie in einem 4-MiB-Bereich ab. Zusaetzlich ist eine Seitentabelle erforderlich. Der alte Heap (64 KiB) wird nicht fuer die Surfaces benutzt. Die Buffers sind nicht Teil des Kernelabbilds und werden nur im Grafikmodus zugeordnet. Zuordnungsfehler werden mit `COMPOSITOR INIT ERROR` gemeldet. Die erfolgreiche Zuordnung bleibt bis zum Neustart bestehen; es gibt noch keine dynamische Surface-Freigabe.

| Virtuelle Adresse | Puffer | Groesse/Slot |
|---|---|---:|
| 0x54000000 | Zentraler Desktop-Kompositionspuffer | 960000 Byte |
| 0x54100000 | Letzter veroeffentlichter Frame (Shadow) | 960000 Byte |
| 0x54200000 | Window 1 | 512 KiB |
| 0x54280000 | Window 2 | 512 KiB |
| 0x54300000 | Control-Slots und weitere UI-Surfaces | innerhalb der letzten 1 MiB |

Die aktuellen Fenster benoetigen 197600 bzw. 252000 Byte. `wm_create` prueft die 512-KiB-Grenze. Die Element-Slots sind vertrauenswuerdige feste Definitionen, keine allgemeine Surface-Allokator-API. Neue Controls oder Icons benoetigen eine erweiterte Slotverwaltung und Clipping. Der VESA-Framebuffer ist weiterhin der einzige Hardware-Frontbuffer; kein VSync und kein Hardware-Page-Flipping. Tearing ist weiterhin moeglich.

## Test

```
python build.py --stage 28
python build_iso.py --stage 28
python regression.py --stages 28 --qemu /ucrt64/bin/qemu-system-i386.exe
```

Grafikmodus (Taste 2) erwartet nach den bisherigen Tests `COMPOSITOR INIT OK`, `COMPOSITOR SELFTEST OK`, `WM DESKTOP OK` und `SHELL DESKTOP OK`. Der Compositor-Selbsttest prueft die Desktopfarbe in RAM und Framebuffer, keine Zeilenschreibzugriffe bei unveraendertem Frame, Wiederverwendung der Fenstersurfaces beim Verschieben und die aktive Titelleistenfarbe nach Wiederherstellung der Position. Der Cursor-Test prueft schwarze Kontur, gelbgruene Fuellung und Wiederherstellung des Hintergrunds. Der Textmodus bleibt unveraendert und benoetigt keine Compositor-Puffer.

19 Python-Hosttests sind bestanden, darunter zwei statische neue Tests fuer Masken und Puffergrenzen. NASM, QEMU und xorriso fehlen in der Entwicklungsumgebung; der neue Kernelbuild, die neuen Gasttests und die wahrgenommene Reduktion des Flackerns sind noch nicht verifiziert. Die frueheren Stage-Buildziele bleiben erhalten.
