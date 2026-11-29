# Stage 30 - Netzwerk und IPv4

Basis: Stage 29 (`reactos-de-stage29.zip`). Alle bisherigen Projektdateien bleiben erhalten. Stage 30 ist das Standard-Buildziel; die alten Stages 1-29 bleiben separat auswählbar. Der Explorer, der FAT32-Datenträger, die Registry und der Font Viewer werden weiterverwendet.

![Netzwerkarchitektur](images/stage30-network.svg)

## Implementierter Umfang

- RTL8139 (PCI 10EC:8139, Bus 0, I/O-BAR): Reset, MAC-Adresse, PCI-I/O und Bus Master, vier TX-DMA-Slots, 8-KiB RX-Ring mit Spill-Bereich, CAPR-Verwaltung, begrenzte Polling-Schleife und Fehlerbehandlung. Kein IRQ-Treiber; kein anderer NIC-Typ.
- Ethernet II, ARP-Cache (8 Einträge mit Ablauf), IPv4 mit Headerprüfsumme, Paketlängenprüfung, Gateway-Routing und Ablehnung von Fragmenten. Keine IPv6-, VLAN- oder Fragment-Reassembly-Unterstützung.
- DHCP DISCOVER/OFFER/REQUEST/ACK, Transaktions-/MAC-Prüfung, Subnetzmaske, Router, DNS-Adresse, Lease, Wiederholung, NAK und erneute Adressanforderung zu T1. Bei T1 wird die alte Adresse bewusst verworfen und eine neue DORA gestartet; kein vollständiger DHCP RENEW/REBIND-Client. Keine fest angenommene statische IP.
- ICMP Echo Request/Reply, automatischer einmaliger Gateway-Ping nach DHCP und ARP. Kein öffentliches Ping-Tool; der Debugkanal meldet die Gateway-Antwort.
- UDP mit Pseudoheader-Prüfsumme, vier privaten Socket-Slots, bind/send/recv/close, ein gepufferter Datagramm-Empfang bis 512 Bytes je Socket, Sendelimit 1472 Bytes. Handle ist ein privater Slotindex, keine Win32-Handle-Sicherheit. Bei ARP-Miss liefert send -2 und der Aufrufer muss wiederholen.
- TCP-Prototyp: eine aktive Verbindung, SYN/SYN-ACK/ACK, Prüfsummen, 32-Bit-Sequenznummern, eine ausstehende TX- und eine RX-Nachricht bis 512 Bytes, Fensterprüfung, begrenzte Wiederholungen, FIN/ACK, TIME_WAIT und RST. Kein listen/accept, kein allgemeines TCP für Produktion: keine Out-of-order-Reassembly, keine Überlastkontrolle, keine vollständige MSS-/Window-Scaling-/SACK-/Persist-Verarbeitung, keine partielle Sendepuffer-Freigabe. Die Initialsequenz ist nicht kryptographisch zufällig.
- DNS A-Query-Encoder und begrenzter Response-Parser mit Kompressionspointer- und Längenprüfung. Die DHCP-DNS-Adresse steht im Netzwerkzustand. Diese Helfer sind noch kein automatischer DNS-Resolver: Der Aufrufer muss UDP-Quelle, Port und Frage/Antwort-Zuordnung prüfen. Kein Cache, kein DNS-over-TCP, kein AAAA.
- Private Kernel-C-Socket-Schnittstelle als Winsock-Vorstufe. Noch keine WS2_32.DLL, keine Usermode-Systemaufrufe und keine binäre Windows-Winsock-Kompatibilität.

## Einbindung in den Kernel

`src/native/network/network.c` enthält die hardwareunabhängige Protokollschicht, `dns.c` die DNS-Helfer, `net_kernel.c` die Boot-/Idle-Steuerung. `src/drivers/network/rtl8139.c` enthält die PCI-/DMA-Anbindung. Die native ABI wird für Stage 30 erweitert, ohne bestehende Einträge zu verschieben:

| Offset ab 0x40000 | Inhalt |
| --- | --- |
| 0x00-0x3F | Stage-28/29-API unverändert |
| 0x40 | `native_net_start(u32 ticks)` |
| 0x44 | `native_net_poll(u32 ticks)` |
| 0x48 | Marker `NT30` (0x3033544E) |

Die NASM-Brücke `src/kernel/wm/network30.asm` prüft den Marker und die beiden Funktionsadressen. Der Stack des nativen Moduls wird weiterverwendet. Initialisierung nach `native_boot`, Polling aus dem Idle-Loop (PIT 100 Hz, höchstens 16 RX-Frames je Durchlauf), nicht aus Interrupt-Handlern. Die Netzwerkverfügbarkeit ist unabhängig vom Erfolg des FAT32-Mounts. Fehlende Hardware darf den Desktop nicht blockieren.

Der DMA-Bereich 0x180000..0x18FFFF ist Teil der bereits vom PMM reservierten ersten 2 MiB. Vor dem Zugriff wird eine passende E820-RAM-Region verlangt, überlappende reservierte Bereiche und der VESA-Framebuffer werden ausgeschlossen. Der RX-Ring liegt bei 0x180000, die vier 2048-Byte-TX-Slots ab 0x184000. Die DMA-Adressen sind physisch und im Kernel identisch abgebildet. Der Treiber schreibt keine PCI-BARs und nutzt nur den passenden RTL8139. Das feste Layout ist für die bisherige Einprozessor-/QEMU-Architektur vorgesehen, nicht für beliebige Hardware.

Kernel-, Boot- und FAT12-LBA-Bereiche bleiben unverändert. Stage 30 aktiviert automatisch die nativen C-Module. `tools/build_native.py --stage 29` baut weiterhin ohne Netzwerkmodule.

## Build unter MSYS2

```bash
export NATIVE_CC="S:/msys64/ucrt64/bin/clang.exe --target=i386-unknown-none-elf"
export NATIVE_LD="S:/msys64/ucrt64/bin/ld.lld.exe"
export NATIVE_OBJCOPY="S:/msys64/ucrt64/bin/llvm-objcopy.exe"
python build.py --stage 30 && python build_iso.py --stage 30
```

Unter Linux/WSL genügen der freestanding-fähige GCC, GNU ld (elf_i386), objcopy, NASM und xorriso. MINGW32-GCC allein erzeugt keine passenden ELF-Objekte.

## QEMU starten

```bash
/ucrt64/bin/qemu-system-i386.exe \
    -machine pc -cpu pentium -m 128 -vga std \
    -drive file=reactos-de-hdd.img,format=raw,if=ide,index=1 \
    -cdrom dist/reactos-de-stage30.iso -boot d \
    -netdev user,id=net0,restrict=on \
    -device rtl8139,netdev=net0 \
    -no-reboot -no-shutdown -debugcon stdio
```

Das bisherige FAT32-Abbild kann unverändert weiterbenutzt werden. Die `-drive`-Zeile ist optional, falls nur das Netzwerk getestet werden soll. `restrict=on` beschränkt das virtuelle Netzwerk; es wird kein Bridge-/TAP-Adapter und keine externe Verbindung vorausgesetzt. Für Tests bitte nur die QEMU-User-Networking-Umgebung verwenden. Der UDP-Echo-Dienst auf Port 7000 ist eine einfache Diagnosefunktion (maximal 512 Bytes, nur gleiches Subnetz), kein gehärteter Server. Ohne `hostfwd` wird er nicht vom Host veröffentlicht. Das Betriebssystem enthält keinen Firewall-/Sicherheitsstack.

Erwartete Debug-Ausgabe (Beispiel, keine bestätigte Gastmessung):

```text
NET30 RTL8139 READY
NET30 DHCP BOUND 10.0.2.15
NET30 GATEWAY 10.0.2.2
NET30 DNS 10.0.2.3
NET30 ARP GATEWAY OK
NET30 ICMP ECHO REPLY
```

Bei fehlender NIC: `NET30 RTL8139 NOT FOUND`. `NET30 DMA RAM UNAVAILABLE`, `NET30 RTL8139 INIT ERROR` und `NET30 DEVICE ERROR` kennzeichnen Treiberfehler. Der Bootpfad bleibt dabei benutzbar. Eine erfolgreiche ICMP-Antwort hängt vom QEMU-Netzwerkbackend ab.

## Tests

```bash
python -m unittest discover -v
python regression.py --host-only --stages 30
python test_boot.py --stage 30 dist/reactos-de-stage30.iso
python test_boot.py --stage 30 --no-network dist/reactos-de-stage30.iso
```

Der Stage-30-QEMU-Test erzeugt ein lokales UDP-Forwarding auf einen freien Host-Port (127.0.0.1), verlangt RTL8139-Initialisierung, DHCP-ACK und ARP-Auflösung und sendet ein Datagramm zum Gast. Der empfangene Echo-Inhalt wird auf dem Host bytegenau verglichen. Der separate No-NIC-Test verlangt einen normalen Boot ohne Netzwerkkarte. Beide Gasttests sind vorbereitet, aber in der Erstellungsumgebung nicht ausführbar (NASM, QEMU, xorriso fehlen).

Tatsächlich ausgeführt: 51 erfolgreiche Hosttests, davon 45 bisherige Regressionstests und 6 neue Netzwerk-Tests. Der Protokolltest nutzt den echten C-Code, eine simulierte Ethernet-Schnittstelle und unabhängig in Python erzeugte Pakete. Geprüft: DHCP/ARP/ICMP, ungültige DHCP-Antworten und Retry, UDP-Checksummen/Socketgrenzen, fragmentierte IPv4-Pakete, TCP-Verbindungsaufbau/Daten/Retry/FIN/Timeout und DNS-Helfer. Das ist kein Hardwaretest.

Native ELF-i386-Verlinkung mit GCC/GNU ld und Clang/LLD (GNU objcopy) erfolgreich, keine externen undefinierten Symbole. GCC: 27.993 Bytes Text/Konstanten, 124.732 Bytes BSS; Clang: 29.060 Bytes Text/Konstanten, 124.462 Bytes BSS. BSS-Grenze weiterhin 131.072 Bytes. Der Stage-29-Nativbuild bleibt bei 18.035 Bytes Text und 117.716 Bytes BSS. Der NASM-Build, die ISO-Erstellung und der echte RTL8139-DMA-/QEMU-Gastbetrieb sind noch offen.

CI berücksichtigt Stage 30 im bisherigen Build-/Release-Workflow. Die bestehende Regressionsmatrix enthält 87 Szenarien plus den zusätzlichen Stage-30-No-NIC-Test. Keine Gasttests als bestanden deklarieren, bevor CI oder ein lokaler Test sie tatsächlich ausgeführt hat.
