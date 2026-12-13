# Stage 231 – IPv4 mit zwei Netzwerkkarten

Die Basis ist `ReactOS_DE_Stage230.zip`. Die Versionsanzeige lautet Stage 231.
Das Build-Ziel für das bestehende Boot-Layout bleibt Stage 30.

## Bauen

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Für das mitgelieferte ISO wurde zusätzlich `--pack-pe` verwendet.

```bash
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
```

Das Ergebnis liegt in `dist/reactos-de-stage30.iso`. Kernel, native Netzwerkdienste,
`NETWORK.KMOD`, DLLs und Programme zusammen aktualisieren. Die interne Schnittstelle
für den Zustand der Netzwerkkarten hat Version 8. Das Packen von `.text` und
initialisiertem `.data` aus Stage 230 bleibt erhalten.

## NAT und TAP unter QEMU

Die funktionierende Windows-Netzwerkbrücke und die zwei eindeutigen MAC-Adressen
beibehalten. Die erste RTL8139 kann weiterhin QEMU-User-Networking mit
`FTP_FORWARD_1` verwenden. Die zweite RTL8139 nutzt das vorhandene TAP-Interface.
Die `hostfwd`-Regeln für ein zweites User-Netz entfallen bei TAP.

| Karte | Beispiel im Gast | Standardgateway | MAC-Adresse |
| --- | --- | --- | --- |
| 0, NAT | 10.0.2.15/24 per DHCP | 10.0.2.2 | 52:54:00:12:34:56 |
| 1, TAP | freie IP aus 192.168.10.0/24 | 0.0.0.0 | 52:54:00:12:34:57 |

Die Nummern mit `IPCONFIG /ADAPTERS` kontrollieren. Für den ersten Test im
grafischen **DOS Prompt** genügen diese Befehle, wenn beide Karten bereits
Adressen aus den passenden Netzen haben.

```text
ipconfig /adapters
route print
ping -n 1 192.168.10.10
ping -n 1 10.0.2.2
arp -a
tracert -d 192.168.10.10
```

Die Zieladresse 192.168.10.10 gehört dem anderen Rechner. Für die TAP-Karte
bei Bedarf eine eigene freie, für den Gast reservierte Adresse einsetzen.
Das folgende Beispiel gilt nur bei freier 192.168.10.50 und einer /24-Maske.

```text
ipconfig /adapter 1
ipconfig /static 192.168.10.50 255.255.255.0 0.0.0.0 0.0.0.0
ipconfig /adapter 0
route print
```

Damit bleibt das Gateway des NAT-Netzes aktiv. Die direkte LAN-Route entsteht
automatisch. Wird auf beiden Karten DHCP verwendet, gewinnt das zuerst
übernommene Standardgateway. Das andere bleibt als Reserve verfügbar.
`IPCONFIG /RENEW` schaltet die ausgewählte Karte auf DHCP.
`IPCONFIG /DNS dhcp` entfernt eine manuell gesetzte DNS-Übersteuerung.

## Routen und DNS

Die Adapternummer bestimmt die Karte für Einstellungen. Für neue ausgehende
IPv4-Verbindungen prüft der Stack zuerst eigene Zieladressen, anschließend
direkte Netze und statische Routen nach längstem passendem Präfix. Bei
gleicher Präfixlänge hat die ausgewählte Karte Vorrang. Für andere Ziele
gilt das einzige aktive Standardgateway. Wenn die aktive Karte ihren
gebundenen Zustand verliert, kann ein zurückgestelltes DHCP-Gateway übernehmen.
Es gibt keine laufende Prüfung der Erreichbarkeit entfernter Router.
Bestehende TCP-Verbindungen und UDP-Endpunkte bleiben an ihre Karte gebunden.
Die Funktion wählt den Ausgang für lokale Anwendungen. Sie leitet keine
Pakete fremder Rechner zwischen den Netzen weiter.

`ROUTE.EXE`, `ARP.EXE`, `TRACERT.EXE` und `NSLOOKUP.EXE` laufen als eigene
Ring-3-Programme im grafischen DOS Prompt aus `/WIN32/APPS/NET`. Die
dBASE-Varianten bleiben unter `/DBASE` verfügbar.

| Befehl | Wirkung |
| --- | --- |
| `route print` | Direkte Netze, Standardgateway und statische Routen beider Karten anzeigen |
| `route add 172.16.0.0 255.255.0.0 192.168.10.1` | Beispiel für eine zusätzliche Route auf der gewählten Karte, falls .1 tatsächlich dieses Netz routet |
| `route delete 172.16.0.0 255.255.0.0` | Diese statische Route löschen |
| `arp -a` | Nachbarn beider Karten mit MAC und Restlaufzeit anzeigen |
| `arp -d *` | ARP-Cache der gewählten Karte leeren |
| `tracert -d 192.168.10.10` | ICMP mit ansteigender TTL bis maximal 30 Hops |
| `ipconfig /dns` | DNS der gewählten Karte prüfen |
| `nslookup /debug test.lan 192.168.10.10` | Beispiel mit explizitem DNS-Server, sofern dort ein DNS-Dienst für test.lan läuft |
| `nslookup /tcp test.lan` | DNS über TCP mit dem konfigurierten Server testen |

DNS bevorzugt die Server der ausgewählten Karte, bei fehlender Konfiguration
die einer anderen gebundenen Karte. Der Weg zum DNS-Server wird für jeden
Versuch separat ermittelt. Ein DNS-Server im LAN kann so auch bei ausgewählter
NAT-Karte angesprochen werden.

Für eigene PE32-Programme bietet `WS2_32.DLL` die projektspezifischen Aufrufe
`RedeUdpOpen(peer, port, local)`, `RedeUdpSend`, `RedeUdpRecv` und `RedeUdpClose`.
Die IPv4-Adresse wird wie bei den vorhandenen Rede-Funktionen als Zahl übergeben.
Lokaler Port 0 wählt einen freien Port. Die Aufrufe arbeiten nicht blockierend
mit bis zu 512 Byte pro Datagramm. Bei `N70_AGAIN` später erneut versuchen.
Ein Handle gilt für einen Prozess und genau eine Gegenstelle.

## Registry und Neustart

Ein beschreibbares FAT32-Systemlaufwerk C: wird für dauerhafte Einstellungen
benötigt. Vorhandene Datenträger müssen dafür nicht neu formatiert werden.
`Saved to registry.` bestätigt die Speicherung. Bei fehlendem Schreibzugriff
gelten Änderungen nur in der laufenden Sitzung.

Gespeichert werden die ausgewählte MAC-Adresse, DHCP oder statisches IPv4,
Maske, Gateway, DNS-Server und bis zu acht statische Routen pro Karte. Die
Werte liegen unter `HKEY_CURRENT_USER\\SOFTWARE` als `NetSelected` und
`Net<MAC>A`, `Net<MAC>B`, `Net<MAC>C` in den vorhandenen alternierenden
Dateien `C:\\WIN32\\HIVESA.R32` und `C:\\WIN32\\HIVESB.R32`. Beim Start werden
Profile den MAC-Adressen zugeordnet. DHCP-Leases, ARP- und DNS-Cache,
offene Verbindungen und ein temporäres `/RELEASE` werden nicht gespeichert.
Routen werden gegen das aktuelle Netz geprüft. Ein aktiver FTP-Server
kann Konfigurationsänderungen sperren.

## Prüfung

```bash
python -m unittest -v test_stage231 test_network127 test_network_ui121 test_network105 test_dns113 test_network30 test_network92 test_ipconfig170 test_build160_fix2 test_stage214.Stage214.test_unified_registry test_storage115 test_ftp117 test_ftp122
```

Die neuen Hosttests nutzen den Netzwerkdienst, die Ring-3-Schnittstelle
und ein FAT32-Testlaufwerk im RAM. Sie prüfen unter anderem vertauschte
PCI-Reihenfolge, Gateway-Wechsel, Schreibschutz, UDP-Handles sowie den
Versand von DNS über UDP und TCP. Die ISO-Ladetests berücksichtigen auch
gepackte DLLs und verwenden den vorhandenen CABINET-Entpacker.

Im QEMU-Test unter Linux liefen zwei RTL8139 mit 128 MiB RAM. Das zweite
Netz wurde lokal simuliert. Ein eigener Testdienst beantwortete ARP, ICMP
und DNS für test.lan auf 192.168.10.10. Nach Kaltstart mit derselben FAT32-Platte
funktionierten die gespeicherte Route, die DNS-Abfrage, Ping per Name und IP,
Tracert sowie der Ping zum NAT-Gateway. Die echte Windows-11-TAP-Brücke und
externe DNS-Auflösung sind damit nicht geprüft.

Der zusätzliche historische Desktop-Test
`test_desktop169.Stage169.test_dirty_rectangle` scheitert im vorgeschalteten
Menütest mit Fall 89 auch bei unveränderter Stage 230.
