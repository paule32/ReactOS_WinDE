# Stage 27 - Dialoge und Controls

Basis: Stage 26. Ein privates, statisches Dialogtemplate erweitert Fenster 2 um eine Beschriftung, einen OK-Button und eine Checkbox. Die Vorlage ist keine Windows-RT_DIALOG-Ressource und wird nicht aus PE-Dateien geladen.

![Dialogarchitektur](images/stage27-dialog.svg)

Im VESA-Modus (Bootmenue 2) auf OK klicken: BUTTON CLICKED! erscheint. Die Checkbox ENABLE DESKTOP wechselt zwischen O und X. Sie demonstriert einen Zustand, schaltet aber noch keinen Desktop-Dienst. Fenster bleiben verschiebbar und schliessbar.

## Schnittstellen

`dlg_template`: drei 28-Byte-Datensaetze (ID, Typ, X, Y, Breite, Hoehe, Textzeiger), Koordinaten relativ zum Fensterursprung. Typ 1 STATIC, 2 BUTTON, 3 CHECKBOX. `dlg_hit` (EAX=X, EBX=Y) liefert eine anklickbare Control-ID oder 0. `dlg_post` stellt WM_COMMAND/ID in eine FIFO mit acht Slots (sieben nutzbar); CF meldet Fehler. `dlg_pop` liefert ID oder CF bei leerer Queue. `dlg_dispatch` verarbeitet alle ausstehenden Befehle. `dlg_draw` zeichnet Fenster-2-Controls innerhalb der Z-Order. Aufrufe nur im Boot/Idle-Kontext, keine IRQ-Produzenten.

## Tests

`DIALOG SELFTEST OK` prueft Hit-Testing, Button, Checkbox, leere und volle FIFO sowie ungueltige ID. Danach werden Testzustaende zurueckgesetzt. Der Boot-Test verlangt den Marker in beiden Modi; echte Mausklicks auf Controls sind noch manuell zu testen.

```sh
python build.py --stage 27
python build_iso.py --stage 27
python regression.py --stages 27 --qemu /ucrt64/bin/qemu-system-i386.exe
```

## Grenzen

40 KiB Kernelbudget unveraendert. NASM, QEMU, xorriso fehlen in der Erstellungsumgebung. Gastlaufzeit und Groessenbudget nicht bestaetigt. Gruener Bildschirm aus Stage 25 bleibt ungeklaert. Kein PE-Ressourcenparser, EDIT/LISTBOX/COMBOBOX, modale Dialoge, USER32.DLL oder User-Mode-WndProc. Private Vorlage und Kernel-Nachrichtenqueue sind eine Vorstufe.
