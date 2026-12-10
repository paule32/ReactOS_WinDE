# Stage 30 Fix 6: Netzwerkkommandos und Konsolenkomfort

Basis: `reactos-de-stage30-fix5.zip`. Alle bisherigen Projektdateien bleiben erhalten. FAT32-Abbild, Registry, Fensterslots, UHCI- und RTL8139-Treiber sowie Bootlayout werden weiterverwendet.

![Schematische Konsolenansicht](images/stage30-fix6-console.svg)

## Netzwerkkommandos

Die Kommandos werden vom nativen DOS-artigen Interpreter ausgefuehrt. `PING` und `PING.EXE` bzw. `IPCONFIG` und `IPCONFIG.EXE` sind jeweils gleichwertige, von Gross-/Kleinschreibung unabhaengige Namen. Es sind noch keine separat ladbaren PE32-Dateien: Der vorhandene Shell-Interpreter kann keine allgemeinen PE32-Anwendungen starten. Die vorhandenen Dateikommandos und `C:\>` bleiben erhalten.

```text
C:\>ipconfig.exe
C:\>ipconfig /all
C:\>ping.exe 10.0.2.2
C:\>ping -n 2 10.0.2.2
C:\>ping -n 1 127.0.0.1
C:\>ping /?
```

IPCONFIG zeigt die tatsaechlich vom Netzwerkstack uebernommene IPv4-Adresse, Subnetzmaske, Gateway und DNS; `/all` ergaenzt die MAC-Adresse, DHCP-Status und den DHCP-Server. Fehlender RTL8139-Controller und ausstehende DHCP-Konfiguration werden angezeigt. `/renew` und `/release` sind noch nicht implementiert.

PING sendet standardmaessig vier ICMP-Echo-Requests mit je 32 Bytes Nutzlast. `-n` akzeptiert 1 bis 100 Versuche. Der Vorgang laeuft im Idle-Loop, nicht als blockierende Warteschleife. Der automatische Gateway-Probe benutzt weiterhin ID 0x5245; der Konsolen-Ping benutzt ID 0x5246, eine eigene Sequenznummer und prueft Quelle, Sequenz, Zeitstempel, Nutzlast und Pruefsumme. Ausgabe: Antwortadresse, Datenmenge, Laufzeit, TTL, Timeout und Statistik. RTT-Aufloesung: 10 ms (100-Hz-PIT); Werte unter einem Tick werden als `<10ms` angezeigt. ARP-Timeouts werden separat von gesendeten Paketen gezaehlt. Strg+C bricht einen laufenden Ping ab, wenn keine Textauswahl kopiert werden kann. Loopback `127.0.0.1` und die eigene konfigurierte Adresse liefern ausdruecklich als lokal gekennzeichnete Antworten, ohne Ethernet-Paket. Andere Loopback-Adressen, Broadcast und Multicast werden abgewiesen.

Hostnamen werden ueber einen getrennten UDP-Socket und den von DHCP zugewiesenen DNS-Server aufgeloest. Die einfache IPv4-A-Abfrage prueft Antwortquelle, Port, Transaktions-ID und Frage. Kein vollstaendiger DNS-Resolver (keine CNAME-Nachverfolgung, AAAA- oder TCP-DNS-Abfragen). QEMU `restrict=on` begrenzt den Netzzugriff; Internet-Ziele koennen dadurch nicht erreichbar sein. Fuer Tests zunaechst die vom Gast gemeldete Gateway-Adresse verwenden.

## Textauswahl und Zwischenablage

- Mit gedrueckter linker Maustaste Text innerhalb des sichtbaren Konsolenbereichs markieren, auch ueber mehrere Zeilen und in umgekehrter Richtung.
- Rechtsklick im Konsolen-Client oeffnet das Kontextmenue Copy/Paste. Es wird auf die Desktop-Arbeitsflaeche begrenzt.
- Copy bzw. Strg+C uebernimmt die ausgewaehlten Zeichen in die interne Zwischenablage. Zeilenwechsel werden als CRLF abgelegt; leere Randspalten werden nicht kopiert.
- Paste bzw. Strg+V fuegt druckbare ASCII-Zeichen in die aktuelle Eingabe ein. CRLF wird zu einem Leerzeichen. Kein automatisch ausgefuehrtes Kommando, keine unkontrollierte mehrzeilige Eingabe.
- Die Auswahl bleibt bei unveraendertem Viewport erhalten, wird bei Scrollen, Resize/Reflow, Eingabe oder neuer Ausgabe geloescht. Auswahl ueber mehrere Scrollback-Seiten und Host-Clipboard-Integration sind noch nicht implementiert.
- Die Zwischenablage bleibt beim Schliessen/Oeffnen der Konsole erhalten, nicht ueber Neustarts. Sie ist gastintern; andere Anwendungen besitzen noch keine oeffentliche Win32-Clipboard-API.

## Eingabehistorie und Cursor

32 zuletzt eingegebene Kommandos pro Konsolensitzung, zusaetzlich zum bisherigen 256-Zeilen-Scrollback. Leerbefehle und unmittelbar wiederholte identische Kommandos werden nicht doppelt gespeichert. Pfeil hoch/runter ruft aeltere/neuere Befehle ab; bei Rueckkehr ans Ende wird die urspruengliche ungesendete Eingabe wiederhergestellt. Links/Rechts, Home/End, Delete und Backspace bearbeiten den Text an der aktuellen Cursorposition. PageUp/PageDown und Scrollbar bleiben fuer die Ausgabehistorie. Die Historie bleibt beim Minimieren erhalten, nicht beim Schliessen oder Neustart.

Der Eingabecursor ist ein 5x3 Pixel grosser grauer Unterstrich. Zellhoehe von 9 auf 10 Pixel vergroessert, damit er die 5x7-Glyphen nicht ueberdeckt. Blinkintervall: 500 ms sichtbar und 500 ms unsichtbar, ueber den vorhandenen PIT-Tick. Nach Eingabe wird er sofort eingeblendet. Kein Cursor ohne Fokus, ausserhalb des sichtbaren Viewports oder waehrend eines laufenden Netzwerkkommandos. PS/2 und USB-HID liefern weiterhin die gemeinsamen Tastaturereignisse; PS/2 erhaelt zusaetzliche Ctrl-Modifier-Verarbeitung.

## Speicher und native ABI

`COMP_CON_STATE=0x54600000` (37540 Bytes), `COMP_CON_VIEW=0x54610000` (8192 Bytes), `COMP_CLIPBOARD=0x54612000` (8264 Bytes inkl. Laenge und Terminator). Alle drei Bereiche passen in die vorhandene Compositor-Reserve bis exklusiv `0x54620000`. Die bisherige 64-KiB-NASM-Kernelgrenze bleibt unveraendert. Neue native Exporte werden additiv angehaengt: +0x68 CON6-Signatur, +0x6C tick, +0x70 select, +0x74 selection, +0x78 copy, +0x7C paste, +0x80 cancel. C-Linker-Speichergrenzen unveraendert.

## Build und Test

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest discover -v
```

Bestehende Clang/LLD-Umgebungsvariablen und `reactos-de-hdd.img` weiterverwenden. Vorhandenes QEMU-Kommando mit `-netdev user,id=net0,restrict=on -device rtl8139,netdev=net0 -usb -device usb-kbd` bleibt gueltig.

73 Hosttests ausgefuehrt: 72 bestanden, ein NASM-Test mangels NASM uebersprungen. Neue Tests pruefen IPv4-Ziele, falsche ICMP-Antworten, Timeout, Abbruch, DNS-Abfrage, IPCONFIG, Loopback, Eingabehistorie, Markierung/Clipboard und die tatsaechlichen Konsolen-Hilfsroutinen (GNU-Intel-Syntax-Uebersetzung mit x86-64-ABI-Testbruecke und echten C-Funktionen; instrumentierte Grafik- und WM-Primitiven). Native GCC-i386-Verlinkung: 43858 Bytes Text/Konstanten, 125072 Bytes BSS; Clang/LLD-i386: 46604 Bytes Text/Konstanten, 124778 Bytes BSS. Keine unaufgeloesten externen Symbole; Stage 28 und 29 unveraenderte Modulgroessen. NASM, QEMU und xorriso fehlen in der Testumgebung: kein vollstaendiger NASM-Kernelbuild, keine ISO oder grafische Netzwerk-/USB-Gastbestaetigung in diesem Durchlauf.
