# ReactOS DE – Stage 190: Audio & Multimedia

Stage 190 wurde auf Grundlage Deiner Stage 189 implementiert. Die bisherigen Funktionen und die bestehende Projektstruktur wurden beibehalten.

**ReactOS_DE_Stage190_audio_multimedia.zip** – Vollständiger Quellcode · 2,00 MB · 1.000 Dateien · 24 geänderte · 18 neue · 0 entfernte Dateien · 16 von 16 Hosttests bestanden.

## 1. Übersicht der Erweiterungen

| Erweiterung | Status |
|---|---|
| `DSOUND.DLL` | Basisimplementierung |
| Asynchrone WinMM-Pufferverwaltung | Kooperativ |
| `SNDVOL32.EXE` | Implementiert |
| Lautstärkeregelung pro Anwendung | Implementiert |
| Stereo-Balance | Implementiert |
| Mute-Funktion | Implementiert |
| AC’97-Audioaufnahme | Polling-Modus |
| Intel-HDA-Audiotreiber | Experimentell |
| Amiga-MOD-Player | Implementiert |
| SID-Datei-Player | PSID-Unterstützung |
| Dynamische DMA-Speicherallokation | Implementiert |

## 2. Erweiterte Audioarchitektur

![Audioarchitektur mit Ring 3, Ring 0 und Hardware](grafiken/01_audioarchitektur.svg)

## 3. SNDVOL32.EXE – Lautstärkemixer

Der Lautstärkemixer ist eine eigenständige grafische PE32-Ring-3-Anwendung und orientiert sich am Windows-95-Design.

Er ist über folgenden Startmenü-Eintrag erreichbar:

**Start → Program → Accessories → Volume Control**

![Volume Control – Designveranschaulichung](grafiken/02_lautstaerkemixer.svg)

*Statische Darstellung der ursprünglich interaktiven Designveranschaulichung. Keine Bildschirmaufnahme des tatsächlich ausgeführten SNDVOL32.EXE. Die implementierte Anwendung verwendet horizontale L/R-Regler und App-IDs.*

Der Mixer unterstützt zehn unabhängige Quellen innerhalb von `AUDIO.SYS`, sechs Quellen im nativen Fallback sowie eine gemeinsame Master-Lautstärke.

## 4. DSOUND.DLL

Die DirectSound-Basisimplementierung verwendet COM-artige Interfaces und virtuelle Methodentabellen.

```cpp
IDirectSound
IDirectSoundBuffer
```

Unterstützte Funktionen sind unter anderem:

```cpp
DirectSoundCreate();

CreateSoundBuffer();
SetCooperativeLevel();

Lock();
Unlock();

Play();
Stop();

SetVolume();
SetPan();
SetCurrentPosition();

GetCurrentPosition();
GetStatus();

AddRef();
Release();
```

Zusätzlich steht die ReactOS-DE-spezifische Funktion `DirectSoundPump()` für die kooperative Verarbeitung der Audiopuffer zur Verfügung.

Die vollständige DirectSound-Kompatibilität mit Windows XP ist noch nicht erreicht.

## 5. WINMM.DLL – Pufferverwaltung

Die bisherige WinMM-Implementierung wurde deutlich erweitert.

| Eigenschaft | Stage 189 | Stage 190 |
|---|---:|---:|
| Ausstehende WAVEHDR-Puffer | 1 | 8 |
| Pufferverwaltung | Einfach | FIFO |
| Maximale Puffergröße | 1 PCM-Block | 1 MiB |
| Funktions-Callbacks | Nein | Ja |
| Automatische Blockaufteilung | Nein | Ja |
| `waveOutPoll()` | Nein | Ja |

Folgende Callback-Nachrichten werden unterstützt:

```c
#define WOM_OPEN  0x03BB
#define WOM_CLOSE 0x03BC
#define WOM_DONE  0x03BD
```

![WinMM – FIFO Buffer Queue](grafiken/03_winmm_fifo.svg)

**Einschränkung:** Die Verarbeitung erfolgt derzeit kooperativ. Vollständig asynchrone Windows-kompatible Thread-, Event- und Window-Callbacks sind noch nicht implementiert.

## 6. Neue Audio-Systemaufrufe

Die vorhandene PCM-Schnittstelle wurde additiv erweitert.

```c
#define PCM190_STREAM_CTL     9
#define PCM190_MASTER_CTL    10
#define PCM190_SOURCE_LIST   11
#define PCM190_SOURCE_CTL    12

#define PCM190_CAPTURE_START 13
#define PCM190_CAPTURE_READ  14
#define PCM190_CAPTURE_STOP  15
```

Die Stereo-Lautstärke wird kompakt in einem 32-Bit-Wert gespeichert.

![Bitbelegung der Stereo-Lautstärke](grafiken/04_gain_bits.svg)

Beispiel für 75 % links und 50 % rechts:

```c
unsigned gain = 75 | (50 << 8);
```

Stummschalten:

```c
gain |= PCM190_MUTE;
```

## 7. Audioaufnahme mit AC’97

`AUDIOTST.EXE` unterstützt jetzt auch die Aufnahme von Audiodaten und deren Speicherung als WAV-Datei auf FAT32.

```dos
AUDIOTST.EXE /REC 5 C:\REC190.WAV
```

Die Datei enthält fünf Sekunden aufgenommene PCM-Samples.

| Eigenschaft | Wert |
|---|---|
| Abtastrate | 48.000 Hz |
| Auflösung | 16 Bit |
| Kanäle | Stereo |
| Format | RIFF/WAVE PCM |
| Aufnahmequelle | Line-in |
| Aufnahmedauer | 1–60 Sekunden |

Anschließend kann die Datei wiedergegeben werden:

```dos
AUDIOTST.EXE /PLAY C:\REC190.WAV
```

Vorhandene Dateien werden nicht überschrieben. Der WAV-Header wird nach jedem erfolgreich geschriebenen Audioblock aktualisiert.

Der Aufnahmepfad arbeitet momentan mit Polling und kann deshalb noch Aufnahmelücken verursachen.

## 8. Intel-HDA-Audiotreiber

Der neue Treiber enthält eine erste Unterstützung für Intel High Definition Audio:

- PCI-Geräteerkennung.
- MMIO-Registerzugriff.
- Codec-Erkennung und Immediate Commands.
- DAC- und Pin-Konfiguration.
- Buffer Descriptor List (BDL).
- Acht DMA-Ausgabepuffer.
- LPIB-Positionsüberwachung.
- Gemeinsame Verwendung des Software-Mixers.

Zum experimentellen Testen unter QEMU kann anstelle des AC’97-Gerätes folgende Gerätekonfiguration verwendet werden:

```bash
-device intel-hda \
-device hda-output,audiodev=audio0
```

`AUDIOTST.EXE` unterscheidet folgende Backends:

| Backend | Audiotreiber |
|---:|---|
| 0 | Kein Audiogerät |
| 1 | AC’97 |
| 2 | Intel HDA |

Der HDA-Treiber wurde kompiliert und seine DMA-Ringverwaltung mit simulierten Registern getestet. Der tatsächliche Hardwarebetrieb ist noch nicht bestätigt.

## 9. MODPLAY.EXE – Amiga-Musikplayer

Der Player verwendet vier unabhängige emulierte Paula-Audiokanäle.

![Paula-Audiokanäle und Stereo-Routing](grafiken/05_paula.svg)

Unterstützt werden vierkanalige MOD-Dateien mit 31 Samples, Pattern-Sequenzen, Sample-Loops, Tempo- und Geschwindigkeitssteuerung sowie grundlegende Tracker-Effekte wie Arpeggio, Portamento und Volume Slide.

```dos
MODPLAY.EXE D:\DBASE\DEMO190.MOD
```

Mit `CTRL+C` kann die Wiedergabe beendet werden.

Der Player ist eine eigenständige Ring-3-Anwendung für die dBASE- und DOS-Konsole. Eine separate grafische Integration in die Amiga Workbench ist noch nicht enthalten.

## 10. SIDPLAY.EXE – Commodore-64-Musikplayer

Der SID-Player besitzt einen eigenen begrenzten MOS-6502-Subroutineninterpreter für die Ausführung der INIT- und PLAY-Routinen unterstützter PSID-Dateien.

![SID-Player Verarbeitungskette](grafiken/06_sidplayer.svg)

Wiedergabe des ersten Titels:

```dos
SIDPLAY.EXE D:\DBASE\DEMO190.SID 1
```

Die Unterstützung umfasst die drei SID-Stimmen, Dreieck-, Sägezahn-, Puls- und Rauschsignale sowie die bereits entwickelten Ringmodulations- und Synchronisationsfunktionen.

Der Player unterstützt zunächst geeignete Single-SID-PSID-Dateien. RSID, Multi-SID und Programme, die eine vollständige C64-Hardwareemulation benötigen, werden noch nicht unterstützt.

## 11. Dynamische DMA-Speicherverwaltung

Die bisher statisch reservierten DMA-Puffer wurden aus dem nativen BSS-Bereich ausgelagert.

Der Physical Memory Manager stellt fünf zusammenhängende physische Speicherseiten bereit.

![Physischer DMA-Speicher – 20 KiB](grafiken/07_dma_seiten.svg)

Die Seiten bleiben während der Boot-Sitzung für die Audiotreiber reserviert.

### Verbesserung der BSS-Speicherreserve

![BSS-Speicherreserve Stage 189 und Stage 190](grafiken/08_bss_reserve.svg)

| Stage | BSS belegt | BSS frei |
|---|---:|---:|
| 189 | 253.328 / 262.144 Bytes | 8.816 Bytes |
| 190 | 237.856 / 262.144 Bytes | 24.288 Bytes |

Zusätzliche BSS-Reserve: **15.472 Bytes**. Freie BSS-Reserve: **2,75-fach** gegenüber Stage 189.

## 12. Kompilieren und Testen

Wie bisher bleibt Stage 30 der Einstiegspunkt des Build-Systems.

```bash
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Die interne Versionskennung lautet **Stage 190**.

Beim ISO-Build werden automatisch folgende synthetische Audio-Testdateien erzeugt:

```text
D:\DBASE\
├── TONE189.WAV
├── DEMO190.MOD
└── DEMO190.SID
```

### Automatisierte Hosttests

```bash
python -m unittest -v test_audio190.Audio190 test_audio187.Audio187 test_audio188.Audio188 test_audio189.Audio189
```

![16 von 16 Hosttests bestanden](grafiken/09_hosttests.svg)

| Build-Prüfung | Ergebnis |
|---|---|
| AUDIO.SYS | Erfolgreich |
| WINMM.DLL | Erfolgreich |
| DSOUND.DLL | Erfolgreich |
| SNDVOL32.EXE | Erfolgreich |
| AUDIOTST.EXE | Erfolgreich |
| MODPLAY.EXE | Erfolgreich |
| SIDPLAY.EXE | Erfolgreich |
| Nativer i386-Kernel | 121.996 Bytes |
| Ring-3-Supervisor | 117.243 Bytes |
| PE32-Buildkette | 60 PE-Images |
| ZIP-Integritätsprüfung | Bestanden |
| Vollständiger BIOS-Build | NASM fehlt |
| QEMU-Laufzeitprüfung | Noch ausstehend |

NASM, QEMU und xorriso stehen in der Entwicklungsumgebung nicht zur Verfügung. Deshalb konnten insbesondere die tatsächliche Audioaufnahme, die hörbare Wiedergabe, die grafische Bedienung und der HDA-Hardwarebetrieb nicht abschließend verifiziert werden.

Die ausführliche technische Dokumentation einschließlich aller Kompatibilitätsgrenzen befindet sich im Quellcodearchiv:

```text
docs/STAGE190_AUDIO_MULTIMEDIA.md
```

## 13. Nächste sinnvolle Erweiterungen – Stage 191

- Präemptiver Audiothread und vollständige asynchrone WinMM-Callbacks.
- `waveInOpen`, `waveInStart`, `waveInAddBuffer` und `waveInClose`.
- Kontinuierliche Audioaufnahme mittels DMA-Ringpuffer.
- `SNDREC32.EXE` – grafischer Audiorecorder im Windows-95-Stil.
- Vollständige DirectSound-Pufferverwaltung.
- `WINAMP.EXE` – grafischer Multimedia-Player.
- MP3-, OGG- und FLAC-Decoder.
- Grafischer MOD-Player für die Amiga Workbench.
- Erweiterte 6510- und CIA-Emulation für RSID-Dateien.
- Intel-HDA-Aufnahme und komplexeres Codec-Routing.
- Persistente Lautstärke- und Audiogeräteeinstellungen in der Registry.

---

## Nachtrag – Stage 190 Fix 1 (10.12.2026)

Die obigen Kapitel dokumentieren den ursprünglichen Stand. Anschließend wurden zwei Probleme in der ReactOS-DE-GUI gemeldet: AUDIOTST.EXE spielt keinen Ton ab und SNDVOL32.EXE öffnet kein Control-Fenster.

Der Fensterfehler ist im Quellcode eindeutig nachgewiesen: `boot_panel159()` verwarf Fenstertyp 15, obwohl der Mixer diesen Typ verwendet. Fix 1 korrigiert die Zulassung; Typ 14 bleibt der Dateiauswahl vorbehalten.

Die GUI-Konsole akzeptiert nun den korrekten absoluten Pfad `D:\WIN32\APPS\AUDIOTST.EXE`. Ein Aufruf ohne Parameter startet in Fix 1 den 440-Hz-Testton (statt nur den Status anzuzeigen); `/STATUS` zeigt die Diagnose ohne Ton. `/TEST` funktioniert weiterhin und liefert zusätzlich den Treiber-/Backend-Status vor dem Test. Dies ist eine bewusste Änderung der bisherigen Standardaktion auch in dBASE, kein Nachweis einer reparierten Hardwareausgabe. Ob bei einem expliziten `/TEST` ein weiterer Audiofehler vorliegt, muss im Gast geprüft werden.

Die 16 bisherigen und drei neue Hostprüfungen sind bestanden. Die PE32-Buildkette und der separat gelinkte Ring-3-Supervisor sind erfolgreich. Kein BIOS-/ISO-Build und kein QEMU-Laufzeittest mangels NASM, xorriso und QEMU.

```dos
AUDIOTST.EXE /STATUS
AUDIOTST.EXE /TEST
AUDIOTST.EXE /PLAY D:\DBASE\TONE189.WAV
SNDVOL32.EXE
```

Der korrigierte Quellstand wird separat als `ReactOS_DE_Stage190_fix1_gui_audio.zip` ausgeliefert.
