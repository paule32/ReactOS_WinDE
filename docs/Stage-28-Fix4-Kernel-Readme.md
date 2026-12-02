# Stage 28 Fix 4 – native FAT32, Registry und Font Viewer

Basis: Fix 4 Preview und der nachfolgende Arbeitsstand mit ATA-PIO, FAT32-Allokation und Rasterizer. Keine früheren Quelldateien entfernt. **Kernelpfad implementiert, noch nicht mit NASM/QEMU getestet.** Das bisherige Buildziel ohne native Erweiterung bleibt unverändert.

## Build

Für den nativen Build wird eine ELF-i386-Toolchain benötigt. Unter Linux/WSL:

```sh
python build.py --stage 28 --native
python build_iso.py --stage 28
```

Alternativ unter MSYS2 mit installiertem Clang, LLD und llvm-objcopy (ELF-Cross-Target):

```sh
NATIVE_CC='clang --target=i386-unknown-none-elf' NATIVE_LD=ld.lld NATIVE_OBJCOPY=llvm-objcopy python build.py --stage 28 --native
python build_iso.py --stage 28
```

Beide C-Toolchain-Varianten wurden hier kompiliert und gelinkt. Der NASM-Build ist nicht verifiziert. `--native` ist bewusst optional; ohne Option bleibt der bisherige Stage-28-Bootpfad erhalten. Das ISO-Script verpackt das zuletzt gebaute Stage-28-IMG. Nicht versehentlich einen älteren Build verpacken. Keine neue Release-Automation für das optionale Native-Ziel.

## Datenträger und eigene TTF-Datei

```sh
python tools/make_hdd.py reactos-de-hdd.img --mib 512
python tools/import_file.py reactos-de-hdd.img /pfad/zur/eigenen.ttf --name FONT.TTF
```

Das Image wird nicht überschrieben; nur bei gestopptem Emulator importieren. Der Import ersetzt keine bestehende Datei. Keine Schriftdateien sind mitgeliefert. Verwende eine rechtmäßig verfügbare TTF-Datei. Der Treiber schreibt ausschließlich auf das ausdrücklich angeschlossene Primary-Slave-Laufwerk mit REDE2026-OEM-Kennung und REDE-Volume-ID. Keine Partitionserkennung; eigener FAT32-Superfloppy-Datenträger, nicht ein echter Windows-Datenträger.

```sh
/ucrt64/bin/qemu-system-i386.exe -machine pc -cpu pentium -m 128 -vga std \
  -drive file=reactos-de-hdd.img,format=raw,if=ide,index=1 \
  -cdrom dist/reactos-de-stage28.iso -boot d -no-reboot -no-shutdown -debugcon stdio
```

Grafikmodus 2. F öffnet den nativen Font Viewer in Fenster 1. Das Fenstermenü OPEN FONT, INSTALL und CLOSE ist anklickbar; Tastenkürzel F/I/Esc. OPEN FONT öffnet die feste Datei FONT.TTF, alternativ SYSTEM.TTF; noch kein allgemeiner Dateidialog. Vorschau 10/14/18/24/32/48 Pixel; zu breite Texte werden abgeschnitten. INSTALL kopiert die Datei nach SYSTEM.TTF im FAT32-Hauptverzeichnis und registriert sie unter HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Fonts (SystemFont). Bestehende abweichende SYSTEM.TTF wird nicht überschrieben. Keine globale Font-Auswahl für die restliche Oberfläche, kein eigener dritter Fensterslot. Der bisherige Bitmapfont bleibt erhalten.

## Speicher und ABI

Bootloader liest zusätzlich LBA 177–304 (128 Sektoren) nach 0x40000. API-Tabelle ab 0x40000: Magic RDN4, Version 1, fünf cdecl-Funktionszeiger. Modulcode 0x40000–0x4FFFF; BSS 0x50000–0x6FFFF wird genullt; privater Stack endet bei 0x78000. BIOS-Konventionalspeicher wird auf mindestens 480 KiB geprüft. Der bestehende PMM reserviert die ersten 2 MiB. NASM-Kernel bleibt 48 KiB. Keine ELF-Runtime, kein dynamischer Loader. Aufrufe erfolgen im Boot-/Idle-Kontext, nicht in ISR. Linker überprüft Code- und BSS-Grenzen.

## FAT32 und Registry

- ATA-PIO LBA28, IDENTIFY, READ, WRITE, FLUSH CACHE nach Sektorschreibvorgang. Timeouts, Kapazitätsgrenzen, Schreibfreigabe. Kein DMA/LBA48 oder echte Hardwarevalidierung.
- 512-MiB-Image, 512-Byte-Sektoren, 4-KiB-Cluster, zwei FAT-Kopien. Neues Image darf nicht existieren.
- C-API: mount, open, seek, read, write, write_extend, create, grow, truncate, mkdir, rmdir, delete, alloc_cluster. Unterverzeichnisse mit gepaddeten 11-Byte-8.3-Namen; mehrere unabhängige Dateiobjekte. Streaming mit pro Handle gespeichertem Cluster-Cursor. Keine 64-KiB-Grenze. Nicht gleichzeitig dieselbe Datei über mehrere schreibende Handles bearbeiten. Keine VFAT-Langnamen, Partitionstabellen, Dateisperren, FAT-Reparatur oder Journaling. Bei mehrdeutigen Medienfehlern können verwaiste Cluster verbleiben. Der alte NASM-VFS bleibt für das FAT12-Bootvolume erhalten; neue native Verbraucher benutzen die C-API.
- CM-Tabellen (4736 Bytes plus cm_next) werden nach den alten Boot-Selbsttests aus HIVEA.DAT/HIVEB.DAT geladen. CRC32, Sequenz und Strukturprüfung; neueste gültige Kopie wird verwendet. Speicherung nach Änderungen im Idle-Loop etwa einmal pro Sekunde, unveränderte Daten werden nicht geschrieben. Font-Installation löst unmittelbar einen Speicherversuch aus. Private RVH1-Dateien, kein Windows-REGF; weiterhin nur 32 Schlüssel/32 Werte und ASCII-Registry. Gesamte alte CM-Tabelle wird gespeichert, auch HARDWARE. Keine echte Hardware-Stromausfallprüfung.
- TTF: sfnt-Tabellenprüfung, cmap 4/12, loca/glyf/hmtx, einfache Glyphenkonturen, quadratische Bézier-Kurven, Winding-Füllung, 4x4 Supersampling und RGB565-Alpha-Blending in Fenster-Surface. Keine zusammengesetzten Glyphen, Hinting, Kerning, vollständige Unicode-Textlayout-Engine oder vollständige Validierung nicht vertrauenswürdiger Fonts.

## Teststatus

Hosttests mit echten C-Dateisystemfunktionen, temporärem FAT32-Image, Registry-Neuladen, Kopieren einer vorhandenen TTF-Datei und Glyphen-Rasterisierung. Kein Gasttest. Erwartete Debug-Meldungen: NATIVE FAT32 MOUNT OK, NATIVE REGISTRY SAVED (bei Änderung), NATIVE FAT32 NOT AVAILABLE bei fehlendem Laufwerk; bestehende Bootmarker bleiben erhalten. Bei Speicherfehlern NATIVE REGISTRY SAVE ERROR. Die C-Testcallbacks führen keine ATA-Port-I/O aus.
