# Stage 236 - Network Settings: Close

Verbindliche Basis: `ReactOS_DE_Stage235.zip`. Nur die grafische
Network-Settings-Anwendung und ihre Schliesslogik wurden angepasst.
Die dBASE- und Amiga-Umgebungen sowie das Registry-Format bleiben erhalten.

## Verhalten

Das Schliessen ueber das X in der Titelleiste, Systemmenue Close oder
Alt+F4 benutzt weiterhin den gemeinsamen `ed_close158`-Handler.

- Ohne ungespeicherte FTP-Aenderungen: sofort schliessen.
- Mit ungespeicherten FTP-Aenderungen: genau eine Save/Discard/Back-Abfrage.
- Save (Enter/F5): nach erfolgreicher Registry-Speicherung schliessen.
- Discard: Entwurf verwerfen und schliessen, ohne die Registry zu schreiben.
- Back (Esc): zum Entwurf zurueckkehren, ohne das Fenster zu schliessen.
- Bei fehlgeschlagener Speicherung bleibt die Abfrage mit der konkreten
  Fehlermeldung sichtbar. Erneut Save versuchen, Back zum Korrigieren oder
  Discard zum Schliessen verwenden. Kein stiller Verlust von Einstellungen.

Der normale Save-Button innerhalb der FTP-Seiten bleibt unveraendert:
Er speichert und kehrt zur Adapteruebersicht zurueck. Das gilt nicht fuer
Save in der Schliessabfrage.

`settings159.c` sendet nach Abschluss den Zustand `NET_CLOSED234` (4) und
loescht den Schliessstatus und den Entwurf. Nachfolgende Eingaben koennen
keinen neuen Editor aus dem abgeschlossenen Zustand oeffnen. Erst eine
neue Initialisierung (op 0) startet die Anwendung wieder. `panel159.asm`
behandelt 4 als terminalen Zustand und zerstoert das Fenster ueber
`wm_destroy`, einschliesslich Freigabe des privaten Ring-3-Prozesses.

## Build

```bash
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
```

Der Kernel meldet `REACTOS DE STAGE 236`. Die Build-Target-Nummer bleibt 30.
Zum dauerhaften Speichern wird weiterhin ein beschreibbares C: benoetigt.

## Tests

```bash
python -m unittest -v test_stage236 test_stage233 test_desktop158 test_desktop167 test_stage221
```

8 Tests erfolgreich. Der GSET-Hosttest prueft u.a. Validierungsfehler,
Schreibfehler, Save-Wiederholung, Back, Discard und erneutes Oeffnen.
Der x86-Hosttest nutzt die echten Close-, TButton-, wm_destroy- und
Panel-Release-Instruktionen; der PE-Aufruf selbst wird dort simuliert.
GSET.EXE wurde ausserdem mit Clang/LLD als PE32 gebaut und gepackt.
Die Wiederherstellung von .text und .data wurde mit dem echten C-Loader
bei Originalbasis und verschobener Basis bytegenau geprueft.

Der aeltere Test `test_build160_fix1.GuiWiring160.test_window2_controls_on_packed_surface`
endet mit Host-Fall 161 sowohl in der unveraenderten Basis Stage 235 als
auch in Stage 236. Er wurde nicht im Rahmen dieses Fixes veraendert.
Der umfassende Cabinet-Testlauf wurde wegen des Zeitlimits nicht
abgeschlossen. Ein vollstaendiger NASM-Kernelbuild und ein QEMU-Gasttest
konnten in dieser Umgebung nicht durchgefuehrt werden; die endgueltige
Pruefung des gemeldeten Gastfehlers steht daher noch aus.
