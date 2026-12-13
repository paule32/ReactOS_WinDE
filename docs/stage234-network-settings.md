# Stage 234 · Network Settings

Basis ist ReactOS_DE_Stage233.zip. Die Änderungen betreffen das grafische
Fenster Network Settings. Die Amiga- und dBASE-Bedienung sowie das gemeinsame
Registry-Format bleiben erhalten.

## FTP-Konto anlegen und wieder öffnen

1. Im DOS Prompt der ReactOS-DE-GUI `settings` eingeben oder über
   Start → Settings → Control Panel das Fenster Network Settings öffnen.
2. FTP Server → Users → Add anklicken. Einen eindeutigen Benutzernamen und
   ein Passwort eingeben. Vor- und Nachname sind optional.
3. Ein Stern hinter der Seitenüberschrift kennzeichnet ungespeicherte Eingaben.
   Save oder F5 schreibt das gesamte Profil und kehrt zur Adapterübersicht zurück.
4. Beim Schließen über X, Alt+F4 oder das Systemmenü mit ungespeicherten
   FTP-Änderungen gibt es drei Möglichkeiten.

| Schaltfläche | Wirkung |
|---|---|
| Save (auch Enter oder F5) | Speichert alle Seiten und schließt erst nach Erfolg. |
| Discard | Verwirft die Änderungen und schließt das Fenster. |
| Back (auch Esc) | Kehrt zum Entwurf zurück. |

Cancel oder Esc im normalen FTP-Editor verwirft den Entwurf wie bisher.
Bei einem Eingabefehler, einer zwischenzeitlichen Profiländerung oder einem
Schreibfehler bleibt der Entwurf zum Prüfen geöffnet. Zum dauerhaften Speichern
wird ein beschreibbares FAT32-Laufwerk C: benötigt. Nach einem Neustart dasselbe
Image einbinden. Bereits in früheren Versionen verworfene Entwürfe sind nicht
wiederherstellbar.

Beim erneuten Öffnen liest der Editor die Registry. Users zeigt zuerst das
zuletzt angelegte noch vorhandene Konto. Previous und Next wechseln zwischen
den Konten. New password bleibt für bestehende Konten aus Sicherheitsgründen
leer. Ohne Eingabe bleibt das Passwort erhalten. Ein bereits laufender
FTP-Server übernimmt Änderungen nach seinem Neustart.

## Mausverhalten

Die Netzwerk-Schaltflächen verwenden die gemeinsame TButton-Steuerung aus
Stage 167. Beim Drücken der linken Maustaste erscheint der Button versunken.
Beim Verlassen des Rechtecks wird er sofort wieder erhaben dargestellt.
Der Klick ist damit abgebrochen, auch wenn der Zeiger vor dem Loslassen
wieder zurückkehrt. Bei gültigem Loslassen erhält nur das ursprüngliche
Bedienelement genau ein Ereignis. Auch Automatic, NAT mode und Blocked
schalten erst bei gültigem Loslassen um.

## Build und gezielte Prüfungen

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
python -m unittest -v test_desktop158 test_desktop167 test_stage233 test_stage232
```

Der x86-Hosttest prüft u. a. den letzten gültigen Pixel, die erste Position
außerhalb, die Lücken zwischen Buttons und die Anzahl der Aktionen.
Der Menütest berücksichtigt die seit Stage 215 verwendete Überschrift Format.
Der FTP-Test simuliert eine Registry mit Schreibfehlern und durchläuft
Schließen, Zurückkehren, Speichern, Verwerfen und erneutes Öffnen.
