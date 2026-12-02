# Stage 30 Fix 18 – Registry-Speicherung und ATA-Wiederanlauf

Verbindliche Basis: `reactos-de-stage30-fix17.zip`. Das Bootlayout (192 KiB
NASM-Kernel), das 64-KiB-C-Modulbudget, die Fensterverwaltung, die nativen
Retro-Oberflächen und das FAT32-Abbildformat bleiben erhalten.

## Gemeldeter Fehler

Bei einem Fehler der Registry-Speicherung wiederholt `native_idle` den
Versuch alle 100 PIT-Ticks (ca. eine Sekunde) und meldet stets nur
`NATIVE REGISTRY SAVE ERROR`. Aus dieser Meldung allein kann nicht zwischen
ungültigem RAM-Snapshot, fehlgeschlagenem FAT32-/ATA-Zugriff und Fehler beim
Commit unterschieden werden. Der konkrete Auslöser auf dem gemeldeten
QEMU-System ist ohne das dortige Abbild und die neue Diagnose nicht bestätigt.

Im ATA-Treiber wurde zusätzlich eine reproduzierbare Wiederanlaufschwäche
gefunden: Ein nach einem fehlgeschlagenen ATA-Befehl gesetztes ERR-Bit wurde
schon bei der Auswahl des Laufwerks als Fehler gewertet. Dadurch konnte kein
neuer Befehl ausgegeben werden, obwohl das Laufwerk bereit war. ERR wird
nun ausschließlich bei der Prüfung der Bereitschaft vor einem neuen Befehl
ignoriert. Nach einem neuen Befehl bleiben ERR und DF Fehler; BSY und DRQ
verhindern weiterhin einen unsicheren Wechsel des Laufwerks. Der Cache-Flush
bleibt obligatorisch und sein Fehlschlagen gilt nicht als erfolgreicher Commit.

## Speicherung und Diagnose

- Erfolgreiche bzw. unveränderte Snapshots werden weiterhin im bisherigen
  Sekundenintervall geprüft.
- Bei einem Schreibfehler wird die identische Meldung nicht wiederholt.
  Weitere Versuche erfolgen nach 5, 10, 20, 40 und anschließend 60 Sekunden.
  Die Zeit wird ab Abschluss des vorherigen Versuchs gemessen. Der Timer-
  Überlauf wird durch unsigned Differenzbildung berücksichtigt.
- Ein anderer Fehlercode wird sofort beim nächsten Versuch protokolliert.
- Erfolgreiche Wiederherstellung setzt das normale Intervall zurück und
  meldet `NATIVE REGISTRY SAVE RECOVERED`. Ein tatsächlich neuer Commit meldet
  weiterhin `NATIVE REGISTRY SAVED`.
- Der bisherige RVH1-Hive-Aufbau und die abwechselnden Dateien `HIVEA.DAT`
  und `HIVEB.DAT` bleiben kompatibel. Erst nach gültigem Header-Commit und
  erfolgreichem Flush werden Sequenz und gespeicherter RAM-Snapshot aktualisiert.
- Ein Lesefehler beim Start ist nicht mit einem leeren oder CRC-ungültigen
  Hive gleichzusetzen. Bei einem echten Lesefehler wird das automatische
  Speichern für diese Sitzung gesperrt, damit kein möglicherweise neuerer
  Hive überschrieben wird. FAT32 und die RAM-Registry bleiben verfügbar;
  nach Behebung des Datenträgerproblems ist ein Neustart erforderlich.
  Die letzte gültige Kopie wird nicht gelöscht. Es wird keine automatische
  Formatierung oder Reparatur des vorhandenen FAT32-Abbilds durchgeführt.

Neue Diagnosemeldungen (jeweils Präfix `NATIVE REGISTRY SAVE ERROR: `):

| Suffix | Bedeutung |
| --- | --- |
| INVALID RAM SNAPSHOT | Registry-Struktur ungültig; kein Schreibversuch |
| SEQUENCE LIMIT | Sequenzzähler ausgeschöpft |
| HIVE HEADER I/O | Fehler beim Ungültigmachen des Ziel-Headers |
| HIVE PAYLOAD I/O | Nutzdaten konnten nicht vollständig geschrieben werden |
| HIVE COMMIT I/O | Abschließender Header/Flush fehlgeschlagen |
| HIVE CAPACITY | Unzureichende Hive-Dateigröße |
| HIVE READ I/O AT BOOT - REBOOT AFTER REPAIR | Boot-Lesefehler, Schreiben gesperrt |
| NOT MOUNTED | Kein verbundenes natives FAT32-Volume |

Die I/O-Meldungen lokalisieren die Schreibphase, nicht zwingend das
fehlerhafte ATA-Register. Insbesondere können FAT-Ketten-, Lese-, Schreib-
und Flush-Fehler unter einer dieser Phasen zusammengefasst sein.

## Build und Test

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Das bisherige QEMU-Startkommando und das vorhandene `reactos-de-hdd.img`
können beibehalten werden. Vor Arbeiten am Abbild QEMU vollständig beenden
und eine Sicherungskopie erstellen; kein neues Image über das alte schreiben.

`python -m unittest discover -v`: 111 Tests, 110 bestanden, einer übersprungen
(NASM nicht verfügbar). Sieben neue Tests in `test_registry_recovery30.py`
prüfen die realen C-FAT32-/Hive-Funktionen mit temporären Abbildern und
injizierten Fehlern, die tatsächlichen ATA-Portzugriffs-Routinen mit einem
simulierten Registermodell (einschließlich fehlgeschlagenem Cache-Flush)
sowie die Retry-Instruktionen in der GNU-x86-Hostbrücke. Die letzte gültige
Registry bleibt bei allen drei Schreibphasen erhalten; nach erfolgreichem
Retry wird der neue Snapshot erneut geladen. GCC und Clang/LLD erzeugen
freistehende i386-ELF-Module innerhalb der bisherigen Speichergrenzen.

Der vollständige NASM-/ISO-Build und ein QEMU-Gastlauf konnten nicht ausgeführt
werden, da NASM, xorriso und QEMU hier nicht installiert sind. Daher ist die
Behebung des ursprünglich gemeldeten Datenträgerfehlers im Gast noch offen.
