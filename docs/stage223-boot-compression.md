# Stage 223 - Kernel-/Kernelmodul-Kompression

Basis: ReactOS_DE_Stage222.zip. Die interne Release-Kennung lautet
`REACTOS DE STAGE 223`; das Buildziel bleibt `--stage 30`.

## Build

```sh
# Beste Kompression im gemessenen nativen Modul:
python build.py --stage 30 --native --pack-pe --pack-kernel=lzma --pack-native=lzma
python build_iso.py --stage 30

# DEFLATE, LZ4, gemischte Verfahren:
python build.py --stage 30 --native --pack-kernel=deflate --pack-native=lz4
python build_iso.py --stage 30

# Automatisch den kleinsten Datenstrom pro Modul auswaehlen:
python build.py --stage 30 --native --pack-kernel=auto --pack-native=auto
python build_iso.py --stage 30

# Ein-Schritt-Build/ISO:
python build_iso.py --stage 30 --rebuild --pack-pe --pack-kernel=auto --pack-native=auto

# BIOS-EDD USB-HDD-Image (neue Zieldatei):
python build_usb.py --pack-kernel=lzma --pack-native=lzma --output dist/usb223.img

# Einzeldatei testen, ausserhalb des Image-Builds:
python tools/pack_kernel.py kernel.bin kernel.pak --method lzma
```

`--pack-kernel`: lzss (Standard), deflate, lz4, lzma, auto.
`--pack-native`: none (Standard), lzss, deflate, lz4, lzma, auto.
Gross-/Kleinschreibung ist beliebig. `auto` probiert alle vier Verfahren
und waehlt pro Payload die kleinste Paketgroesse; native auto faellt auf
raw zurueck, wenn das komprimierte Paket nicht in den Slot passt. Die
8192 Bytes des gemeinsam genutzten Entpackers sind nicht Teil dieses
Payload-Vergleichs. `--pack-pe` ist unabhaengig. Die Standardkombination
benutzt weiterhin exakt den alten LZSS-Decoder und kein Zusatzmodul.
Die neuen Verfahren sind ausschliesslich fuer Buildziel 30 implementiert.

Ein unkomprimierter Kernel passt nicht in den 192-KiB-Datentraegerslot
(320 KiB entpackt). Deshalb gibt es kein `--pack-kernel=none`.
Die unkomprimierte Recovery-Variante des nativen Moduls bleibt verfuegbar.
Das Diskettenimage bleibt 1.474.560 Bytes gross; Kompression reduziert die
benoetigten gelesenen Sektoren, nicht die festen Slot-/Imagegroessen oder
RAM-Budgets. Ein komprimierter nativer Payload wird nur bis zu seiner
Paketlaenge gelesen (Raw: voller Slot). Auch der Kernel wird nur bis zur
Paketlaenge geladen. Das Zusatzmodul selbst benoetigt 16 Sektoren.

Auf Build-Seite: Python-Standardbibliothek zlib und lzma; der LZ4-Blockpacker
ist reines Python. Keine pip-Installation fuer den regulaeren Build.
Die bereits vorhandene IA-32-GCC/ELF-Toolchain (`NATIVE_CC`, `NATIVE_LD`,
`NATIVE_OBJCOPY`), NASM und xorriso bleiben erforderlich.

## Paketformat

Alle Pakete besitzen weiterhin einen 16-Byte-Header (little endian):
Magic[4], unpacked_size[4], packed_size[4] inkl. Header, FNV-1a[4] ueber
alle entpackten Bytes. `packed_size` schliesst Slot-Padding nicht ein.

| Magic | Verfahren | Datenstrom |
| --- | --- | --- |
| KCP2 | LZSS | bisheriger KCP2-Bytetoken-Codec |
| KCD3 | DEFLATE | raw RFC-1951, stored/fixed/dynamic, ohne zlib/gzip-Header |
| KCL3 | LZ4 | raw LZ4-Block, ohne Frame-Header |
| KCM3 | LZMA | raw LZMA1, lc=3 lp=0 pb=2, 1-MiB Dictionary, Endmarker |

Der LZMA-Decoder benutzt die Ausgabe selbst als Dictionary, maximal 320 KiB.
Er benoetigt keinen separaten 1-MiB-Puffer. FNV-1a dient der Erkennung
unbeabsichtigter Beschaedigung, nicht der Authentifizierung.

## Bootloader und Layout

Die bisherige 8192-Byte-NASM-Startstufe bleibt erhalten. Bei einem neuen
Kompressionsverfahren oder nativer Kompression setzt build.py PACK223 fuer
loader.asm und baut die freestanding Erweiterung aus `src/bootcodec/decode223.c`.
Das Zusatzmodul wird in den freien Bereich hinter dem maximalen PE-Bundle
gelegt: LBA 1370 bis 1385, physisch 0xA000 bis 0xBFFF (8 KiB). Das Format
B223 besteht aus Magic, Codegroesse, FNV-1a ueber den Code, reserviertem
Nullfeld und dem Linker-Binary; Eintritt 0xA010. Das Programm hat keine
undefinierten Imports. Die LZMA-Wahrscheinlichkeitstabellen belegen 14636 Bytes
im Workspace 0xC000 bis unter 0x10000. Der Linker erzwingt beide Grenzen.

1. BIOS liest Kernel-/FAT12-/native Slots, bei PACK223 auch das Code-Slot.
2. A20 und E820 werden wie vorher geprueft; Protected Mode, Paging aus.
3. Bootloader prueft den Zusatzmodul-Header und die Code-Pruefsumme.
4. Kernel wird direkt von 0x10000 nach 0x100000 entpackt (320 KiB).
5. FAT12 wird wiederhergestellt, natives Modul wird optional von 0x40000
   direkt nach 0x1A0000 entpackt (192 KiB); native BSS wird genullt.
6. Die RDN4-/NL19-Metadaten werden wie bisher geprueft. Erst nach Erfolg
   beider Payloads wird 100% angezeigt und der Zusatzbereich freigegeben.
7. Kernel-Einsprung mit unveraenderter BootInfo-ABI.

Bei PACK223 zeigt die Ladeanzeige im Textmodus 0%/100%, grafisch einen
leeren/gefuellten Balken (kein kontinuierlicher Fortschritts-Callback).
Bei Fehlern vor dem Kernelstart wird nicht in das fehlerhafte Image
verzweigt. Im Protected Mode zeigt der Zusatzpfad einen Fehlertext bzw.
roten Balken. Standard-LZSS ohne Zusatzmodul bleibt unveraendert.

`kernel.map` und `native.map` enthalten Verfahren, Groessen, Adressen
und Sektoranzahl. `kernel.bin` und `dist/native/rede-native.bin` bleiben
unkomprimierte Dateien. `kernel.pak` und optional `native.pak` enthalten
Pakete. `dist/bootcodec223/` enthaelt die erzeugte Decoder-Erweiterung.
`build_iso.py` prueft beide entpackten Images, native Metadaten und den
Decoder-Header/Hash. Das ISO muss mit dem zum Bootimage passenden Buildstand
erstellt werden.

## Messung am tatsaechlich gebauten nativen Modul

GCC-i386 Native Image: 124524 initialisierte Bytes, aufgefuellt auf 196608.
BSS: 240988/262144 Bytes. Alle vier Verfahren wurden sowohl mit Python
als auch mit der C-Hostfassung des Decoders bytegenau entpackt.

| Verfahren | Paketbytes | Sektoren | Anteil am gepaddeten Original |
| --- | ---: | ---: | ---: |
| Raw | 196608 | 384 | 100.0% |
| LZSS | 102014 | 200 | 51.9% |
| DEFLATE | 77624 | 152 | 39.5% |
| LZ4 | 94494 | 185 | 48.1% |
| LZMA | 70417 | 138 | 35.8% |
| Auto | 70417 (LZMA) | 138 | 35.8% |

Die Werte enthalten den jeweiligen 16-Byte-Paketheader, aber nicht die
8192 Bytes des einmalig gemeinsam genutzten Entpackers. Keine Messung am
vollstaendigen NASM-Kernel; keine gemessenen QEMU-Bootzeiten.

## Verifikation und offene Punkte

`python -m unittest test_stage223 test_pack_kernel test_boot_layout test_native_layout119 -v`
: 22 Tests, davon 18 erfolgreich, 4 uebersprungen (fehlendes NASM,
fehlende Host-i386-Ausfuehrung und alter nicht angepasster Relocation-Harness).
Host-Decoder mit UBSan: 22 gueltige Streams, u.a. alle DEFLATE-Blocktypen,
264 gezielte Bitmutationen, falsche Checksummen und verkleinerte Puffer.
LZ4-Interoperabilitaet mit einer unabhaengigen LZ4-Bibliothek geprueft.
Der alte ASM-LZSS-Decoder wurde im vorhandenen GNU-Host-Harness geprueft.

Freestanding Decoder: GCC-i386 ELF32, Entry 0xA010, Code 4586 Bytes,
keine undefinierten Symbole. Native i386-Modulbuild erfolgreich.
Der Host kann jedoch kein ELF32 ausfuehren; der entsprechende Test fuer
exakt den gelinkten Decoder ist uebersprungen. NASM, QEMU und xorriso
fehlen. Daher sind der vollstaendige NASM-Bootloader-Build (inklusive
8192-Byte-Grenze), ISO-Build und echter Boot mit PACK223 noch nicht
verifiziert. Der Quellstand ist keine bestaetigte bootfaehige ISO-Datei.
Die kompakte Anzeige wurde gewaehlt, um die Bootstrap-Groesse zu begrenzen.
Der alte GUI-Hosttest `test_boot_video30` kann einige NASM-Direktiven nicht
uebersetzen; gleiches Verhalten im Stage-222-Bestand reproduziert.
Die bestehende RWX-Linkerwarnung im nativen Modul bleibt erhalten.
