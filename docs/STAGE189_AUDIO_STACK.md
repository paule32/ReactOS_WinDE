# Stage 189 - PE32 audio driver, mixer, WinMM and retro sound

Basis: complete uploaded Stage 188 source archive. The build selector remains
`--stage 30`; the kernel release marker and both build script versions are Stage 189.

## Architecture

- `tools/build_audio189.py` builds `/MODULES/audio.sys` as a relocatable,
  import-free PE32 native driver with existing `.kmod` metadata (kind SYS,
  broker service 10). The ISO manifest binds the driver to the kernel by SHA-256.
  Normal dBASE, graphical and Amiga supervisor paths bind its service table and
  pin the module while in use. The BDL and eight DMA sample blocks are retained
  in the identity-mapped native region; no pageable or Ring-3 address is used
  as a physical DMA pointer. On detach, the driver is stopped before its mapping
  is released. Runtime unloading is deliberately refused.
- Native recovery implementation remains available for absent ISO/module and
  the independent C64 boot (which has no PE32 supervisor). It uses the same
  audio logic, but a smaller queue to preserve the existing BSS limit.
- `mixer189.h`: 48 kHz signed 16-bit stereo; 10 source slots (four 10-ms
  blocks per slot) in AUDIO.SYS; six source slots (two blocks each) in native
  fallback. SID, UI beep and Paula use reserved source IDs. Applications use
  the kernel-verified address-space ID, not user-provided IDs. Application
  teardown releases the source; queue backpressure is nonblocking. Summation
  uses a wide accumulator, master volume 0..100 and saturating output.
  Old `RedePcmCall(WRITE)` remains compatible at the syscall boundary.
- Test tone intentionally bypasses the software mixer/master level to isolate
  the existing AC97 DMA/codec diagnostic, and is exclusive while active.
- Paula: four independent signed 8-bit sample voices, PAL sample clock,
  period 124..65535, per-channel volume 0..64, looping or one-shot,
  channels 0/3 left and 1/2 right; max 480 samples per channel. This is a
  sample player/register-equivalent API, not a complete Amiga custom-chip
  emulator (no chip-RAM bus, DMA IRQs, modulation or cycle-accurate timing).
- SID: triangle ring modulation (control bit 2), hard sync (bit 1) from
  previous voice's MSB rising edge, all three oscillators advanced before
  waveform synthesis, with per-clock-cycle MSB/noise edge detection.
  6581 and 8580 have different cutoff and resonance approximation curves.
  No silicon calibration, combined-waveform accuracy or full analog model.

## WinMM subset

`/DBASE/WINMM.DLL` exports undecorated Windows-style names and stdcall aliases:
`waveOutOpen`, `waveOutPrepareHeader`, `waveOutWrite`, `waveOutUnprepareHeader`,
`waveOutReset`, `waveOutClose`, `waveOutGetNumDevs`, `waveOutSetVolume`,
`waveOutGetVolume`. The public definitions are in `src/userland/winmm/winmm.h`.
The implementation supports PCM 48 kHz stereo signed 16-bit, one handle and
one outstanding header (up to 480 frames) per process, `CALLBACK_NULL` and
`WAVE_FORMAT_QUERY`; no asynchronous Win32 callbacks or full Windows driver
ABI. Polling `waveOutUnprepareHeader` reports completion once the software
queue has transferred the block into the DMA queue, not proof of actual sound
at the speaker. Reset releases software-queued frames; already published
DMA blocks may still play. Shared volume is mono gain applied to both sides
(the WinMM left/right setting is averaged). WAV conversion is handled by the
application rather than by this initial WinMM subset.

## Guest use

Build with the usual MSYS2 toolchain:

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Keep the Stage 188 AC97 QEMU parameters, e.g. WAV output:

```sh
-audiodev wav,id=audio0,path=stage189-audio.wav,out.frequency=48000,out.channels=2,out.format=s16 \
-device AC97,audiodev=audio0 \
-debugcon file:stage189-debug.log -global isa-debugcon.iobase=0xe9
```

Do not duplicate existing audiodev/debugcon arguments. In the dBASE shell or
graphical DOS prompt, type:

```
AUDIOTST.EXE
AUDIOTST.EXE /TEST
AUDIOTST.EXE /VOL 50
AUDIOTST.EXE /VOL
AUDIOTST.EXE /PLAY D:\DBASE\TONE189.WAV
AUDIOTST.EXE /PLAY C:\MUSIC.WAV
AUDIOTST.EXE /PAULA
AUDIOTST.EXE /PAULAOFF
```

The build generates `D:\DBASE\TONE189.WAV`: three seconds, first left-only,
then right-only, then stereo, 440 Hz, without external assets. WAV file
reading supports C: FAT 8.3 paths or D: ISO paths, PCM 8/16-bit, mono/stereo,
8..48 kHz, RIFF chunk bounds, and nearest-neighbour conversion to the fixed
output format. Unsupported/malformed files are rejected. Escape/Ctrl+C stops
cooperative WAV playback; previously published DMA blocks may drain. The
independent diagnostic tone can continue until its two-second test completes.

`AUDIOTST.EXE` reports `Driver: AUDIO.SYS` or `Driver: native fallback` plus
AC97, submission/completion counts, peak and errors. The debug log should
contain `AUDIO189 AUDIO.SYS ACTIVE` on successful PE32 binding; AC97 detection
and actual audible output are separate checks. In dBASE, `DRVLIST` can list
registered drivers. The diagnostic test should complete at least 200 blocks,
with peak 4000 and zero errors, subject to functioning DMA.

In AmigaShell, `PAULA` starts the four looping sample channels and `PAULA OFF`
stops them. In C64 BASIC direct mode, `SIDMODEL 6581`, `SIDMODEL 8580` and
`SIDMODEL` (query); `AUDIOINFO` now includes the selected SID model. The
existing `SOUNDTEST` and `AUDIOINFO` remain. Default profile is 8580.

## Verification and limitations

- Clang/lld-link: complete PE32 shell application/DLL build passed, including
  AUDIO.SYS, WINMM.DLL, AUDIOTST.EXE, updated AMISHELL.EXE; WinMM export/import
  names examined with objdump.
- Native Clang/ld.lld full build: code 117556 / 196608 bytes; BSS 253328 /
  262144 bytes (8816 free).
- Ring-3 supervisor build at 0x111180: 116103 bytes (actual final NASM kernel
  alignment not known in this environment).
- Targeted host checks: Stage 187/188 AC97, DMA watchdog, syscall, filter,
  C64 diagnostic; Stage 189 mixer, Paula, WinMM, demo WAV, real WAV parser
  with mock file reads and resampling, precise SID phase/ring/sync and
  profile checks. These are host/mocked tests, not guest hardware validation.
- NASM, QEMU and xorriso absent: no boot image or ISO generated or booted,
  no QEMU end-to-end WAV playback or concurrent real guest applications
  verified here. User should rebuild and run the above guest commands.
- Source archive only: all baseline files retained; build artifacts must be
  generated together so that ISO/kernel hashes agree.
