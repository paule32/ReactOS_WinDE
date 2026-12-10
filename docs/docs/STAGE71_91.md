# Stage 71–91: integrativer Zwischenstand
Basis: reactos-de-stage30-fix75-network-preview(1).zip. Keine Originaldateien entfernt.

- 71–74, 78: vorhandener Manager70 verwaltet mehrere Controller, HID-, Hub- und Storage-Identitäten sowie FAT32-Mounts auf Callback-Ebene; jetzt mit USB-Kernelbuild kompiliert. Der aktive Bootpfad verwendet weiterhin den exklusiven Media69-Backend; keine neue Hardwareenumeration, kein gleichzeitiger HID/Massenspeicher-Nachweis.
- 75: UASP nicht implementiert.
- 76: vorhandener GPT70-Leser (ein Basic-Data-Volume, 32-bit LBA, read-only) unverändert getestet.
- 77: neuer exFAT-Bootregion-Parser mit Prüfsumme, Grenzen und Clustersektor-Lesezugriff; keine Verzeichnis-, Datei- oder Schreiboperationen und keine VFS-Anbindung.
- 79–81: eigenständiger PE32-Parser/Mapper und .kmod-Erkennung, HIGHLOW-Basisrelokationen; keine Importauflösung oder ausführbare Kernelintegration. SYS/EXE-Erkennung ist heuristisch.
- 82: vorhandene statische ELF-Ausgliederung bleibt erhalten; echter PE32-Loader als dynamisches Modul noch offen.
- 83–84, 91: Callback-basierter Modulmanager mit Registrierung, Abhängigkeiten, Zyklen, Referenzen, expliziten Besitzerreferenzen und Pins. Kein Laden/Entladen von PE-Code im Kernel; fehlgeschlagene Stop-Callbacks von Abhängigkeiten können eine Referenz zurücklassen, kein vollständiger transaktionaler Rollback. Aufrufer müssen serialisieren.
- 85–90: Ausgliederung der Subsysteme und Konsolenbefehle noch offen.

`python tools/build_kmod91.py` erzeugt ein echtes PE32-Testmodul `dist/kmods/probe.kmod`, dessen Code nur Erfolg zurückgibt. Es hat keine Relokationen und muss an seiner bevorzugten Adresse abgebildet werden. Es ist kein Treiber und wird beim Booten nicht ausgeführt.

Neue C-Dateien werden im Shell-Kernelbuild mitkompiliert; unreferenzierter Code kann vom Linker entfernt werden. Die Stage-30-Buildnummer bleibt wegen bestehender Bootlayout-Verträge unverändert. Kein ISO erzeugt: NASM, QEMU, xorriso fehlen. Hosttests siehe STAGE91_TEST_RESULTS.txt. Der vorhandene Linker meldet ein RWX-Segment.
