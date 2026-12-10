# Stage 93–105: Netzwerk-Erweiterung

Basis: ReactOS_WinDE_stage92.zip. Bootlayout weiterhin Stage 30.

## Build

    python build.py --stage 30 --native
    python build_iso.py --stage 30 --output dist/reactos-de-stage105.iso

Kernel, Module, DLLs und Programme gemeinsam neu bauen. GCC mit -Oz erforderlich (z.B. GCC 12+). Der native Bereich bleibt auf 64 KiB begrenzt; erweiterte Dienste liegen in network.kmod. Ohne dieses Modul steht nur die native Basisfunktionalität zur Verfügung. IPCONFIG /ALL behält seine bisherige Stage-92-Ausgabekennung; /ADAPTERS ist neu.

## Befehle

    ping 192.168.1.1 /n:4 /ttl:64 /w:1000 /debug
    tracert -d 192.168.1.1
    arp -a
    arp -d *
    route print
    route add 192.168.20.0 255.255.255.0 10.0.2.2
    route delete 192.168.20.0 255.255.255.0
    nslookup example.org
    netstat -a
    netstat -s
    netdump start
    ping -n 2 192.168.1.1
    netdump stop
    netdump save TRACE.CAP
    ipconfig /adapters
    ipconfig /adapter 1
    ipconfig /release
    ipconfig /renew
    drvlist
    modinfo rtl8139.sys

Statische Konfiguration: IPCONFIG /STATIC ip maske gateway dns. Sie ist flüchtig, ohne Adresskonfliktprüfung. RELEASE gibt lokale Konfiguration frei und versucht DHCPRELEASE; RENEW startet vollständige DHCP-Neuaushandlung. Routen sind flüchtig (acht zusätzliche Einträge). ARP -d * leert den Cache; einzelne statische ARP-Einträge sind nicht implementiert. DNS-Abfrage ist IPv4/A. PCAP speichert maximal acht vollständige Ethernet-Frames, Zeitstempel relativ zum Boot; 8.3-Dateiname, beschreibbares C:, kein Überschreiben. Tracert verwendet eine Probe je Hop und validiert ICMP-Zitate; SLIRP kann Zwischenstationen verbergen oder TTL ändern.

## Zwei Adapter und DMA

QEMU-Beispiel (bestehende Netzparameter ersetzen):

    -netdev user,id=net0,net=10.0.2.0/24 -device rtl8139,netdev=net0,mac=52:54:00:12:34:56
    -netdev user,id=net1,net=10.0.3.0/24 -device rtl8139,netdev=net1,mac=52:54:00:12:34:57

Zwei RTL8139-Instanzen mit getrennten Zuständen, DMA-Bereichen und DHCP. Polling beider Adapter, Anwendungen verwenden den ausgewählten Adapter; keine automatische adapterübergreifende Routenauswahl oder parallelen Anwendungssockets auf mehreren Adaptern. PMM reserviert zusammenhängende physische Seiten; die DMA-Bereiche bleiben während der Hardware-Lebensdauer reserviert. Kein Hotplug. rtl8139.sys ist PE32/i386 mit ReactOS-DE-Metadaten und privatem Dienst-ABI, nicht NT/WDM-kompatibel. Die native Hardwareinitialisierung bleibt nötig; dynamischer Sende-/Empfangsdienst mit statischem Rückfallpfad. Vollständige Treiberausgliederung noch offen.

## Validierung

Host-Regressionstests und i386-Linktests bestanden. Kein NASM, QEMU oder xorriso in der Buildumgebung; PMM-Assembler, ISO und Gastlaufzeit nicht bestätigt. Bestehende generierte Dateien im Archiv sind keine Ersatzlösung für den vollständigen gemeinsamen Neubau.
