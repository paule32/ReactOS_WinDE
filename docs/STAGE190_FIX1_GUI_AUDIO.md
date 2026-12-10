# Stage 190 Fix 1 – GUI-Audio und Lautstaerkemixer

Basis: unveraendertes Quellcodearchiv ReactOS_DE_Stage190_audio_multimedia.zip.

## SNDVOL32.EXE

Der Window Manager verwendet Typ 15. Die Pruefung in boot_panel159() akzeptierte zuvor nur Typ 3 bis 14 und zerstoerte deshalb das Mixerfenster nach fehlgeschlagenem panel_reset159(). Jetzt wird Typ 15 zugelassen; Typ 14 bleibt fuer den Dateiauswahldialog reserviert. Die gemeinsame Funktion panel159_valid_kind() wird vom Supervisor verwendet. SNDVOL32 verwendet die gemeinsame Typkonstante.

## AUDIOTST.EXE

Der bisherige Aufruf ohne Parameter zeigte nur den Status und spielte absichtlich keinen Ton. Fix 1 aendert diese Standardaktion in beiden Umgebungen: Ohne Parameter wird nach der Backend-Diagnose der 440-Hz-Testton gestartet. /STATUS zeigt ausschliesslich den Status; /TEST startet weiterhin explizit den Ton. Die Meldungen unterscheiden fehlenden PCM-Dienst, fehlendes Audiobackend und fehlgeschlagenen Teststart. Der GUI-DOS-Parser akzeptiert auch D:\WIN32\APPS\AUDIOTST.EXE /TEST; unbekannte Verzeichnisse werden nicht stillschweigend akzeptiert.

Ein tatsaechlicher Hardwarefehler bei explizitem /TEST konnte hier nicht reproduziert werden. Die Aenderungen am Start und an den Diagnosemeldungen sind keine Bestaetigung, dass die Tonausgabe im Gast repariert ist. Die Treiberlogik wurde nicht auf Verdacht geaendert.

## Tests

```sh
python -m unittest -v test_audio190_gui_fix.Audio190GuiFix test_audio190.Audio190 test_audio187.Audio187 test_audio188.Audio188 test_audio189.Audio189
```

19/19 gezielte Hosttests bestanden; drei neue Pruefungen fuer GUI-Kommando/Status/STEP, AUDIOTST-Start/Status/Backend-Fehler und die Supervisor-Typpruefung. Hardware und GUI-Ausfuehrung sind nicht emuliert. Die PE32-Buildkette und der separat gelinkte Ring-3-Supervisor (117243 Bytes bei 0x111180) bauten erfolgreich. NASM, QEMU und xorriso fehlen. Kein vollstaendiges BIOS-Image oder ISO erstellt, keine Gast-Laufzeitpruefung.

## Gasttest nach vollstaendigem Neu-Build

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Start > Program > Accessories > Volume Control bzw. SNDVOL32.EXE in der grafischen DOS-Konsole. Fuer Audio:

```dos
AUDIOTST.EXE /STATUS
AUDIOTST.EXE /TEST
AUDIOTST.EXE /PLAY D:\DBASE\TONE189.WAV
```

Bei weiterhin fehlendem Ton die komplette Ausgabe von /STATUS und /TEST sowie den QEMU-Audio-Geraeteparameter und die Debug-Ausgaben PCM188/AUDIO189 bereitstellen. Erwartet beim funktionierenden AC97-Test: 200 abgeschlossene DMA-Bloecke, Peak 4000, Errors 0. Auch bei diesen Werten muss der Ton am Host separat geprueft werden.
