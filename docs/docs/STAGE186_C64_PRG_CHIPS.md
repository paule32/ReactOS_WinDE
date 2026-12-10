# ReactOS DE – Stage 186: C64 BASIC variables, PRG storage and virtual chips

Base: `ReactOS_WinDE_stage185_formatted_source.zip`. No source files removed.

## BASIC

- Default scalar numeric variables: native IEEE 754 binary64, arithmetic checked against approximately the C64 numeric exponent range; x87 initialized only on the C64 boot path. This is not the original five-byte Commodore floating-point implementation.
- `%` variables: independent signed 16-bit integers; `$` variables: independent byte strings, up to 255 bytes, including embedded zero; 32 active string variables, 962 numeric and 962 integer name slots. First two name characters significant.
- Decimal fractions, scientific notation, division, power, ABS, INT, SGN, SQR, LOG, EXP, LEN, ASC, VAL, STR$, CHR$, LEFT$, RIGHT$, MID$, string concatenation and string comparisons in IF. The transcendental functions use bounded software approximations; no libm dependency. The interpreter retains its 128 program-line and 80-character logical-line limits.
- INPUT in programs accepts up to eight scalar targets, optional quoted prompt, comma-separated values, and waits without blocking the kernel input loop. Invalid numeric fields prompt for re-entry. GET in programs consumes a sixteen-byte keyboard FIFO without waiting; an empty string is returned for an empty queue, zero for a numeric variable. ESC / Ctrl+C cancels the running program, including INPUT.

Example:

```basic
10 INPUT "NAME";N$
20 INPUT "NUMBER";A
30 PRINT "HELLO "+N$
40 PRINT A/2;SQR(A)
50 GET K$:IF K$="" THEN 50
60 PRINT K$
70 END
```

## FAT32 /C64

Uses the existing native mounted, validated REDE FAT32 superfloppy on the primary slave, not the read-only ISO. The directory `C:/C64` is created on first successful SAVE. No implicit formatting. File names use FAT 8.3, uppercase ASCII letters, digits, underscore and hyphen; the optional `.PRG` suffix is normalized. Device 8 (or omitted), secondary address 0 (or omitted). The current implementation supports LOAD/SAVE in direct mode only.

```basic
SAVE "HELLO",8
NEW
LOAD "HELLO.PRG",8,0
LIST
RUN
```

A duplicate filename returns `?FILE EXISTS ERROR`; explicit `SAVE "@0:HELLO",8` replaces it. Replacement writes in place, not a transactional rename; an I/O failure during overwrite can leave a damaged file. Backup important files. Missing disk, missing file, invalid names/PRGs and I/O failures are reported. SAVE does not store emulator state or variables. LOAD validates the complete record chain before replacing the current program. Unsupported token extensions, non-$0801 load addresses, machine-code payloads, overlong expanded lines and trailing payloads are rejected. The standard BASIC V2 token table $80-$CB is used, with literal quoted strings, REM and DATA fields retained. The interpreter does not execute every token it can preserve. The $FF PI token can also be loaded; the editor does not yet provide a dedicated PI key.

Example program `10 PRINT "HI"` followed by `20 REM PRINT` has PRG bytes:

```text
01 08 0C 08 0A 00 99 20 22 48 49 22 00
18 08 14 00 8F 20 50 52 49 4E 54 00 00 00
```

The host integration test formats a real FAT32 RAM-backed sector device, invokes the production storage adapter and FAT32 driver, verifies exact PRG bytes, remounts, reloads and executes; it also checks explicit overwrite, duplicate rejection and corrupt-link rejection. No QEMU disk run was performed.

## Virtual hardware

PEEK and POKE operate on a virtual 64 KiB address space only. The RAM fits in the unused tail of the existing 1 MiB retro surface (960,000 RGB565 bytes plus 65,536 virtual RAM bytes), without increasing the mapped range. Screen RAM and color RAM remain separate authoritative editor arrays; reads/writes alias them. No host/kernel address access.

- VIC-II ($D000-$D3FF): mirrored register model, border/background, blanking, standard and extended text, multicolor text, standard and multicolor bitmap, custom character data, screen/character/bitmap pointer selection, CIA2 bank selection, eight sprites (single/multicolor, position, expansion, priority, approximate collision latches). Raster position and compare flags are approximate. Default text path retains the dirty-cell backbuffer optimization; graphics-register changes may invalidate the whole character area. Sprites clip to that area. No cycle-accurate raster, badlines, DMA contention, light pen, exact border/smooth-scroll/24-row/38-column timing or processor IRQ delivery.
- SID ($D400-$D7FF): mirrored register model, three software oscillators, triangle/saw/pulse/noise, pulse width, gate, approximate linear ADSR, master volume, OSC3/ENV3, signed mono 22.05 kHz PCM blocks (220/221 samples per tick). A separate PC-speaker path outputs the frequency of one gated voice when available. The PCM block can be read by a native audio backend, but there is no PCM hardware playback driver yet. Combined waveforms, noise, envelopes and oscillator timing are approximations; no accurate analogue filters, oscillator sync/ring modulation or cycle-accurate SID emulation.
- CIA1 ($DC00-$DCFF), CIA2 ($DD00-$DDFF): mirrored ports and data direction, basic keyboard matrix (subset of PC keys), timers A/B including one-shot and A-underflow source for B, interrupt latch/mask, BCD TOD and alarm, CIA2 VIC bank selection. CIA timers and VIC/SID advance at the nominal 100 Hz idle tick using approximate PAL clock constants. Long delays in the idle loop may lose elapsed ticks. No exact CIA serial/IEC, joystick, external CNT signal, flag pin, or CPU IRQ/NMI execution.
- No MOS-6510 CPU emulator, BASIC/KERNAL ROM execution, full PLA memory banking or hardware bus timing. Hardware models are usable from the native BASIC interpreter via PEEK/POKE.

## Build and verification

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest -v test_c64186 test_c64185 test_retro30 test_retro_pm32 test_amiga182 test_amiga183
python tools/build_native.py --cc 'clang --target=i386-unknown-none-elf' --stage 30
```

46/46 targeted host tests passed (including 14 Stage-186 suite tests, nine inherited). Native i386 Clang `-Werror` build: image 107,384/196,608 bytes; BSS 204,764/262,144 bytes. Existing RWX linker warning. Both version commands report Stage 186. NASM, QEMU, xorriso absent; complete ISO and guest boot, attached USB device, real disk and audible speaker output not verified. No GitHub push for Stage 186 performed.

References for file layout and register conventions:
- https://fileformats.org/code/program/prg/basic/
- https://www.c64-wiki.de/wiki/BASIC_V2
- https://www.c64-wiki.de/wiki/VIC
