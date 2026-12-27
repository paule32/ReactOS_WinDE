# Stage 325 – Registry Editor

Stage 325 basiert auf Stage 324. Links stehen die Registry-Schlüssel als
aufklappbarer Baum. Rechts zeigt die Werteliste den gewählten Schlüssel
mit den Spalten **Name**, **Type** und **Data**. Die erhabenen Spaltenköpfe
verwenden denselben Rahmen und dieselbe Schrift wie die RDP-Statistik.

Der vertikale Splitter ändert die Breite beider Bereiche. Die linke Kante
von **Type** verschiebt das Ende der Spalte **Name**. An der linken Kante
von **Data** lässt sich die Breite von **Type** ändern.

| Name | Type | Data |
|---|---|---|
| (Standard) | REG_SZ | (not set), solange der Schlüssel keinen Standardwert hat |
| Beispieltext | REG_SZ | Text bis zum ersten Nullbyte |
| Beispielbytes | REG_BINARY | `00 11 AB FF` |
| Beispielzahl | REG_DWORD | `0x00000000 (0)` |

Das Mausrad scrollt jeweils in der Liste unter dem Zeiger. Mit **Tab** wechselt
der Fokus zwischen Baum und Werteliste. Im Baum öffnen und schließen die
Pfeiltasten ← und → markierte Zweige. In der Werteliste scrollen diese Tasten
den Inhalt der markierten **Data**-Zelle horizontal. Der Registry Editor
zeigt die Schlüssel und Werte schreibgeschützt an.

## Build und Prüfung

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Die Host-Tests prüfen die Typformatierung, die Baumsteuerung, den Bildlauf,
die Spaltenköpfe und die Ziehbereiche. Registry-Modell und Supervisor wurden
für IA-32 kompiliert. Der ISO-Build blieb wegen fehlendem NASM aus.
