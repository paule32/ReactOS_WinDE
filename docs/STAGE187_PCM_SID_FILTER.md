# ReactOS DE – Stage 187: Gemeinsame PCM-Audioausgabe und SID-Filter

Basis: unverändertes Stage-186-Quellcodearchiv, keine Quellcode-Datei entfernt. Das Buildziel bleibt Stage 30 (`--native`), die Release-Kennung lautet 187. Die deutsche Kopie des vorherigen Releaseberichts mit Light-Mode-Grafiken befindet sich in [STAGE186_C64_PRG_CHIPS_DE.md](STAGE186_C64_PRG_CHIPS_DE.md).

## Gemeinsame Architektur

![PCM-Architektur](images/stage187/audio-stack.svg)

Ein nativer Kernel-Treiber stellt den vier Boot-Umgebungen dieselbe PCM-Ausgabe bereit. Der C64-SID reicht seine gemischten 22,05-kHz-Monoblöcke über einen rationalen Resampler direkt an den Treiber weiter. AMIGA, dBASE und ReactOS GUI können aus ihren PE32-Ring-3-Anwendungen `RedePcmCall()` in `KERNEL32.DLL` aufrufen. Der bereits vorhandene `RedeBeep()`-Syscall nutzt bei verfügbarer AC'97-Karte ebenfalls PCM, andernfalls den bisherigen Speaker-Fallback. Es gibt keine getrennten Hardwaretreiber je Umgebung. Die Ausgabe wird in der gemeinsamen Kernel-Idle-Schleife gepollt, unabhängig vom gewählten Bootziel.

## AC'97 – PCM-Out

- Intel ICH AC'97, PCI-ID `8086:2415`, auf PCI-Bus 0; I/O-BARs für Codec und Bus-Master. QEMU stellt dieses Gerät mit `-device AC97` bereit.
- 48.000 Hz, zwei Kanäle, signed 16-bit little-endian, interleaved Stereo. Maximal 480 Frames je Submit (10 ms, 1.920 Bytes).
- 32 Bus-Master-Deskriptoren und acht fest zugeordnete DMA-Puffer, maximal sieben aktive Puffer. CIV/LVI, Haltestatus, FIFO-Fehler, Überlauf der Deskriptorindizes und Stream-Reset werden behandelt. Für den SID wird vor dem Start ein zweiter Block gepuffert, um kurzfristige Underruns zu reduzieren.
- DMA-Puffer und Deskriptorliste liegen in der reservierten, identitätsgemappten Native-BSS; Ring 3 kann keine physischen DMA-Adressen übergeben. Die Syscall-Schicht prüft den vollständigen Benutzerpuffer und kopiert bis zu 1.920 Bytes in Kernel-Speicher. Der Treiber kopiert daraus in einen freien DMA-Puffer. Belegte Puffer werden nicht überschrieben; keine dynamischen Allokationen pro Audio-Block.
- PCM-Ausgabe ist nicht blockierend. Wenn die Warteschlange voll ist, erhält der Aufrufer `accepted=0` und kann bei der nächsten eigenen Event-/Timer-Zeitscheibe erneut versuchen. SID-Blöcke können bei voller Queue verworfen werden (Fehlerzähler). Kein Busy-Wait auf Audio-Completion; lediglich die Initialisierung und der Stream-Reset haben begrenzte Register-Polling-Schleifen.
- Fehlt das Gerät, liefert die Statusabfrage `backend=0`; PCM-Schreibversuche melden einen Fehler. Die bisherige einfache PC-Speaker-Ausgabe für SID-Noten bleibt als Fallback erhalten. Der Speaker kann keine PCM-Wellenform, drei Stimmen oder die Filter wiedergeben.

### QEMU-Start unter Windows/MSYS2

Erweitere die bestehende QEMU-Startzeile um diese Parameter (alle bisherigen CD-ROM-, FAT32-, USB- und Netzwerkparameter beibehalten):

```bash
-audiodev dsound,id=audio0,out.frequency=48000,out.channels=2,out.format=s16 \
-device AC97,audiodev=audio0
```

Falls die verwendete QEMU-Distribution DirectSound nicht anbietet, mit `-audiodev help` die verfügbaren Backends anzeigen lassen. Unter Linux kann z.B. `-audiodev pa,id=audio0` eingesetzt werden. Für eine reproduzierbare Audioaufzeichnung statt Lautsprecherausgabe kann ein vorhandenes QEMU-WAV-Backend genutzt werden:

```bash
-audiodev wav,id=audio0,path=stage187-audio.wav,out.frequency=48000 \
-device AC97,audiodev=audio0
```

Dies sind dokumentierte Startparameter, keine in dieser Umgebung ausgeführte QEMU-Prüfung.

## Ring-3-ABI

Header: `src/userland/shell32/pcm.h`. Version 1, Syscall `0x014F`.

| Feld / Operation | Bedeutung |
| --- | --- |
| `PCM187_QUERY` | Statusabfrage (`backend`, `queued`, `errors`) |
| `PCM187_WRITE` | Ausgabe von 1–480 Stereo-Frames |
| `buffer` | 32-Bit-Benutzeradresse, wird nur in der Syscall-Schicht gelesen |
| `frames` | Anzahl Stereo-Frames (nicht Bytes) |
| `accepted` | Anzahl übernommener Frames, 0 bei voller Queue |
| `backend` | 0 = nicht verfügbar, 1 = AC'97 |
| `queued` | Anzahl aktiver DMA-Blöcke |
| `errors` | FIFO-/Treiberfehler bzw. verworfene SID-Blöcke |

Beispiel für einen 10-ms-PCM-Testblock (PE32-Anwendung; Aufruf aus einer bestehenden Event-Funktion; `KERNEL32.lib` linken):

```c
#include "pcm.h"

uint32_t audio_test_block(void)
{
    static int16_t pcm[PCM187_FRAMES * 2];
    rede_pcm187 req = {0};
    req.version = PCM187_ABI;
    req.op = PCM187_QUERY;
    if (RedePcmCall(&req) != 0 || !req.backend)
        return REDE54_ERR;

    /* 440-Hz-Rechteck, leise Testamplitude. */
    for (unsigned i = 0; i < PCM187_FRAMES; ++i)
    {
        int16_t sample = ((i * 440u) % PCM187_RATE < PCM187_RATE / 2)
                         ? 1200 : -1200;
        pcm[2 * i] = pcm[2 * i + 1] = sample;
    }
    req.op = PCM187_WRITE;
    req.buffer = (uint32_t)(uintptr_t)pcm;
    req.frames = PCM187_FRAMES;
    if (RedePcmCall(&req) != 0)
        return REDE54_ERR;
    return req.accepted; /* 0: spaeter erneut versuchen */
}
```

Der gemeinsame Treiber ist im nativen Modul enthalten, nicht als separate `.SYS`-Datei. Es gibt derzeit einen gemeinsamen FIFO-Ausgabestrom, kein Software-Mixing paralleler Ring-3-Streams, kein exklusives Stream-Handle, keine Aufnahme und keine WinMM-/DirectSound-Kompatibilität. Die Anwendung darf einen Puffer nach erfolgreichem Submit wiederverwenden. Der Aufrufer muss das feste Format selbst liefern. Die 22.050-Hz-Konvertierung ist der interne SID-Pfad, nicht eine allgemeine Benutzer-Resampling-API.

## SID – Annäherung an die analogen Filter

Das neue Modell verwendet einen stabilen, trapezförmig integrierten State-Variable-Filter (TPT-SVF). Er modelliert die gemeinsame analoge Mehrmodus-Filtertopologie mit getrenntem Routing der drei Stimmen. Der Cutoff wird linear von 30 bis 9.500 Hz angenähert (8580-artig; Obergrenze bewusst unter der Nyquist-Frequenz des 22,05-kHz-Modells). Resonanz wird aus der oberen Nibble von `$D417` in einen Dämpfungskoeffizienten umgerechnet. Die Zustandswerte bleiben über Audioblöcke erhalten und werden beim C64-Reset gelöscht. Kombinierte Filtermodi werden addiert; Ausgang wird auf signed 16 bit begrenzt.

| Adresse | Dezimal | Funktion |
| --- | ---: | --- |
| `$D415` | 54293 | Cutoff-Bits 0–2 |
| `$D416` | 54294 | Cutoff-Bits 3–10 |
| `$D417` | 54295 | Resonanz (Bits 4–7), Routing Stimme 1/2/3 (Bits 0/1/2) |
| `$D418` | 54296 | LP (Bit 4), BP (Bit 5), HP (Bit 6), Voice-3-Direct-Mute (Bit 7), Volume (Bits 0–3) |

Der externe analoge Eingang (Routing-Bit 3) hat noch keine Signalquelle und bleibt stumm. Voice-3-Mute unterdrückt nur den ungefilterten Pfad; bei Filter-Routing kann Stimme 3 weiterhin hörbar sein. Bei gerouteten Stimmen und keinem aktiven Filtermodus bleibt der Filterausgang stumm.

![Frequenzgang des Softwaremodells](images/stage187/sid-filter-response.svg)

*Berechneter Frequenzgang des implementierten linearen Modells, Cutoff-Register 102, Resonanz 12. Keine Messung an einem realen MOS-SID.*

| Modus | `$D418` mit Lautstärke 15 | Wirkung |
| --- | ---: | --- |
| Low Pass | 31 | Tiefe Frequenzen passieren |
| Band Pass | 47 | Bereich um die Grenzfrequenz |
| High Pass | 79 | Hohe Frequenzen passieren |
| Notch (LP + HP) | 95 | Frequenzbereich um die Grenzfrequenz abgesenkt |

### BASIC-Beispiel: Filter-Sweep mit Sägezahn

```basic
10 S=54272
20 POKE S+24,31
30 POKE S+23,193
40 POKE S,37:POKE S+1,17
50 POKE S+5,9:POKE S+6,240
60 POKE S+4,33
70 FOR I=0 TO 255
80 POKE S+22,I:POKE S+21,0
90 FOR J=1 TO 8:NEXT J
100 NEXT I
110 POKE S+4,32
120 END
```

`193 = $C1` wählt Resonanz 12 und Filter-Routing für Stimme 1. `31 = $1F` wählt LP und maximale Lautstärke. Mit 47, 79 oder 95 kann Zeile 20 auf andere Modi umgestellt werden. Nach RUN soll die im Beispiel erzeugte Stimme über AC'97 hörbar sein, sofern das QEMU-Gerät und ein funktionierendes Audio-Backend verfügbar sind. Die Filter sind auch für mehrere gleichzeitig geroutete Stimmen vorgesehen.

Die Filter sind ein digitales Modell der analogen Funktion, kein transistorgetreuer MOS6581/MOS8580-Simulator. Bauteilstreuung, Verzerrung, die nichtlineare 6581-Cutoff-Kurve, analoge Filter-DAC-Effekte, externe Audioeingabe, Ringmodulation und Oszillator-Synchronisation bleiben offen. Die PCM-Ausgabe ist aus 22,05 kHz per Zero-Order-Hold auf 48 kHz resampelt; kein hochwertiger Bandbegrenzungsfilter. Bei langen Idle-Verzögerungen können Unterläufe hörbar sein.

## Dateien

```text
src/drivers/audio/pcm187.c          AC'97-PCM-Out/DMA und Resampler
src/drivers/audio/pcm187.h          Native Treiberschnittstelle
src/userland/shell32/pcm.h          Ring-3-ABI
src/native/retro/sid_filter187.inc  Analogfilter-Modell
src/native/retro/c64_chips186.inc   Integration mit SID und PC-Speaker
src/native/retro/retro.c            Native Dispatch-Integration
src/kernel/userland/shell_service.c / .h   Validierte Syscall-Schicht
src/kernel/userland/boot/boot_shell.c       Bindung an Native-Modul
src/userland/kernel32/kernel32.c           RedePcmCall-Export
src/kernel/wm/retro30.asm                  PCM-Idle-Bridge
src/kernel/kernel.asm                      Gemeinsamer Idle-Aufruf, Release 187
test_audio187.py                            Tests
```

## Build und Verifikation

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest -v test_audio187.Audio187 test_audio187.SID187.test_sid_register_filter_routing
python -m unittest -v test_c64186 test_c64185 test_retro30 test_retro_pm32 test_amiga182 test_amiga183
python tools/build_native.py --cc clang --stage 30
```

5/5 neue Host-Tests bestanden: simulierte AC'97-Port-I/O mit DMA-Queue und mehrfachen Ringumläufen, exakte 22.050-zu-48.000-Hz-Ratenumsetzung, Filterantworten, validierte Ring-3-Puffer/Beep und tatsächliche SID-Registerintegration. Dazu 46/46 Tests der bisherigen kombinierten Retro-/FAT32-Regressionstestreihe (einschließlich wiederholter Basistests). Der native i386-Build mit Clang `-Werror`, der komplette PE32-Build inklusive `RedePcmCall`-Export in KERNEL32.DLL und der Supervisor-Link bei Basis `$11E000` waren erfolgreich. Beide Version-Skripte melden Stage 187.

| Bereich | Verwendet | Grenze | Reserve |
| --- | ---: | ---: | ---: |
| Native Image | 112.712 | 196.608 | 83.896 |
| Native BSS | 222.384 | 262.144 | 39.760 |

Die DMA-Deskriptoren und Puffer liegen laut Linker-Symbolen innerhalb der nativen BSS (`$1D0000`–`$210000`). Die bekannte RWX-Linker-Warnung besteht weiterhin.

**Nicht verifiziert:** NASM, QEMU und xorriso fehlen in der Build-Umgebung. Kein vollständiger NASM-/ISO-Build, kein tatsächlicher QEMU-Systemstart und keine hörbare Hardware-/Lautsprecherausgabe getestet. Die AC'97-Registerzugriffe wurden im Host-Gerätemodell getestet, nicht gegen einen echten Controller. Der Treiber ist auf die Intel-ICH-AC'97-PCI-ID beschränkt; HDA, SB16, USB Audio und reale Soundkarten anderer Hersteller sind noch nicht unterstützt.

## Quellen

- [Intel ICH7 AC'97 Registerbeschreibung](https://www.intel.com.br/content/dam/doc/manual/io-controller-hub-7-hd-audio-ac97-manual.pdf#page=77)
- [SID-Registerbeschreibung](https://github.com/rhmoller/commodore64/blob/master/docs/appendix-d-sid-registers.md)
- [QEMU – Audio-Backend-Optionen](https://www.qemu.org/docs/master/system/invocation.html)
