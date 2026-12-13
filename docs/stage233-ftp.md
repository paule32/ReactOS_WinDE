# Stage 233 · FTP-Server einrichten

Basis ist ReactOS_DE_Stage232.zip. Alle drei Oberflächen bearbeiten das gleiche
FTP-Profil auf dem FAT32-Laufwerk C:. Verwende bei jedem Start dasselbe
beschreibbare Festplattenimage. Die ISO enthält keine vorkonfigurierten Konten.

| Umgebung | FTP-Einstellungen öffnen |
|---|---|
| ReactOS DE | Start → Settings → Control Panel, dann im Fenster Network Settings auf FTP Server klicken. Alternativ im DOS Prompt `settings` starten und in der Adapterübersicht F drücken. |
| AMIGA | In der Workbench den Ordner Prefs öffnen und FTP Server doppelt anklicken. Alternativ in der AmigaShell `FTPSET` eingeben. |
| dBASE | Menü = → Network → FTP Settings |

## Bedienung in GUI und AMIGA

- **Server (F1)** enthält den Steuerport und das Freigabeverzeichnis auf C:.
  Das Verzeichnis muss kurze FAT-Namen verwenden. Die Anzeige darunter gibt
  den passiven Portbereich und die Anzahl der Benutzer wieder.
- **PASV (F2)** enthält die IPv4-Adresse, den ersten und letzten Datenport,
  das Zeitlimit in Sekunden (1 bis 3600) und den NAT-Schalter. Ein Klick oder
  die Leertaste schaltet das fokussierte Kontrollfeld um. Das Standardintervall
  folgt Änderungen am Steuerport, bis ein Bereich manuell angepasst wird.
  Mindestens 32 Ports zwischen 1024 und 65535 sind nötig. Der Steuerport
  darf nicht darin liegen.
- **Users (F3)** verwaltet bis zu 64 Konten. Add oder Einfügen legt einen
  Entwurf an. Der Benutzername muss eindeutig sein und darf Buchstaben und
  Ziffern enthalten. Für neue Konten ist ein Passwort mit 1 bis 24 Zeichen
  erforderlich. Bei bestehenden Konten bedeutet ein leeres Passwortfeld,
  dass das Passwort unverändert bleibt. Blocked sperrt die Anmeldung.
  Previous bzw. Prev und Next wechseln das Konto. Zweimal Delete entfernt
  das Konto beim Speichern. Seine Dateien bleiben erhalten.
- Tab oder Enter wechselt das Feld. Pfeiltasten, Pos1, Ende, Rücktaste und
  Entf bearbeiten den Inhalt. **Save (F5)** speichert alle Seiten zusammen.
  **Cancel oder Esc** verwirft den Entwurf. Wurde das Profil in einem anderen
  Fenster gespeichert, den veralteten Entwurf schließen und neu öffnen.

## Server starten

Speichern in GUI und AMIGA startet keinen Dienst. Für den Start wird mindestens
ein Konto benötigt. Wenn FTPSRV bereits läuft, zuerst in seiner Konsole mit
`ftpsrv stop` beenden. Dann mit dem gespeicherten Profil starten und prüfen.

```text
ftpsrv /config /bg
ftpsrv status
```

Die Konsole für den Hintergrundserver geöffnet lassen. Änderungen wie Sperren
oder Passwortwechsel wirken erst nach dem Neustart von FTPSRV. Der vorhandene
dBASE-Dialog behält sein bisheriges Verhalten bei Apply bei.

Bei der QEMU-Weiterleitung 127.0.0.1:8021 auf 10.0.2.15:2121 ist der
Steuerport im Gast 2121. Für diesen Hostzugriff per PASV können NAT und
127.0.0.1 mit den weitergeleiteten Ports 2122 bis 2153 verwendet werden.
Beim direkten Zugriff über TAP im LAN NAT deaktivieren. Die explizite
PASV-Adresse gilt für das gesamte Profil. FTP überträgt Anmeldedaten im
Klartext. Den Dienst nur im vertrauenswürdigen Netz betreiben.

## Implementierung und Test

GSET.EXE und AMISHELL.EXE verwenden den gemeinsamen Editor in
`src/userland/netapps/ftp_editor233.h`. Die vorhandenen Routinen aus
`share.h` übernehmen Validierung, Konten-IDs, Verzeichnisse und
PBKDF2-HMAC-SHA256. Die Registry-Dienste aus Stage 214 speichern das
Profil in HIVESA.R32 und HIVESB.R32 unter C:\WIN32. Die beiden Fenster
erhalten nur die maskierte Anzeige. Die Programme in den drei NET-Ordnern
bleiben getrennt.

```bash
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
python -m unittest -v test_stage233 test_stage232
```

Die Build-Zielnummer 30 bleibt bestehen. Das ISO liegt unter
`dist/reactos-de-stage30.iso`. Der Hosttest verwendet GCC und eine simulierte
Registry mit echten Editor-, WDM- und Kodierungsroutinen. Für den Gasttest
ein separates FAT32-Image verwenden. Ein Konto auf der Workbench anlegen,
nach einem Kaltstart in der GUI das Zeitlimit ändern und danach in dBASE
mit `ftpsrv status` den neuen Wert prüfen.
