# ReactOS DE – PE32-Kernelmodule, Stage 80–91 (Entwicklungsstand)

Basis: ReactOS_WinDE_stage91_zwischenstand.zip. Vorhandene Treiber und der
statische Loader bleiben als Rueckfallpfad erhalten. Die Entwicklungsnummer
91 ist nicht die Bootlayoutnummer; build.py weiterhin mit --stage 30 aufrufen.

## ABI und Boot

PE32/i386, native Subsystem, .kmod mit KMOD_MAGIC, Typ 4, ABI 1.0, Version,
Init-/Stop-RVA, Name und optionaler RVA-Liste von Modulabhaengigkeiten.
IDs 0/1/2/3/4: UNKNOWN/EXE/DLL/SYS/KMOD. SYS-Erkennung ist heuristisch;
kein vollstaendiges Windows-NT-Treiber-ABI. Importfreie Kernelmodule erhalten
cdecl KmodInitialize(const kmod_kernel_api91*, unsigned handle) und
KmodShutdown(void). Der Bootstrap unterstuetzt HIGHLOW, keine PE-Importe,
TLS oder weitere Data Directories ausser Relokationen fuer KMOD-Dateien.
Kernel-Dienste werden ueber typisierte Tabellen publiziert und mit Pins
entliehen. Aufrufe sind serialisiert; kein SMP-/IRQ-sicherer Modulmanager.

Im Ring-3-Shell-Supervisor werden peloader.kmod und probe_reloc.kmod aus
vertrauenswuerdigen eingebetteten Bytes registriert. peloader wird gestartet;
die vorhandene PE-Parser-/Import-/Export-/Mappinglogik nutzt dessen Tabelle
mit statischem Rueckfall. Der gesamte Prozess-/DLL-Manager bleibt statisch.
Der Supervisor belegt Seiten fuer Module in seinem Arena-Adressraum. Die
PTEs werden nach Sektionsflags konfiguriert; i386 ohne NX kann keine
Ausfuehrungssperre erzwingen, Ring-0-Schreibschutz ist nicht nachgewiesen.
Ein fehlgeschlagener Modulstop behaelt die Arena bis zum Neustart.

## Separate PE32-Dienste

* usbcore.kmod: vorhandener Manager70, Laufwerks-/Volume-/BOT-Algorithmen.
* fat32.kmod: vorhandene FAT32-Engine. Shell-Mount/Open/Read/Seek nutzen
  dynamische Dispatch-Aufrufe, sobald das Modul geladen ist. Schreib- und
  DOS-Metadatenoperationen sowie die sonstigen FAT-Pfade bleiben statisch.
* exfat.kmod: vorhandene Bootregion- und Cluster-Lesefunktionen, kein
  vollstaendiges exFAT-Dateisystem.
* registry.kmod: Hive-Laden/Speichern mit vorhandener FAT-Engine.
* network.kmod: vorhandener IPv4-/TCP-/UDP-/DNS-Code und Request-API.
* truetype.kmod: vorhandener TTF-Parser und Rasterizer.
* wmframe.kmod: C-Port der Caption-/Resize-Hit-Tests aus frame30.asm.

Diese sieben Module werden beim Supervisor-Build erzeugt, ihr SHA-256 und
ihre Groesse in den Kernel eingebunden, und von build_iso.py nach /MODULES
kopiert. Der ISO-Pfad registriert nur Dateien mit exakt passender Groesse und
Hash. Fehlende Module bleiben unregistriert. Optionaler CD-Pfad; kein
allgemeiner Dateisystem-Loader fuer beliebige externe Ring-0-Dateien.
Die optionalen Dienste werden manuell per modload gestartet. Nur FAT32
hat von diesen sieben bereits einen aktiven Shell-Dispatchpfad. USB,
Registry, Netzwerk, Font und WM sind separate funktionshaltige Binärmodule,
aber die bisherigen Hardware-/GUI-Aufrufpfade sind noch nicht umgestellt.
Dauerhaft gespeicherte Callback-Pointer erfordern bei zukuenftiger Anbindung
Pins ueber die gesamte Lebensdauer. Die Registry-/USB-Kopie der FAT-Engine
ist aktuell bewusst statisch im jeweiligen Modul mitgelinkt.

## Konsole

MODLIST, MODINFO <name>, MODDEPS <name>, MODLOAD <name>, MODUNLOAD <name>,
MODSTART <name> (Alias LOAD), MODSTOP <name> (Alias UNLOAD), PEINFO <name>
(Informationen zu registrierten Modulen), DRVLIST (noch keine SYS-Verwaltung).
Modulname inklusive .kmod. Liste enthaelt auch registrierte, gestoppte Module.
Referenzen werden gezaehlt; jedes erfolgreiche LOAD benoetigt ein UNLOAD.
Die Befehle gelten fuer den Ring-3-Shell-Pfad, nicht den Legacy-Grafikdesktop.

## Build

python build.py --stage 30 --native
python build_iso.py --stage 30

Einzelkomponenten: python tools/build_peloader91.py; python tools/build_subsystems91.py;
python tools/build_boot_userland50.py --shell --base 0x111180 [--usb-storage].
PE-Build benoetigt clang und lld-link (bestehende pe_toolchain52-Konfiguration).
Deterministische PE-Zeitstempel vermeiden veraltete Hashes nach erneutem Build.

## Verifikation und offene Punkte

Hosttests und freistehender i386-Link erfolgreich. PE32-Images wurden geprueft,
registriert und an abweichende Basis gemappt; ein kleines Probe-Modul wurde
auf dem x86-64-Host mit mprotect ausgefuehrt. Nicht gleichbedeutend mit
Ausfuehrung des produktiven PE32-C-Codes im i386-Gast. ELF32-Ausfuehrung
wurde durch den Host nicht unterstuetzt. Kein NASM/QEMU/xorriso verfuegbar;
kein kompletter Bootimage-/ISO-/Hardwaretest. ld meldet RWX fuer den
statisch gelinkten Supervisor. Stage 85/87/88/89 bleiben Integrationsstufen;
86 und 91 sind teilweise implementiert. Keine vollstaendige Stage 91.
