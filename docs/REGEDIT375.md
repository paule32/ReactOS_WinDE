# Stage 326 – Registry-Werte bearbeiten

Stage 326 basiert auf Stage 325. Ein Doppelklick auf einen Wert in der
rechten Liste öffnet den passenden Bearbeitungsdialog. Der markierte
Wert lässt sich auch mit **Enter** öffnen.

| Typ | Eingabe |
|---|---|
| REG_SZ | Bis zu 63 ASCII-Zeichen. Der Editor ergänzt den Nullterminator. |
| REG_BINARY | Bis zu 64 Hex-Bytes, etwa `00 11 FF`. Eine leere Eingabe speichert null Bytes. |
| REG_DWORD | Hexadezimal oder dezimal, mit Umschaltung zwischen beiden Darstellungen. |

Ein ungesetzter **(Standard)**-Eintrag lässt sich als tatsächlicher,
unbenannter REG_SZ-Wert speichern. Im Dialog speichert **OK** oder
**Enter**. **Abbrechen** oder **Esc** verwirft den Entwurf. Mit **Strg+A**
lässt sich das gesamte Eingabefeld markieren.

Der Registry Editor schreibt in `HIVESA.R32` und `HIVESB.R32` auf dem
beschreibbaren Gastlaufwerk. Der Wert wird in der Liste aktualisiert,
sobald der Supervisor mindestens eine gültige Hive-Kopie geschrieben und
zurückgelesen hat. Wenn die zweite Kopie ausfällt, zeigt der Editor das
in der Statuszeile an. Bei ungültiger Eingabe, einem veralteten Entwurf
oder einem fehlgeschlagenen Schreibvorgang bleibt der Dialog geöffnet.

Die Host-Tests prüfen die Dialogbedienung und laden gespeicherte Werte
über ein neu eingehängtes FAT32-Volume. Der vollständige ISO-Build und
der Gasttest in QEMU stehen wegen fehlendem NASM aus.
