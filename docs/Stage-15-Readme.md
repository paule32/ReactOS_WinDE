---
layout: default
title: Stage 15 – Plug & Play
---
# Stage 15 – Plug & Play und Power Management

![PnP-Architektur](images/stage15-pnp.svg)

## Umfang

Stage 15 übernimmt das PCI-Inventar der HAL in einen flachen Gerätebaum mit virtuellem Root, bis zu 64 PCI-Funktionen und einem virtuellen Testgerät. Die Hardware-ID verwendet `PCI\VEN_XXXX&DEV_XXXX`; die BDF-Adresse unterscheidet Instanzen. Klassen 01, 02, 03 und 06 ergeben Kandidaten für Storage, Netzwerk, Display und Bridge. Das ist keine echte Treiberbindung. Unbekannte Klassen bleiben ohne Kandidat. PCI-Konfiguration, BARs und Stromregister werden nicht verändert. PCI-Überlauf bleibt im HAL-Zähler sichtbar.

## Interne API

- `pnp_init`: einmalige Initialisierung während des Bootens.
- `pnp_get_node`: EAX Index, EAX Zeiger bei Erfolg, CF bei Fehler.
- `pnp_match_driver`: EAX Class/Revision DWORD, EAX Kandidatenkennung.
- `pnp_start_device`, `pnp_stop_device`, `pnp_remove_device`: EAX virtueller Index, CF bei Fehler.
- `power_set_state`: EAX virtueller Index, EDX 0 oder 3, CF bei Fehler.
- `pnp_run_fixture`: EAX virtueller Index; führt den bestehenden WDM-Selbsttest nur im gestarteten D0-Zustand aus. Dieser lädt und entlädt DEMO.SYS synchron und verwaltet seine eigenen I/O-Objekte. Kein dauerhaft gebundener Treiber.

Die Zustände des virtuellen Knotens sind PRESENT → STARTED → STOPPED → REMOVED. STOPPED kann erneut gestartet werden. Ein gestartetes Gerät kann logisch zwischen D0 und D3 wechseln. Physische PCI-Knoten haben unbekannten Power-Zustand (-1); ihre Zustände werden nicht geändert. Root und alle PCI-Knoten bleiben erhalten. Der entfernte virtuelle Knoten bleibt als Tombstone im Inventar.

Die Tabelle liegt im reservierten Identity-Mapping-Bereich bei 0x2A000 bis 0x2B07F (66 × 64 Bytes). Der PE-Dateipuffer endet bei 0x29FFF. Kernelgröße bleibt 24 KiB; Bootmedium und FAT-Layout bleiben unverändert. Kein SMP, Hotplug, ACPI, echte PCI-Stromsteuerung oder WDM-PnP-IRP. Keine originale Windows-ABI.

## Build und Test

```sh
python build.py --stage 15
python build_iso.py --stage 15
python test_boot.py --stage 15 dist/reactos-de-stage15.iso
```

Der Gasttest verlangt die bisherigen Marker einschließlich `WDM SELFTEST OK` sowie `PNP SELFTEST OK`. Er prüft Inventarübernahme, Hardware-ID-Präfix, Zustandswechsel, Sperre für physische Geräte und Ausführung des SYS-Fixtures ausschließlich in D0. Der Textmodus zeigt zusätzlich die Knotenzahl inklusive Root und Tombstone. Hosttests prüfen weiterhin FAT/PE/SYS. NASM- und QEMU-Ausführung sind separat zu bestätigen.
