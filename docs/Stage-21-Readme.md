---
layout: default
title: Stage 21 - Registry
---
# Stage 21 - Registry und Konfigurationsverwaltung

Basis: Stage 20. Alle vorherigen Buildziele bleiben erhalten. Stage 21 ist Standard.

![Registry](images/stage21-registry.svg)

## Interne Architektur

`src/kernel/cm/registry.asm` implementiert einen volatilen Configuration Manager fuer vertrauenswuerdige Kernel-Aufrufer. Keine NT-Handles, keine User-Systemdienste und keine persistenten Hives. Schluessel werden ueber numerische IDs und einen Elternknoten adressiert. Namen sind 1 bis 31 druckbare ASCII-Zeichen ohne Slash oder Backslash; der Vergleich ignoriert ASCII-Gross-/Kleinschreibung. IDs werden bis zum Neustart nicht wiederverwendet.

Die initiale Hierarchie ist ROOT, HKEY_LOCAL_MACHINE mit SYSTEM/CurrentControlSet/{Services,Control,Enum}, SOFTWARE und HARDWARE, sowie HKEY_CURRENT_USER mit Software und Environment. Sie enthaelt noch keine echte Treiber- oder Benutzerkonfiguration.

| Routine | Eingabe | Ergebnis |
| --- | --- | --- |
| cm_init | keine | initialisiert einmalig |
| cm_create_key | EAX Eltern-ID, ESI Name | EAX Kind-ID, auch bei vorhandenem Kind |
| cm_open_key | EAX Eltern-ID, ESI Name | EAX Kind-ID |
| cm_enum_key | EAX Eltern-ID, ECX Ordinal (ab 0) | EAX Kind-ID |
| cm_set_value | EAX Key-ID, ESI Name, EDX Typ, ECX Laenge, EDI Daten | EAX 0 |
| cm_query_value | EAX Key-ID, ESI Name, ECX Kapazitaet, EDI Ausgabe | EAX Gesamtlaenge |
| cm_enum_value | EAX Key-ID, ECX Ordinal, EDI 32-Byte-Namenspuffer | EAX 0 |
| cm_delete_value | EAX Key-ID, ESI Name | EAX 0 |
| cm_delete_key | EAX Key-ID | EAX 0, nur leere Nicht-Root-Schluessel |

Alle oeffentlichen Routinen erhalten die allgemeinen Register ausser EAX; CF=1 meldet Fehler, EAX=0. Maskierbare IRQs werden waehrend der Operation gesperrt und der vorherige IF-Zustand wiederhergestellt. Keine SMP-Sicherheit. Puffer muessen gueltige Kernel-Adressen sein und duerfen nicht mit internen Registry-Tabellen ueberlappen. Query liefert DWORD Typ, DWORD Datenlaenge und anschliessend die Daten; zu kleine Puffer werden nicht beschrieben.

## Grenzen

32 Schluessel-IDs insgesamt pro Boot (inklusive Root, geloeschte IDs werden nicht erneut vergeben), 32 gleichzeitig gespeicherte Werte, 1 bis 64 Datenbytes pro Wert. REG_DWORD (4) verlangt 4 Bytes, REG_BINARY (3) beliebige Daten innerhalb des Limits, REG_SZ (1) ein abschliessendes Nullbyte, REG_MULTI_SZ (7) zwei abschliessende Nullbytes. Strings verwenden eine private Byte-Darstellung, nicht NT-UTF-16; nur Terminierung, keine vollstaendige String-Inhaltsvalidierung. Keine unbenannten Standardwerte.

Die Tabellen beanspruchen 4736 Bytes bei 0x30000 bis 0x3127F innerhalb der bisherigen 2-MiB-Systemreserve. Der Kernel bleibt auf 32 KiB begrenzt. Die tatsaechliche Einhaltung des Budgets erfordert NASM.

## Build und Test

```sh
python build.py --stage 21
python build_iso.py --stage 21
python regression.py --stages 21 --qemu /ucrt64/bin/qemu-system-i386.exe
```

`cmtest.asm` prueft Hierarchie, ASCII-Namensvergleich, Enumeration, DWORD-Abfrage, zu kleinen Puffer, alle vier Werttypen, Ueberschreiben, ungueltige Terminierung und Loeschregeln. Erwartet: `CM SELFTEST OK`. Das ist ein vorgesehener Gasttest, kein bestaetigtes Laufzeitprotokoll. Die 17 Hosttests sind bestanden; NASM, QEMU und xorriso fehlen in der Entwicklungsumgebung.

Die Testdateien aus Stage 20 bleiben im FAT12-Abbild und im sichtbaren ISO-Dateisystem erhalten. Persistente Registry-Speicherung ist fuer eine spaetere Stage mit Schreibzugriff vorgesehen.

## Light-Mode-Diagramme

![Configuration Manager](images/configman-light.svg)

![Schlüsselstruktur](images/keystruct-light.svg)

![Wertstruktur](images/regkeyval-light.svg)
