# Stage 30 Fix 7: Move-Cache und eigenstaendiges PING.EXE

Basis: Stage 30 Fix 6. Alle bisherigen Projektdateien bleiben erhalten.

## Compositor

Die bisherige Window Surface bleibt beim Verschieben unveraendert. `comp_move_snapshot` speichert die stationaere Arbeitsflaeche (Desktop und nicht bewegte Fenster) einmal, bevor das oberste Fenster gezeichnet wird. `comp_move_paint` restauriert nur dessen alte Rechteckflaeche aus diesem Cache und kopiert die vorhandene Window Surface an die neue Position. Der Shadow-Vergleich ist auf die betroffenen Bildzeilen und die alten/neuen Cursorzeilen beschraenkt. Andere UI-Aenderungen erzwingen einen regulaeren Paint und gegebenenfalls einen neuen Snapshot. Reine Positionsaenderungen invalidieren die Window Surface nicht.

`console_invalidate` verschiebt die Neuzeichnung der Konsole bei aktivem Titel-Drag bis zum Loslassen. Timer, Blinkzustand, Eingabe- und Netzwerkausgabe werden weiterhin verarbeitet. `console_drag_finish` invalidiert die Surface bei aufgeschobenen Aenderungen. Resize und Maximieren verwenden weiterhin die regulaere Geometrie-Neuberechnung.

| Bereich | Adresse | Groesse |
|---|---|---|
| Konsolen-Surface | 0x54500000 | 1 MiB |
| PE32-Image | 0x54620000 | 8 KiB |
| Stationaerer Move-Hintergrund | 0x54622000 | 1 MiB |
| Compositor gesamt (Stage 30) | 0x54000000 | 0x722000 Bytes |

Die vorherigen Stages behalten ihre bisherigen Speichergrenzen. Es wird keine Vollbildkopie bei jedem Move-Ereignis angelegt; die notwendigen Blits bleiben erhalten. Im Gast ist die tatsaechliche Bewegungsgeschwindigkeit noch nicht gemessen.

## PING.EXE

`src/apps/ping/ping.c` ist ein getrennt kompiliertes Programm mit eigener Argumentauswertung und Hilfe. `tools/build_ping.py` erzeugt aus i386-Code und Konstanten ein PE32-CUI-Image mit einer Sektion, ImageBase 0x54620000, Entry RVA 0x1000. Stage 30 baut `dist/ping.exe` automatisch mit derselben Toolchain wie das native Kernelmodul. Das erwartete Image ist im Kernel als Referenz eingebettet.

Beim Mount eines passenden REDE-FAT32-Abbilds wird C:\\PING.EXE angelegt, falls es nicht existiert. Kein bestehender Inhalt wird automatisch ersetzt. PING, PING.EXE und C:\\PING.EXE in der Eingabeaufforderung lesen die Datei vom FAT32-Laufwerk; der eingeschraenkte Loader prueft PE-Header, Grenzen und die bytegenaue Identitaet zum Build, bildet das Image ab und ruft seinen Einstiegspunkt auf. Das Programm startet ueber die private cdecl-ABI den vorhandenen asynchronen DNS-/ICMP-Dienst. Die Ausgabe und Wiederholungen bleiben durch den Kernel gesteuert. IPCONFIG bleibt unveraendert ein internes Kommando.

Dies ist noch kein allgemeiner Win32-PE-Programmstarter: PING.EXE laeuft im Ring 0 als vertrauenswuerdiges Programm mit privater ABI, nicht als isolierter Ring-3-Prozess. Es ist nicht unter Windows lauffaehig. Es werden bewusst keine beliebigen EXE-Dateien im Kernel ausgefuehrt. Bei nicht vorhandenem FAT32-Laufwerk kann auch PING nicht gestartet werden.

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
```

```cmd
C:\>ping.exe /?
C:\>ping.exe -n 2 127.0.0.1
C:\>ping.exe 10.0.2.2
```

Wenn PING.EXE bereits aus einem anderen Build vorhanden ist, muss der Benutzer es bei gestopptem QEMU explizit aktualisieren. Vorher das HDD-Abbild sichern:

```bash
python tools/import_file.py reactos-de-hdd.img dist/ping.exe --name PING.EXE --replace-ping
```

Die Option ist ausschliesslich fuer PING.EXE zulaessig. Neue Cluster werden vor dem Umschalten des Dateieintrags beschrieben; alte Cluster werden danach freigegeben. Ohne diese Option bleibt der bisherige Ueberschreibschutz bestehen. Der Build muss zum Programm passen (auch bei Toolchain-Wechsel). Eine Neuformatierung ist nicht erforderlich.

## Tests

- 77 Hosttests insgesamt: 76 bestanden, ein NASM-Test uebersprungen.
- Echte uebersetzte Compositor-Instruktionen im x86-Hostharness: zwei Moves, ein Snapshot, keine Window-Neurasterisierung; Ueberdeckung, Clipping und Full-Paint-Fallback geprueft.
- Konsolen-Harness: Blink-Invalidierung waehrend Drag zurueckgestellt, beim Release verarbeitet.
- PE32-Build, Header und Mapping, manipulierte Datei abgewiesen, FAT32-Installation, Ersetzen nur per ausdruecklicher Option, Konsolen-Dispatch und Ping-Loopback mit der fuer die Host-ABI kompilierten Programmquelle getestet. Die i386-PE-Einstiegsinstruktionen wurden nicht im Gast ausgefuehrt.
- GCC Stage 28/29/30 sowie Clang/LLD Stage 30 erfolgreich gelinkt. Code/BSS bleiben innerhalb 64/128 KiB. NASM, QEMU und xorriso fehlen in der Testumgebung: kompletter Boot-Build und Gasttest offen.
