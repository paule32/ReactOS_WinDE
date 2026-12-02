# ReactOS DE – Stage 106–113: DNS

Verbindliche Basis: `ReactOS_WinDE_stage105.zip`. Die gemeldete QEMU-Beobachtung: IP-Ping auf 8.8.8.8 erfolgreich, DNS-Auflösung von www.google.de, google.de und example.org über 10.0.2.3 fehlgeschlagen. Die tatsächliche Ursache des QEMU-Fehlers ist ohne Gast-Paketmitschnitt nicht bewiesen. Diese Version beseitigt Resolver-Einschränkungen und liefert gezielte Transportdiagnosen.

## Umsetzung

| Stage | Implementierung |
|---|---|
| 106 | Zweifacher UDP-Versuch, frische IDs und Quellports, detaillierte Ergebnis- und RX/Drop/Checksum/ARP-Zähler; sichere Bestätigung der Antwort gegenüber WS2_32 |
| 107 | Begrenzter DNS-Response-Parser: Header, Frage, alle deklarierten RR-Grenzen, A, RCODE und TC; nur A-RRs auf der angefragten Namenskette werden akzeptiert |
| 108 | Komprimierte Namen, Groß-/Kleinschreibung, CNAME-Ketten und Nachfragen bei CNAME-only; Schleifen-/Längenprüfung |
| 109 | TCP-Fallback bei TC und nach zwei UDP-Timeouts, expliziter TCP-Modus; 2-Byte-Längenpräfix, segmentierter Empfang bis 4096 Byte |
| 110 | Zweite DHCP-DNS-Adresse aus Option 6, expliziter DNS-Server pro Anfrage und manuelle primäre/sekundäre DNS-Konfiguration; Failover ohne heimlich eingetragenen öffentlichen DNS |
| 111 | Pro Adapter acht positive IPv4-Cache-Einträge; TTL aus A und CNAME, auf einen Tag begrenzt, TTL=0 nicht gecacht; keine negative Cache-Simulation |
| 112 | NSLOOKUP mit explizitem Server, /debug, /tcp und /cache; standardmäßig echte neue DNS-Anfrage |
| 113 | IPCONFIG /DISPLAYDNS, /FLUSHDNS, /DNS; seitenweise Konsolenausgabe; /ALL zeigt den effektiven primären DNS-Server |

Der volle Resolver befindet sich bewusst weiterhin im bestehenden echten PE32-`network.kmod` (Quelle `src/native/network/dns113.inc`, Parser in `dns.c`). Ein separates `dns.kmod` wurde in diesem Schritt nicht eingeführt: UDP/TCP-Sockets und Adapterzustände bleiben in derselben dynamischen Service-Instanz. Die feste 64-KiB-native Rückfallimplementierung bleibt erhalten, bietet aber nur die bisherige DNS-Grundfunktion. Das neue Service-ABI hat Version 5 (mit neuer net_state-Größe). Kernel und KMOD müssen zusammen gebaut werden. Die private nichtblockierende WS2_32-Schnittstelle erhält RedeDnsStartEx/RedeDnsPollEx; sie ist noch keine vollständige Winsock-kompatible getaddrinfo-Implementierung.

## Gasttests

Zuerst Kernel und ISO vollständig neu bauen (Bootlayout bleibt 30):

```
python build.py --stage 30 --native
python build_iso.py --stage 30 --output dist/reactos-de-stage113.iso
```

In der dBASE-Konsole:

```
ipconfig /all
modinfo network.kmod
ipconfig /dns
nslookup www.google.de /debug
nslookup www.google.de 192.168.10.1 /debug
nslookup www.google.de 8.8.8.8 /debug
nslookup www.google.de 8.8.8.8 /tcp /debug
```

Der zweite und dritte Test verwenden absichtlich alternative DNS-Ziele für genau diese Anfrage; das ist keine stillschweigende Änderung der Konfiguration. 192.168.10.1 ist das vom Benutzer angegebene physische FRITZ!Box-Gateway, nicht das virtuelle Gast-Gateway. Erreichbarkeit von DNS-Port 53 muss separat bestätigt werden.

Bei erfolgreicher direkter DNS-Abfrage kann der Benutzer die Resolver-Konfiguration für den aktuellen Adapter bewusst umstellen:

```
ipconfig /dns 192.168.10.1 8.8.8.8
ping www.google.de
ipconfig /displaydns
ipconfig /flushdns
ipconfig /dns dhcp
```

Manuelle DNS-Overrides sind flüchtig und werden bei Änderung der DHCP-/IPv4-Konfiguration verworfen. /DISPLAYDNS zeigt nur nicht abgelaufene Einträge des gewählten Adapters. /FLUSHDNS löscht diese. NSLOOKUP /cache erlaubt Cache-Nutzung; standardmäßig wird eine echte Anfrage gesendet. Explizite Serverabfragen umgehen den gemeinsamen Cache.

## Diagnose

- `UDP queries/replies`: im DNS-Resolver erfolgreich an den Treiber übergebene Anfragen / aus der UDP-Socket-Warteschlange gelesene Datagramme.
- `UDP wire RX/dropped`: IPv4-validierte Datagramme mit UDP-Quellport 53 vor bzw. nach UDP-Filterung; kein physischer Mitschnitt.
- `UDP checksum/oversize`: Gründe für verworfene Datagramme; Prüfsummen werden nicht ignoriert.
- `Ignored replies/ARP waits`: falsch zugeordnete oder ungültige Antworten / Polls mit ausstehendem ARP.
- `Attempts/TCP connections`: Versuche und gestartete TCP-Verbindungen, nicht zwingend erfolgreiche Handshakes.
- `RCODE`: letztes validiertes DNS-Fehlerfeld. Fehlercodes NXDOMAIN, SERVFAIL, REFUSED, NODATA, ARP-Timeout und Transportfehler sind getrennt.
- Wenn 10.0.2.3 keine Antwort liefert, aber 192.168.10.1 oder 8.8.8.8 funktioniert, ist der virtuelle DNS-Pfad eine wahrscheinliche Ursache. Falls alle fehlschlagen, mit QEMU filter-dump oder NETDUMP die ARP-, UDP- und TCP-Pakete untersuchen.

## Grenzen

IPv4 A-Resolver, keine AAAA-/DNSSEC-/DoH-/DoT-/mDNS-Unterstützung, keine vollständige rekursive DNS-Serverimplementierung. Maximal acht externe CNAME-Nachfragen, 16 lokale CNAME-Schritte pro Antwort, 256 RRs, 4096 Byte TCP-DNS-Antwort. TCP verwendet den bestehenden begrenzten Stream-Stack; der einzelne DNS-Stream wird nach der Antwort freigegeben, kein wiederverwendbarer DNS-TCP-Verbindungspool. Transaktions-IDs verwenden einen PRNG, keinen kryptografischen Zufallsgeber. Native Rückfallversion enthält nicht den erweiterten Parser/Cache/TCP-Fallback; für die neuen Funktionen muss network.kmod aktiv sein.

Die Host-Tests verwenden die echten C-Quellen für Resolver, UDP/TCP, WS2_32 und PE-Anwendungslogik mit injizierten Ethernet-Paketen, nicht tatsächliche DNS-Server. NASM, QEMU und xorriso fehlen in der Buildumgebung. Die konkrete QEMU-DNS-Störung ist daher noch nicht als behoben nachgewiesen. Vollständiger Boot/ISO-Build und Gasttest stehen aus.
