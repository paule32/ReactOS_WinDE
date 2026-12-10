import sys
import math
import array
import struct
from pathlib import Path


def main():
    source = Path(
        sys.argv[1] if len(sys.argv) > 1
        else "stage187-audio.wav"
    )

    if not source.is_file():
        print("Datei nicht gefunden:", source)
        return 1

    data = source.read_bytes()

    print("Datei:       ", source.resolve())
    print("Dateigroesse:", len(data), "Bytes")
    print()
    print("WAV-Header:")

    for offset in range(0, min(64, len(data)), 16):
        block = data[offset:offset + 16]
        print(f"{offset:04X}: {block.hex(' ').upper()}")

    if len(data) < 44:
        print("FEHLER: WAV-Header unvollstaendig.")
        return 1

    if data[0:4] != b"RIFF":
        print("FEHLER: RIFF-Kennung fehlt.")
        return 1

    if data[8:12] != b"WAVE":
        print("FEHLER: WAVE-Kennung fehlt.")
        return 1

    if (data[12:16] != b"fmt " or
        data[36:40] != b"data" or
        struct.unpack_from("<I", data, 16)[0] != 16):
        print("FEHLER: Kein Standard-QEMU-WAV-Header.")
        return 1

    riff_size = struct.unpack_from("<I", data, 4)[0]
    audio_fmt = struct.unpack_from("<H", data, 20)[0]
    channels  = struct.unpack_from("<H", data, 22)[0]
    rate      = struct.unpack_from("<I", data, 24)[0]
    alignment = struct.unpack_from("<H", data, 32)[0]
    bits      = struct.unpack_from("<H", data, 34)[0]
    data_size = struct.unpack_from("<I", data, 40)[0]

    print()
    print("RIFF-Groesse: ", riff_size)
    print("Audioformat:  ", audio_fmt)
    print("Kanaele:      ", channels)
    print("Samplerate:   ", rate)
    print("Bits/Sample:  ", bits)
    print("Blockgroesse: ", alignment)
    print("PCM laut WAV: ", data_size, "Bytes")

    if (audio_fmt != 1 or bits != 16 or
        channels not in (1, 2) or rate == 0 or
        alignment != channels * 2):
        print("Nicht unterstuetztes Audioformat.")
        return 1

    # Tatsaechlich vorhandene PCM-Daten verwenden.
    pcm = data[44:]
    pcm = pcm[:len(pcm) // alignment * alignment]

    actual_size = len(pcm)

    samples = array.array("h")
    samples.frombytes(pcm)

    if sys.byteorder != "little":
        samples.byteswap()

    frames = actual_size // alignment
    peak = max(map(abs, samples), default=0)

    rms = math.sqrt(
        sum(s * s for s in samples) /
        max(1, len(samples))
    )

    nonzero = sum(s != 0 for s in samples)

    print()
    print("PCM vorhanden:", actual_size, "Bytes")
    print("Frames:       ", frames)
    print("Samples:      ", len(samples))
    print("Dauer:        ", frames / rate, "Sekunden")
    print("Peak:         ", peak)
    print("RMS:          ", rms)
    print("Samples != 0: ", nonzero)

    if (riff_size != actual_size + 36 or
        data_size != actual_size):

        header = bytearray(data[:44])

        struct.pack_into(
            "<I", header, 4, actual_size + 36
        )

        struct.pack_into(
            "<I", header, 40, actual_size
        )

        destination = source.with_name(
            source.stem + "-fixed.wav"
        )

        destination.write_bytes(header + pcm)

        print()
        print("WAV-Header repariert.")
        print("Neue Datei:", destination)

    print()

    if frames == 0:
        print("ERGEBNIS: Keine PCM-Daten vorhanden.")

    elif peak == 0:
        print("ERGEBNIS: PCM enthaelt nur Stille.")

    else:
        print("ERGEBNIS: Audiosignal vorhanden.")

    return 0


if __name__ == "__main__":
    sys.exit(main())
