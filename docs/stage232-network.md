# Stage 232 – Netzwerkprogramme für drei Umgebungen

Grundlage ist das vollständige Quellarchiv der Stage 231. Die hier beschriebenen
Pfade ersetzen die älteren Angaben zur Ablage der Netzwerkprogramme.

| Umgebung | Ort auf der ISO | Beispiel für den Aufruf |
| --- | --- | --- |
| ReactOS DE, DOS Prompt | `/WIN32/NET` | `D:\WIN32\NET\ROUTE.EXE PRINT` |
| dBASE, DOS Prompt (F8) | `/DBASE/NET` | `D:\DBASE\NET\ARP.EXE -a` |
| Amiga Workbench, AmigaShell | `/AMIGA/NET` | `SYS:NET/ROUTE.EXE PRINT` |

Alle drei Verzeichnisse enthalten jeweils diese elf eigenständigen PE32-Programme.

| Programm | Beispiel |
| --- | --- |
| IPCONFIG.EXE | `ipconfig /adapters` |
| PING.EXE | `ping -n 1 192.168.10.10` |
| ROUTE.EXE | `route print` |
| ARP.EXE | `arp -a` |
| TRACERT.EXE | `tracert -d 192.168.10.10` |
| NSLOOKUP.EXE | `nslookup /debug test.lan` |
| NETSTAT.EXE | `netstat -a` |
| NETDUMP.EXE | `netdump status` |
| TELNET.EXE | `telnet host 23` |
| FTP.EXE | `ftp host 2121` |
| FTPSRV.EXE | `ftpsrv status` |

Die Kurznamen funktionieren unabhängig vom aktuellen Verzeichnis mit und ohne
`.EXE`. Die AmigaShell akzeptiert auch `NET/ARP` und `/AMIGA/NET/ARP.EXE`.
Die GUI akzeptiert weiterhin den alten Befehlspfad `D:\WIN32\APPS\NET\` als
Eingabealias. Auf der ISO liegen die GUI-Netzwerkprogramme nur unter `/WIN32/NET`.
Normale Amiga-Werkzeuge wie DIR und FORMAT bleiben unter `/AMIGA/APPS`.

Für die DNS- und Clientbeispiele müssen passende Namen und Dienste im eigenen
Netz existieren. Für FTPSRV zunächst in den dBASE-FTP-Einstellungen ein gültiges
Profil speichern. Mit `ftpsrv /config /bg` startet der Dienst im Hintergrund.
`ftpsrv status` zeigt den Zustand, `ftpsrv stop` beendet ihn. Die AmigaShell
verarbeitet laufende Befehle über den Idle-Takt. Esc oder Strg+C bricht einen
Vordergrundbefehl ab. Interaktive Kennworteingaben bleiben außerhalb des
Befehlsverlaufs. Die Amiga-Varianten sind i386-PE32-Programme für die integrierte
Workbench-Simulation. Die Netzwerkeinstellungen und das FTP-Profil werden
weiterhin über die gemeinsamen Systemdienste verwaltet.

## Build und Kontrolle

```bash
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
python -m unittest -v test_stage232
```

Der normale Build ohne `--pack-pe` bleibt möglich. Das Ergebnis heißt
`dist/reactos-de-stage30.iso`. Das Boot-Layout bleibt bei Stage 30.

Die jeweiligen Programmvarianten nutzen denselben Quellcode, werden getrennt
gelinkt und besitzen unterschiedliche bevorzugte Ladeadressen und SHA-256-Werte.
Die ISO-Prüfung liest alle 33 EXE-Dateien zurück. Der Hosttest lädt jede dieser
Dateien über den ISO-Reader und PE-Loader, prüft die Benutzerseiten und gibt
den Prozess wieder frei. Im Debugcon-Protokoll steht bei einem erfolgreichen
Start der tatsächliche Pfad, beispielsweise `NET232 /AMIGA/NET/PING.EXE`.

Für die Ausrichtung der Boot-API ist der NASM-Übergang auf 32 Byte ausgerichtet.
Der Build vergleicht den ELF-Einstiegspunkt mit der tatsächlichen Einfügeadresse
des Supervisors, bevor das Boot-Image veröffentlicht wird.

Der Shell-Build schreibt keine rohen Tastendrücke mehr auf Port 0xE9.
Die bestehenden Diagnosemarkierungen der Eingabe-Selbsttests bleiben aktiv.
