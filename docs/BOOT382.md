# Stage 330 Fix 2 – BIOS-Ladebereich für den gepackten Kernel

Der gemeldete LZMA-Kernel benötigt 198.764 Byte. Er überschreitet
den bisherigen BIOS-Ladebereich von 196.608 Byte um 2.156 Byte.

Der Bootloader liest jetzt bis zu 416 Sektoren beziehungsweise 212.992
Byte für den gepackten Kernel. Der Puffer beginnt bei physisch 0xC000
und endet vor dem Native-Puffer bei 0x40000. Der temporäre
Decoder-Arbeitsbereich liegt bei 0x170000 bis 0x174000 und wird nach
der Dekompression freigegeben. Der entpackte Kernel behält seinen
448-KiB-Ladebereich. FAT12, das Native-Modul und die nachfolgenden
Bootdateien liegen auf dem Bootimage jeweils 32 Sektoren später.

Für die ISO muss der Bootdatenträger mit Fix 2 neu gebaut werden:

    python build_iso.py --stage 30 --rebuild --pack-pe --rdp 16 --pack-kernel lzma --pack-native lzma

Der Build verwendet die bisherige IDE-Korrektur aus Stage 330 Fix 1.
