# ReactOS DE – Stage 189: Audio Stack

Stage 189 wurde auf Grundlage Deiner hochgeladenen Stage 188 implementiert. Die bestehende Verzeichnisstruktur und sämtliche ursprünglichen Dateien wurden beibehalten.

> **ReactOS_DE_Stage189_audio_stack.zip**  
> Vollständiger Quellcode · 1,98 MB  
> 25 geänderte Dateien · 15 neue Dateien · 0 entfernte Dateien  
> **12 Tests bestanden**

[Stage 189 herunterladen](../ReactOS_DE_Stage189_audio_stack.zip)

## 1. Implementierte Erweiterungen

| Erweiterung | Status |
|---|---|
| `AUDIO.SYS` – eigenständiger PE32-Kerneltreiber | ✅ Implementiert |
| `AUDIOTST.EXE` – Ring-3-Diagnoseanwendung | ✅ Implementiert |
| Software-Audiomixer | ✅ Implementiert |
| Gemeinsame Lautstärkeregelung | ✅ Implementiert |
| `WINMM.DLL` | ✅ Basisversion |
| WAV-Wiedergabe | ✅ Implementiert |
| Amiga-Paula-Audioemulation | ✅ 4 Kanäle |
| SID-Ringmodulation | ✅ Implementiert |
| SID-Oszillatorsynchronisation | ✅ Implementiert |
| MOS 6581 und MOS 8580 | ✅ Filtermodelle |

Alle Erweiterungen sind im Quellcode integriert. Die vollständige Laufzeitprüfung innerhalb von QEMU steht noch aus.

## 2. Neue Audioarchitektur

![Audioarchitektur mit Ring 3, Ring 0, WINMM.DLL, AUDIO.SYS und AC’97](grafiken/01_audioarchitektur.svg)

Der bisherige native Audiotreiber bleibt als Fallback erhalten. Dadurch steht die Audiofunktionalität grundsätzlich auch dann zur Verfügung, wenn `AUDIO.SYS` nicht geladen werden kann.

## 3. AUDIO.SYS und Software-Mixer

Der Treiber unterstützt jetzt:

- Bis zu zehn unabhängige Audioquellen.
- Gleichzeitige Audioausgabe mehrerer Anwendungen.
- Prozessbezogene Audioquellen.
- Gemeinsame Lautstärkeregelung von 0 bis 100 %.
- PCM-Ausgabe mit 48.000 Hz, 16 Bit, Stereo.
- Separate Audio-Warteschlangen.
- Begrenzung auf den gültigen 16-Bit-Wertebereich.
- AC’97-DMA-Ausgabe.

Ein Überlaufen des Wertebereiches beim Mischen mehrerer Audioquellen wird durch Sättigung verhindert.

### Funktionsprinzip des Software-Mixers

![Drei PCM-Quellen und gemischtes Mastersignal bei 75 Prozent Lautstärke](grafiken/02_software_mixer.svg)

*Statische Veranschaulichung des Mischprinzips, keine Live-Ausgabe des Treibers. Die ursprüngliche interaktive Grafik ist hier mit allen drei Quellen aktiviert und Master Volume 75 % dargestellt.*

## 4. WINMM.DLL

Die erste Implementierung der Windows-Multimedia-Schnittstelle enthält folgende Funktionen:

```c
waveOutGetNumDevs();
waveOutOpen();
waveOutClose();

waveOutPrepareHeader();
waveOutUnprepareHeader();

waveOutWrite();
waveOutReset();

waveOutSetVolume();
waveOutGetVolume();
```

Damit können PE32-Anwendungen über eine einheitliche Schnittstelle Audiodaten ausgeben, ohne direkt auf die AC’97-Hardware zugreifen zu müssen.

Die DLL exportiert sowohl die normalen Windows-Funktionsnamen als auch die entsprechenden dekorierten `stdcall`-Namen.

**Einschränkung:** Es handelt sich zunächst um eine WinMM-Basisimplementierung, noch nicht um eine vollständige Windows-XP-kompatible WinMM-DLL. Insbesondere fehlen asynchrone Callbacks und mehrere gleichzeitig ausstehende Puffer pro Handle.

## 5. AUDIOTST.EXE

Die Diagnoseanwendung läuft eigenständig als PE32-Ring-3-Anwendung und ist sowohl für die dBASE-Umgebung als auch für die grafische Eingabekonsole vorgesehen.

| Kommando | Funktion |
|---|---|
| `AUDIOTST.EXE` | Audiostatus anzeigen |
| `AUDIOTST.EXE /TEST` | Testton ausgeben |
| `AUDIOTST.EXE /VOL 50` | Lautstärke auf 50 % setzen |
| `AUDIOTST.EXE /PLAY C:\MUSIC.WAV` | WAV-Datei wiedergeben |
| `AUDIOTST.EXE /PAULA` | Paula-Kanäle testen |
| `AUDIOTST.EXE /PAULAOFF` | Paula-Wiedergabe stoppen |

Der Status zeigt außerdem an, welcher Treiber verwendet wird:

```text
Driver: AUDIO.SYS
```

Oder bei Verwendung des Fallback-Treibers:

```text
Driver: native fallback
```

## 6. WAV-Wiedergabe

Folgende WAV-Formate werden unterstützt:

| Eigenschaft | Unterstützt |
|---|---|
| Dateiformat | RIFF/WAVE |
| Kodierung | Unkomprimiertes PCM |
| Kanäle | Mono und Stereo |
| Auflösung | 8 und 16 Bit |
| Abtastraten | 8.000 bis 48.000 Hz |
| Dateizugriff | FAT32 und ISO-Dateisystem |

Beim ISO-Build wird automatisch eine dreisekündige WAV-Testdatei erzeugt. Diese testet nacheinander den linken, rechten und beide Audiokanäle.

```dos
AUDIOTST.EXE /PLAY D:\DBASE\TONE189.WAV
```

## 7. Amiga-Paula-Audioemulation

![Vier unabhängige Paula-Audiokanäle AUD0 bis AUD3](grafiken/03_paula.svg)

Jeder der vier Paula-Kanäle besitzt eine unabhängige Frequenzsteuerung, Lautstärke, Sample-Position und Wiederholungsfunktion. Die Frequenzberechnung orientiert sich am PAL-Takt.

In der Amiga-Umgebung stehen folgende Kommandos zur Verfügung:

```text
PAULA
PAULA OFF
```

Die Paula-Emulation ist zunächst eine funktionale Audioemulation und noch keine vollständige taktgenaue Nachbildung sämtlicher Paula-Hardware-, DMA- und Interruptregister.

## 8. SID-Erweiterungen

### Ringmodulation und Hard Sync

Die drei SID-Oszillatoren können sich nun gegenseitig beeinflussen.

![SID-Oszillatoren: Voice 3 → Voice 1 → Voice 2 → Voice 3](grafiken/04_sid.svg)

### Unterschiedliche SID-Modelle

| Eigenschaft | MOS 6581 | MOS 8580 |
|---|---|---|
| Filtermodell | Nichtlinearer Verlauf | Gleichmäßigerer Verlauf |
| Grenzfrequenzkennlinie | Eigene Kennlinie | Eigene Kennlinie |
| Ringmodulation | Ja | Ja |
| Hard Sync | Ja | Ja |

In der C64-BASIC-Umgebung kann das gewünschte SID-Modell ausgewählt werden:

```basic
SIDMODEL 6581
SIDMODEL 8580
```

Das aktuelle Modell lässt sich ebenfalls abfragen:

```basic
SIDMODEL
AUDIOINFO
SOUNDTEST
```

Standardmäßig wird der MOS 8580 verwendet. Die Filterkennlinien sind softwareseitige Annäherungen, keine messtechnisch kalibrierten Transistormodelle.

## 9. Kompilieren unter MSYS2

Wie bisher bleibt Stage 30 der Build-Einstiegspunkt für den aktuellen Entwicklungsstand.

```bash
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Die interne Versionskennung wurde auf **Stage 189** aktualisiert.

Für die QEMU-Audioaufzeichnung können weiterhin folgende Parameter verwendet werden:

```bash
-audiodev wav,id=audio0,path=stage189-audio.wav,out.frequency=48000,out.channels=2,out.format=s16 \
-device AC97,audiodev=audio0
```

## 10. Build- und Testergebnisse

![Gezielte Hosttests: 12 von 12 bestanden; entfernte Bestandsdateien: 0](grafiken/05_testuebersicht.svg)

### Nativer Kernel – Speicherbelegung

![Codebereich: 59,79 Prozent belegt; BSS-Speicherbereich: 96,64 Prozent belegt](grafiken/06_speicherbelegung.svg)

| Speicherbereich | Belegt | Kapazität | Auslastung | Frei |
|---|---:|---:|---:|---:|
| Codebereich | 117.556 Bytes | 196.608 Bytes | 59,79 % | 79.052 Bytes |
| BSS-Speicherbereich | 253.328 Bytes | 262.144 Bytes | 96,64 % | 8.816 Bytes |

| Prüfung | Ergebnis |
|---|---|
| PE32-Treiber-Build | Erfolgreich |
| WINMM.DLL-Build | Erfolgreich |
| AUDIOTST.EXE-Build | Erfolgreich |
| Nativer i386-Kernel-Build | Erfolgreich |
| Ring-3-Shell-Build | Erfolgreich |
| Software-Mixer-Tests | Bestanden |
| Paula-Tests | Bestanden |
| SID-Tests | Bestanden |
| WAV-Parser-Tests | Bestanden |
| WinMM-Tests | Bestanden |
| ZIP-Integritätsprüfung | Bestanden |
| Vollständiger Boot-Image-Build | NASM fehlt |
| QEMU-Laufzeitprüfung | Noch nicht durchgeführt |

**Wichtig:** Die native BSS-Speicherreserve ist mittlerweile relativ klein. Ich habe deshalb den nativen Fallback-Mixer kleiner dimensioniert als den Mixer innerhalb von `AUDIO.SYS`. Außerdem konnte ich mangels NASM, QEMU und xorriso in meiner Testumgebung kein vollständiges bootfähiges ISO erstellen oder die tatsächliche hörbare Audioausgabe verifizieren.

Die ausführliche technische Dokumentation befindet sich im Archiv unter:

```text
docs/STAGE189_AUDIO_STACK.md
```

## 11. Nächste sinnvolle Erweiterungen – Stage 190

- `DSOUND.DLL` – DirectSound-Kompatibilität.
- Vollständige asynchrone WinMM-Pufferverwaltung.
- `SNDVOL32.EXE` – grafischer Lautstärkemixer im Windows-95-Stil.
- Individuelle Lautstärkeregelung pro Anwendung.
- Stereo-Balance und Mute-Funktion.
- Audioaufnahme über AC’97.
- Intel-HDA-Audiotreiber.
- Amiga-MOD-Player unter Verwendung der vier Paula-Kanäle.
- SID-Datei-Player.
- Dynamische Speicherallokation für Audio-DMA-Puffer zur Entlastung des nativen BSS-Bereichs.

---

**Download des vollständigen Projektes:**

[ReactOS_DE_Stage189_audio_stack.zip herunterladen](../ReactOS_DE_Stage189_audio_stack.zip)
