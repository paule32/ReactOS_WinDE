# Stage 188 – PCM-Ausgabediagnose

## Ausgangslage

Stage 187 im QEMU-Gast: 128,23 Sekunden WAV mit 12.310.178 Nullsamples.
Die RIFF- und data-Groessen waren null, das Reparieren des Headers aendert
aber nicht die Stille. SID-Frequenz/Control/Volume wurden im Gast korrekt
zurueckgelesen; CIA-Uhr und Cursor laufen. Die genaue Ursache ist noch nicht
bewiesen. Basis ist das vollstaendige Stage-187-Archiv.

## Aenderungen

- AC97: Codec-Power und feste Abtastrate vor dem Entstummen konfigurieren;
  Master, Headphone und PCM-Ausgang anschliessend einstellen. Master- und
  PCM-Mute-Bits zuruecklesen; Fehler ueber Debug-Port E9 melden.
- `SOUNDTEST` (BASIC-Direktmodus): startet 200 Bloecke zu je 480 Frames,
  48 kHz, Stereo, signed 16 Bit, 440-Hz-Rechteck, Amplitude +/-4000.
  SID und Resampler werden umgangen. Der Test besitzt waehrenddessen exklusiv
  die PCM-Warteschlange; normale Quellen werden bis zum Drain unterdrueckt.
  Maximal 800 verarbeitete Systemticks bis zum Timeout. Ein erneuter Test
  verwirft die alte Warteschlange und setzt die Diagnosezaehler zurueck.
- `AUDIOINFO` (Direktmodus): SID-Ticks, Peak des letzten SID-Blocks,
  Stimme-3-Oszillator und Huelle, AC97-Backend, eingereichte und abgearbeitete
  DMA-Bloecke, PCM-Spitzenamplitude, Anzahl nichtnull Samples, CIV/LVI/PICB,
  Status, Mixerwerte, Fehler, unerwartete DMA-Stopps, Teststatus.
  PCM-Zaehler sind kumulativ seit Boot bzw. letztem SOUNDTEST und koennen
  nach dessen Ende wieder normale SID-Daten enthalten.
- Fortschrittswaechter: CIV/PICB ohne Aenderung ueber 100 verarbeitete
  Systemticks fuehrt zum Reset. Ein DCH ohne nachgewiesenen Listenabschluss
  wird als unerwarteter Stopp gezaehlt. Keine Erfolgsbehauptung bei Datenverlust.
- C64-Kerneltick holt maximal acht verpasste 10-ms-Ticks pro Idle-Aufruf
  nach; groessere Rueckstaende werden verworfen. Die Cursor-Phasenberechnung
  bleibt auf Basis der gesamten vergangenen Zeit erhalten.
- KERNEL32-PCM-ABI und FAT32/PRG bleiben unveraendert. Keine neue Ring-3-App
  in diesem fokussierten Diagnose-Stage; SOUNDTEST ist ein nativer BASIC-Zusatz.

## Test im Gast

Mit dem gewohnten Build neu bauen (beide Skripte muessen Stage 188 melden):

```bash
python build.py --stage 30 --native && python build_iso.py --stage 30
```

QEMU zunaechst mit WAV-Backend, optional mit E9-Debuglog:

```bash
-audiodev wav,id=audio0,path=stage188-audio.wav,out.frequency=48000,out.channels=2,out.format=s16 \
-device AC97,audiodev=audio0 \
-debugcon file:stage188-debug.log -global isa-debugcon.iobase=0xe9
```

Vorhandene Debugcon-Parameter ersetzen statt doppelt angeben. Im frisch
gebooteten C64 (kein aktives SID-Programm) `SOUNDTEST` eingeben, einige
Sekunden warten, dann `AUDIOINFO`. Erwartet bei funktionierender DMA:
AC97=1, TEST ACTIVE=0, PCM BLOCKS DONE mindestens 200, PCM PEAK=4000,
PCM NONZERO mindestens 192000, MIX MASTER=0, MIX PCM=0; SID PEAK=0 ist
beim unabhaengigen Test normal. Normale Stille-Bloecke koennen nach Ende
hinzukommen. ERROR/DMA STOPS sollten beim Test nicht wachsen.

QEMU regulaer beenden und WAV mit dem vorhandenen Header-Reparatur-Skript
analysieren. Ein Peak>0 zeigt ein Signal im Backend; ein PCM PEAK>0 bei
WAV-Peak=0 weist auf einen Fehler nach dem Software-PCM-Puffer hin. Backend=0
bedeutet keine erfolgreiche AC97-Initialisierung. Hohe Fehlerzaehler oder
stehenbleibende CIV/PICB deuten auf die DMA-Strecke. Bei funktionierendem
Testton kann der SID separat getestet werden; AUDIOINFO zeigt seine Werte.

## Tests und Grenzen

Gezielte Hosttests: echter BASIC-Interpreter mit dem gemeldeten POKE-Test,
Mock-AC97 mit Mixer-Rekonfiguration, DMA-Ringumlauf, 200 Testbloecke,
192000 Nichtnullsamples, Peak 4000, blockierter Controller und Timeout.
Native i386-Build mit Clang. Die Mock-Hardware ersetzt keinen QEMU-Test.
NASM/QEMU/xorriso fehlen in der Build-Umgebung; kein ISO-/Gast-Audiotest.
Der Fix ist noch nicht als Behebung des gemeldeten Wiedergabefehlers bestaetigt.
