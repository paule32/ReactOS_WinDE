# Stage 92 - Netzwerkdiagnose und ICMP-Korrektheit

Basis: `ReactOS_WinDE_stage91_kmod.zip`. Die physische Bootlayout-Version
bleibt Stage 30; Stage 92 ist die Entwicklungsstufe der Quellen.

## Problem und Abgrenzung

Gemeldet: Loopback funktioniert, IPCONFIG meldet einen nicht verfuegbaren
RTL8139, externe Ziele 192.168.1.1 / 192.168.2.2 liefern scheinbare Erfolge.
Die alte Winsock-Bruecke interpretierte ein mit Null initialisiertes
Resultat als Erfolg, falls der Transport Erfolg meldete, ohne die
Antwortstruktur auszufuellen. Dieser Fehlerfall ist im Hosttest reproduzierbar.
Die exakte Ursache auf dem gemeldeten QEMU-Gast ist ohne Gastprotokoll und
Gasttest noch nicht bewiesen.

## Korrekturen

- `src/userland/shell32/net70.h`: Erweiterung des bestehenden Requests ohne
  Aenderung der Strukturlaenge. Die beiden bisher reservierten Bytes dienen
  als Antwortquittung (N92_ACK0/N92_ACK1); PING_POLL liefert SENT, REPLY,
  LOCAL und die Zieladresse. INFO enthaelt Adapterstatus und Diagnosezaehler.
- `src/userland/ws2_32/ws2_32.c`: Resultat standardmaessig Fehler, fehlende
  Quittung bzw. Trapfehler ablehnen, Peer und TTL pruefen, nur quittierte
  Echo Replies akzeptieren. `RedePingPollEx` ergaenzt die vorhandene API;
  `RedePingPoll` bleibt als Wrapper erhalten. Lokale Erfolge ausserhalb
  127.0.0.1 erfordern die aktuelle eigene konfigurierte IPv4-Adresse.
- `src/native/network/net70.c`: getrennte Start-, Sende- und Antwortphase,
  kein externer Erfolg ohne `net_ping_result_for`, kein Erfolg bei leerem
  Poll. Lokale Antworten werden explizit gekennzeichnet.
- `src/native/network/network.c`: nur passende, innerhalb der Antwortfrist
  empfangene Echo Replies werden gezaehlt. Pruefung von IPv4/ICMP-Pruefsumme,
  Ziel und Quelle, Echo-ID, Sequenznummer, Zeitstempel und Nutzdaten bleibt
  bestehen. Doppelte und verspaetete Antworten werden abgelehnt.
- `src/userland/netapps/ping70.c`: Sendeversuche und angenommene Sendungen
  getrennt; keine Null-Prozent-Verlustmeldung bei null Sendungen; ungueltige
  numerische Adressen, ARP-Timeout, Sendefehler, ICMP-Timeout und Linkverlust
  unterscheiden; lokale Antworten markieren. Die Recovery-Konsole bleibt
  erhalten, nutzt denselben validierenden ICMP-Kern und Peer-Abgleich.
- `src/drivers/network/pci92.c`: alle 256 PCI-Busse, 32 Slots und die
  deklarierten Multifunktionsfunktionen, keine BAR-Probe durch Schreiben.
  RTL8139 (10EC:8139) und gueltigen 16-Bit-I/O-BAR getrennt erkennen.
- `src/native/network/net_kernel.c`: Initialisierungs-/DMA-/BAR-/Laufzeit-
  status bleibt auch bei abgeschaltetem Adapter abfragbar; PCI BDF, BAR,
  Treiberfehler und Ethernet-/ICMP-Zaehler in INFO. Die vorhandene physische
  DMA-Region 0x180000..0x18ffff bleibt unterhalb des PMM-Allokationsbereichs
  reserviert und wird gegen E820 geprueft. Keine dynamische DMA-Allokation.
- `IPCONFIG /ALL`: Loopback 127.0.0.1/8, Ethernet-Status, DHCP, MAC, IP,
  Subnetz, Gateway, DNS, Backend, PCI-BDF, BAR und Zaehler. Bei fehlender
  Netzwerkkarte bleibt Loopback sichtbar. NETSTAT prueft ebenfalls die
  Rueckgabequittung fuer die Geraeteabfrage.

## Dynamischer Netzwerkstack

`network.kmod` bleibt ein echtes PE32/i386-Modul mit `.kmod`-Metadaten.
Der neue native Export NT92 (Magic 0x3239544e, Offset 0xac/0xb0) bindet
`net_service91` Version 2. Die bestehende Service-ABI und die Groesse des
persistenten net_state werden geprueft. Der Supervisor registriert das
SHA-256-gepruefte Modul vom ISO, laedt es wenn moeglich und haelt einen
Broker-Pin, solange native Tick/Input/Request-Aufrufe auf das Modul zeigen.
Die NIC, DMA, der Treiber und der persistente Netzwerkzustand bleiben im
nativen Kernel. DHCP, ARP und Zaehler bleiben beim Wechsel erhalten.
Kooperative Ping-/DNS-/TCP-Auftraege werden beim Wechsel zurueckgesetzt.

`modunload network.kmod` trennt zuerst den Dienst und gibt danach den Pin
frei. Bei weiteren Modulreferenzen oder fehlgeschlagenem Entladen wird der
noch laufende Dienst wieder angebunden. `modload network.kmod` bindet ihn
wieder ein. Der native Code ist der Rueckfallpfad. Die Modulkommandos sind
waehrend eines aktiven Netzwerkprogramms gesperrt.

Debugport-Meldungen: `NET92 NETWORK.KMOD ACTIVE`, `NET92 STATIC FALLBACK`.
IPCONFIG /ALL zeigt das tatsaechlich ausgewaehlte Stack-Backend.

## Build

Kernel, Bootimage, PING.EXE, IPCONFIG.EXE, NETSTAT.EXE, WS2_32.DLL und
network.kmod muessen aus demselben Stand stammen. Kein einzelnes neues
EXE in ein altes ISO kopieren. Die bestehenden SHA-256-Manifeste werden
beim Build aktualisiert. Der Parameter --stage 30 bezeichnet weiterhin
nur das bestehende Bootlayout.

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30 --output dist/reactos-de-stage92.iso
```

In der vorhandenen QEMU-Kommandozeile genau einen RTL8139-Adapter vorsehen:

```sh
-netdev user,id=net0 -device rtl8139,netdev=net0 -debugcon file:network.log
```

Bei QEMU User-Networking ist die Gastkonfiguration typischerweise
10.0.2.15/24, Gateway 10.0.2.2 und DNS 10.0.2.3. Das physische FRITZ!Box-
Netz 192.168.10.0/24 bleibt davon getrennt. Keine hart codierte Gast-IP,
kein hart codiertes Fritzbox-Gateway und keine simulierten externen Replies.

## Gasttest nach neuem ISO-Build

```
ipconfig /all
modinfo network.kmod
ping -n 1 127.0.0.1
ping -n 1 192.168.10.1
ping -n 1 192.168.1.1
ping -n 1 192.168.2.2
ping -n 1 192.0.2.123
ping 999.999.999.999
```

Ohne Ethernet: Loopback erfolgreich und (local), externe Adressen melden
Offline und null gesendete Pakete, Verlust n/a. Mit Ethernet: echte
Antwort oder Timeout. Externe Adressen werden nicht allein aufgrund ihrer
Subnetzzugehoerigkeit als unerreichbar betrachtet; ein Gateway kann routen.
Sent / TX queued bedeutet vom Sendepfad angenommene ICMP-/Ethernet-Sendung,
nicht separat verifizierte physische TX-Completion. Empfangen bedeutet
validierte Antwort. Loopback und eigene IP sind lokale Antworten, keine
Ethernet-Frames.

Beispiel ohne Adapter (Ring-3 PING):

```
Pinging 192.168.1.1 with 32 bytes of data:
Network adapter not ready (DHCP required).
Attempts = 1, Not sent = 1
Packets: Sent = 0, Received = 0, Lost = n/a (no packets sent)
```

## Verifikation und offene Grenzen

Siehe `STAGE92_TEST_RESULTS.txt`. Host-Tests benutzen echte C-Funktionen
von PING/IPCONFIG, WS2_32, dem Netzwerkstack und dem Dispatcher, aber
simulierte Trap- und Ethernet-/PCI-Schnittstellen. Kein echter
RTL8139-DMA-/QEMU-Gasttest. PE32-Dateien und native ELF32-Module wurden
gebaut, die Supervisor-Varianten gelinkt. NASM, QEMU und xorriso fehlen
in der Buildumgebung; deshalb kein fertiges bootfaehiges ISO. Das
Zusammenspiel von Netzwerkmodul und realem Gast muss noch bestaetigt
werden. Die dynamische DMA-Allokation, die vollstaendige Zusammenfuehrung
der Legacy- und Ring-3-Konsolen und eine allgemeine Mehr-NIC-Verwaltung
sind nicht Bestandteil dieser Korrektur. Keine neuen Netzwerkhardware-
Kompatibilitaetsversprechen.
