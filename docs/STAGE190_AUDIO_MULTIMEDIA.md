# ReactOS DE – Stage 190: Audio & Multimedia

Stage 189 (`ReactOS_DE_Stage189_audio_stack.zip`) ist der verbindliche Ausgangsstand. Der Build-Einstieg bleibt `--stage 30`, die interne Kennung ist Stage 190. `AUDIO.SYS`, WinMM, die bisherigen Diagnosebefehle und die C64-/Paula-Funktionen bleiben erhalten.

## Neuerungen und Grenzen

| Komponente | Implementierung | Grenze |
|---|---|---|
| `DSOUND.DLL` | PE32, `DirectSoundCreate`, COM-artige Device-/Buffer-VTables, Lock/Unlock einschließlich Ringende, Play/Stop/Loop, Gain/Pan | Ein Secondary Buffer pro Prozess, 48 kHz/s16/Stereo, kooperativer `DirectSoundPump`; keine vollständige Windows-DirectSound-Implementierung, kein 3D-Sound, keine gleichzeitige WinMM- und DirectSound-Ausgabe desselben Prozesses |
| `WINMM.DLL` | Acht ausstehende WAVEHDRs, je bis 1 MiB, FIFO, Aufteilung in 480-Frame-Blöcke; `WOM_OPEN`, `WOM_DONE`, `WOM_CLOSE` mit `CALLBACK_FUNCTION` | Expliziter kooperativer `waveOutPoll`; keine Kernel-Threads, Window-/Event-/Thread-Callbacks oder garantierte Benachrichtigung zum tatsächlichen Hardware-Wiedergabeende. Eine vollständige native asynchrone Windows-Kompatibilität ist noch nicht erreicht. |
| `SNDVOL32.EXE` | Eigenständige grafische Ring-3-Anwendung, Win95-Farben, Master, einzelne Quellen, L/R-Schieber und Mute, Startmenü Program > Accessories > Volume Control | Fenstertyp 15; 14 bleibt der Dateiauswahl vorbehalten. Quellen werden als App-ID statt EXE-Name dargestellt. Live-GUI noch nicht in QEMU geprüft. |
| Mixer | L/R je 0–100 %, unabhängige Quellen, Master, Mute | Bis zehn Quellen im Modul, sechs im nativen Fallback; eine Quelle pro Prozess. Änderungen betreffen noch nicht gemischte Daten. |
| AC97-Aufnahme | Line-in, 48 kHz, Stereo, s16, exklusiver Aufnahmebesitzer, DMA-Block und geprüfter Ring-3-Copyout, WAV-Datei auf FAT32 | Polling-Einzelblock, dadurch mögliche Lücken. Kein Mikrofon-/Line-in-Auswahlmenü oder WaveIn-API. Keine Hardwareprüfung. |
| Intel HDA | Intel PCI-Klasse 04:03, MMIO-Fenster, Immediate Commands, Codec-Erkennung, direkte DAC/Pin-Verbindung, 8 BDL-Einträge, 48 kHz/s16/Stereo | Experimenteller Polling-Ausgabepfad für einfache Codec-Topologien; komplexes Routing, HDA-Aufnahme und tatsächlicher QEMU-/Hardwarebetrieb nicht bestätigt. AC97 wird bevorzugt, wenn vorhanden. |
| `MODPLAY.EXE` | Ring-3 ProTracker/MOD, 31 Samples, vier Paula-Kanäle, PAL-Sample-Takt, Stereo, Loop, Speed/BPM; Effekte 0/1/2/3/9/A/B/C/D/F in Basisform | M.K., M!K!, 4CHN; keine vollständige ProTracker-Effekt-/Finetune-Emulation. Dateigröße bis 1 MiB. Start aus dBASE/DOS, kein separater Workbench-Player. |
| `SIDPLAY.EXE` | PSID-Header, eingebetteter begrenzter 6502-Subroutineninterpreter, drei SID-Stimmen, Ringmodulation/Hard Sync, Modell 6581/8580, Titelnummer | Einzel-SID-PSID mit expliziter Play-Adresse; keine RSID-, ROM-/VIC-/CIA-IRQ-, Bankumschaltung oder nicht dokumentierten Opcodes. Decimal-ADC/SBC wird abgelehnt; CIA-Speed wird mit fest 60 Hz angenähert. Der Ring-3-Filter ist eine Integer-Annäherung, um x87-Kontextabhängigkeiten zu vermeiden. |
| DMA-Speicher | Fünf zusammenhängende physische PMM-Seiten (20 KiB) bei Boot; 16 KiB für Ausgabe, 4 KiB für Aufnahme; an AUDIO.SYS weitergereicht | Für die Boot-Sitzung gepinnt, nicht auslagerbar und nicht zur Laufzeit freigegeben. Keine statische native BSS-DMA-Reserve mehr. |

## Audio-Schnittstellen

`src/userland/shell32/pcm.h` behält ABI 1 und erweitert die Operationen 9–15. Bei Gain gilt `L | (R << 8) | MUTE`, L/R in Prozent, MUTE = Bit 16. `UINT32_MAX` fragt den Wert ab. Der Supervisor ersetzt bei prozessbezogenen Operationen die Owner-ID durch die tatsächliche Adresse des Adressraums. DMA-Adressen bleiben Kernel-intern.

- `PCM190_STREAM_CTL`: eigene Quelle abfragen/setzen.
- `PCM190_MASTER_CTL`: Master-Gain abfragen/setzen.
- `PCM190_SOURCE_LIST`: Mixerquellen enumerieren.
- `PCM190_SOURCE_CTL`: eine enumerierte Quelle abfragen/setzen.
- `PCM190_CAPTURE_START/READ/STOP`: exklusiver Aufnahmestrom.

Der bisherige `PCM189_VOLUME`-Befehl bleibt als globaler skalarer Lautstärkeregler erhalten, einschließlich der Stage-189-WinMM-Funktionen `waveOutSetVolume`/`waveOutGetVolume`. Quellenbezogene L/R-Regelung erfolgt über die neuen PCM-Operationen und SNDVOL32. `WINMM.DLL` verarbeitet mehrere Puffer, jedoch weiterhin nur einen geöffneten WaveOut-Handle pro Prozess. Ein Callback darf nicht reentrant einen neuen Puffer anstellen; der Client soll dies anschließend im Eventloop tun. Header und PCM-Daten bleiben bis zur Abschlussmeldung beim Client reserviert.

Die interne Modul-ABI für AUDIO.SYS steigt auf Version 2, da zusätzlich die HDA-MMIO-Adresse und der gemeinsame dynamische DMA-Speicher übergeben werden. Ein Mischen alter und neuer Kerneltreiber ist nicht vorgesehen; neu bauen.

## Build unter MSYS2

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Das ISO enthält automatisch selbst erzeugte, frei verwendbare synthetische Dateien `D:\DBASE\TONE189.WAV`, `D:\DBASE\DEMO190.MOD` und `D:\DBASE\DEMO190.SID`. `DSOUND.DLL` und die Musikplayer werden in `/DBASE`, SNDVOL32 in `/WIN32/APPS`, AUDIOTST in beiden Bereichen abgelegt.

## Gasttests

In der dBASE- oder grafischen DOS-Konsole:

```dos
AUDIOTST.EXE
AUDIOTST.EXE /TEST
AUDIOTST.EXE /VOL 60
AUDIOTST.EXE /PLAY D:\DBASE\TONE189.WAV
MODPLAY.EXE D:\DBASE\DEMO190.MOD
SIDPLAY.EXE D:\DBASE\DEMO190.SID 1
AUDIOTST.EXE /REC 5 C:\REC190.WAV
AUDIOTST.EXE /PLAY C:\REC190.WAV
```

`Ctrl+C` beendet einen laufenden Player. Die Aufnahme benötigt ein beschreibbares FAT32-Laufwerk und eine tatsächlich verfügbare Aufnahmequelle. Eine bestehende Zieldatei wird nicht überschrieben; der WAV-Header wird nach jedem erfolgreich geschriebenen Block aktualisiert. Der WAV-Ausgabebackend von QEMU dient zur Ausgabeaufzeichnung, nicht als Mikrofoneingang.

Im grafischen Desktop: `Start > Program > Accessories > Volume Control`. Mit einem zweiten DOS-Fenster kann eine weitere Quelle gestartet werden, um unabhängige Lautstärke/Mute zu testen. Im Mixer wählt die Maus die L/R-Position oder Mute; Pfeiltasten wählen die Zeile, +/- ändern den Pegel, M schaltet stumm und C zentriert die Balance.

AC97 bleibt die bevorzugte Testkonfiguration. Alternativ kann mit einem geeigneten QEMU-Audiobackend `-device intel-hda -device hda-output,audiodev=audio0` statt AC97 getestet werden. `AUDIOTST.EXE` zeigt Backend 1 (AC97) oder 2 (HDA). Dies ist eine vorgeschlagene Gastprüfung, kein bestätigtes Testergebnis.

## Reproduzierbare Hosttests

```sh
python -m unittest -v test_audio190.Audio190 test_audio187.Audio187 test_audio188.Audio188 test_audio189.Audio189
```

16/16 Tests bestanden: 6 neue Stage-190-Tests und 10 gezielte Stage-187–189-Regressionstests. Die HDA-Registerprüfung simuliert lediglich den DMA-Ring/LPIB, die AC97-Aufnahmeprüfung simuliert Port-I/O. Beide ersetzen keine Hardwareprüfung. Die Tests verwenden synthetische Musikdateien und keine fremden Musikaufnahmen.

Build in der Entwicklungsumgebung: 60 PE-Images einschließlich des Ring-3-Shellsatzes vorhanden, die neuen/erweiterten PE32-Dateien erfolgreich gelinkt; AUDIO.SYS gelinkt. Nativer i386-Kernel: Code 121.996 / 196.608 Bytes; BSS 237.856 / 262.144 Bytes, Reserve 24.288 Bytes (Stage 189: 8.816). Supervisor mit vorgegebenem Test-Basiswert 0x111180 separat gelinkt. Das ist keine Validierung der endgültigen BIOS-Boot-Adressen.

Der vollständige BIOS-Build stoppt beim Werkzeugcheck: NASM fehlt. QEMU und xorriso fehlen ebenfalls. Daher wurden das Booten, die hörbare Wiedergabe/Audioaufnahme, die GUI-Mausbedienung und der Hardware-HDA-Pfad nicht geprüft. Keine ISO-Datei und keine vorgetäuschten Gastresultate werden ausgeliefert.
