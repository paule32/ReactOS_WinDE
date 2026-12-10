# Stage 26 - Window Manager (USER32-Vorstufe)

Basis: Stage 25. Die Kernel-Grafikfunktionen werden durch einen kleinen synchronen Window Manager erweitert. Zwei Testfenster liegen in einer privaten Tabelle; Handles 1 und 2 werden im normalen Betrieb nicht wiederverwendet.

![Window Manager](images/stage26-wm.svg)

## Bedienung

Im Bootmenue 2 (VESA) waehlen. Zwei ueberlappende Fenster werden gezeichnet. Linksklick bringt ein Fenster nach vorne; Ziehen an der Titelleiste verschiebt es innerhalb des Bildschirms. Ein Klick in den rechten Titelleistenbereich schliesst es. Tab wechselt zwischen vorhandenen Fenstern. Der Softwarecursor wird vor dem Neuzeichnen entfernt und danach wieder eingeblendet.

## Schnittstellen

- `wm_create`: EAX X, EBX Y, ECX Breite, EDX Hoehe, ESI vertrauenswuerdiger Titelzeiger; EAX Handle, CF Fehler.
- `wm_get`: EAX Handle; EDI interner Datensatz, CF Fehler.
- `wm_move`: EAX Handle, EBX X, ECX Y; CF Fehler.
- `wm_destroy`: EAX Handle; CF Fehler.
- `wm_hit`: EAX X, EBX Y; EAX oberstes Handle oder 0.
- `wm_paint`: Desktop und Fenster in Z-Reihenfolge zeichnen.
- `wm_input`: EDI Eingabeereignis, Aufruf im Idle-Consumer (nicht im IRQ).

## Tests

`WM SELFTEST OK` prueft Erzeugung, Hit-Test, ungueltige Position, Verschieben, Entfernen und Fokus-Rueckfall. Der Test stellt die beiden Testfenster anschliessend wieder her. `WM DESKTOP OK` wird nach dem Zeichnen im Grafikmodus ausgegeben. Der Boot-Test verlangt beide Marker im Grafikmodus und den ersten im Textmodus. Die bestehenden GFX- und Eingabetests bleiben erhalten.

```sh
python build.py --stage 26
python build_iso.py --stage 26
python regression.py --stages 26 --qemu /ucrt64/bin/qemu-system-i386.exe
```

## Grenzen

40 KiB Kernelbudget unveraendert. NASM/QEMU/xorriso in der Erstellungsumgebung nicht vorhanden; Gastlaufzeit und Groessenbudget nicht bestaetigt. Der gemeldete gruene Bildschirm in Stage 25 ist nicht reproduziert oder nachweislich behoben. Die neuen Marker helfen bei der Eingrenzung. Kein USER32.DLL-PE-Modul, keine Win32-Nachrichtenqueue, kein WndProc, keine User-Mode-Fenster, keine freie Fensteranzahl. Vollstaendiges Neuzeichnen ohne Double Buffering kann flackern. Nur private Kernel-API.
