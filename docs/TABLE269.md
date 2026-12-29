# Project 269 · Datentyp im Table Designer

Basis ist das hochgeladene Quellarchiv von Stage 254, Project 268.

Im grafischen Project Manager (DBIDE.EXE) hat jede Zeile der Spalte **Type** eine TComboBox. Ein Klick auf das Feld oder den Pfeil öffnet die Liste. Tastaturbenutzer wechseln mit Tab vom Feldnamen in die Spalte **Type** und öffnen die Liste mit F4, Leertaste oder Enter.

- Maus, Mausrad, Pfeiltasten, Pos1 und Ende ändern die Markierung.
- Ein Klick auf einen Eintrag, Enter oder die Leertaste übernimmt die Auswahl. Tab übernimmt sie und wechselt zur Breite. Umschalt+Tab wechselt zurück zum Namen.
- Esc, F4 oder ein Klick außerhalb der Liste schließt die Auswahl ohne Änderung.
- Die Buchstaben C, N, F, D und L wählen den Typ direkt. Strg+S speichert die DBF-Datei.

| Eintrag | DBF-Kennung | Breite nach Typwechsel |
| --- | --- | ---: |
| Character | C | 32 |
| Numeric | N | 10 |
| Float | F | 10 |
| Date | D | 8 |
| Logical | L | 1 |

Bei einem Typwechsel werden die Nachkommastellen auf null gesetzt. Wird derselbe Typ erneut gewählt, bleiben die eingestellte Breite und die Nachkommastellen erhalten. Bei vorhandenen Datensätzen bleibt die Typauswahl gesperrt. Der Designer erlaubt dann nur das Umbenennen der Felder.

Die dBASE-Textumgebung und das DBF-Dateiformat bleiben unverändert.

## Test

Im Ordner reactos-de mit Linux und GCC ausführen.

```sh
python3 -m unittest -v tests.test_stage269
```

Der Test steuert den Project Manager über seine Panel-Ereignisse und prüft die gezeichnete Liste, die Trefferflächen, Maus- und Tastaturbedienung, das kleinste Designerfenster, das erneute Laden der gespeicherten DBF sowie die Sperre bei vorhandenen Datensätzen.
