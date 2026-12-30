# ReactOS DE Stage 355 Fix 1 – RDP-Prüfung beim ISO-Build

Bei einem Neuaufbau mit `--rdp 16` war das Boot-Image erfolgreich erstellt worden. Die anschließende ISO-Prüfung brach mit `RDP mismatch between boot image, build stamp and server PE` ab. Beim Erzeugen des App-Katalogs überschrieb ein Gastpfad den lokalen Build-Pfad. Der Generator fand dort `rdp278.on` nicht und ließ die RDP-Einstellung des Supervisors weg. Der Fix verwendet getrennte Variablen für beide Pfade.

Der SHELL32-Supervisor schreibt die konfigurierte Kontenzahl nun als Build-Metadatum direkt hinter seine API-Tabelle. Der Boot-Builder prüft die Zahl vor dem Packen. Der ISO-Builder gleicht sie mit dem Build-Stempel und der RDP-Serverkonfiguration ab und prüft `RDPSRV.EXE` anhand des im Kernel hinterlegten SHA-256-Fingerabdrucks. Bei einem Konflikt nennt die Fehlermeldung die betroffene Komponente und die jeweiligen Kontenzahlen.

Für die Installation unter MSYS2 die Quellen in die vorhandene Projektkopie übernehmen und den Boot- und ISO-Build gemeinsam neu starten.

```bash
python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
```
