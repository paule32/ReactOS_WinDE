# Stage 120 - CABINET.DLL und PE32-Codekompression

Verbindliche Basis: `ReactOS_WinDE_stage119.zip` (Stage 117 + Speicherlayout 119).
Die vollstaendige Stage 118 lag nicht vor. Deren lokale Dateisperren sind nicht
als Bestandteil dieses Archivs zugesichert. Der separate Quellcodepatch ist
gegen Stage 119 vorgesehen; lokale Aenderungen muessen beim Anwenden erhalten
werden.

## Build

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Ohne `--pack-pe` wird wie bisher ungepackt gebaut. Diese bewusste
Opt-in-Entscheidung bleibt bis zum ersten echten BIOS-/QEMU-Gasttest bestehen.
`tools/build_shell54.py --pack-pe --output dist/shell54-packed120` baut die
PE-Dateien separat. `build_usb.py --pack-pe` gibt die Option an den Build weiter.
Bei ISO-only muss wie bisher bei beiden Buildbefehlen `--iso-only` verwendet
werden. Kern, DLLs, Anwendungen und ISO immer gemeinsam neu bauen. Eine einzelne
gepackte EXE ist mit dem alten Stage-119-Kernel nicht startfaehig.

`dist/shell54` enthaelt im gelieferten Archiv normale PE-Dateien;
`dist/shell54-packed120` enthaelt 18 gepackte EXE/DLL-Dateien und die ungepackte
CABINET.DLL. Das ISO verwendet die von build.py erzeugten Dateien unter
`dist/shell54`, nicht automatisch das separate Vergleichsverzeichnis.

## Format und Ablauf

Es bleibt regulaeres PE32/i386. Der Packer behaelt die vorhandenen RVAs und die
Export-, Import- und HIGHLOW-Relokationsinformationen. Nur die Code-Sektion
`.text` wird in dieser Version komprimiert; `.rdata`, `.data` und `.reloc` bleiben
im normalen PE-Layout. TLS, signierte Images und andere vom bestehenden Loader
nicht unterstuetzte Verzeichnisse werden abgelehnt.

- `.text`: urspruengliche virtuelle Groesse und RX-Rechte, keine Rohdaten.
- `.loader`: RX; neuer AddressOfEntryPoint, positionsunabhaengiger 47-50 Byte
  Wrapper, ergaenzte Import-Deskriptoren und CABINET-Thunks. Der alte IAT bleibt
  an seinen RVAs. Der optionale IAT-Datendirectory-Eintrag ist null, da die IATs
  nicht zusammenhaengend sind; der Loader bindet ueber FirstThunk.
- `.packed`: RO; CP20-Metadaten (48 Bytes) und KCP2-LZSS-Block mit FNV-1a-Pruefsumme.
- `.scratch`: RW, keine Rohdaten; temporaeres Ziel der Dekompression.

Der automatische PE-Loader bindet Imports wie bisher. CABINET.DLL wird als
ungepackte, eigenstaendige PE32-DLL ohne weitere Imports geladen. Der Wrapper
sichert Register und Flags, berechnet die reale ImageBase per call/pop,
ruft `RedeCabinetUnpackImage(base, packed_rva)` ueber seinen IAT-Eintrag und
springt bei Erfolg zur Original-Einsprungadresse. Fuer DLLs ohne urspruenglichen
DllMain wird ein erfolgreicher stdcall-Rueckgabewert erzeugt; sonst bleibt die
Original-DllMain-Schnittstelle erhalten, auch beim Detach. Fehler fuehren zu
FALSE bei DLLs bzw. UINT_MAX bei EXEs.

CABINET.DLL fuehrt den gesamten LZSS-Entpackvorgang, Laengen- und
Pruefsummenpruefungen sowie die HIGHLOW-Korrekturen des komprimierten Codes aus.
Die schon bestehende PE-Relokation der nicht komprimierten Sektionen bleibt
Aufgabe des PE-Loaders. Die urspruengliche .reloc-Tabelle wird fuer die Code-
Korrekturen wiederverwendet; kein doppelter Relokationsblock im Packformat.

Die private Kerneloperation 0x120 kennt nur registrierte Images des aktuellen
Prozesses. Sie ist nur waehrend eines Systemaufrufs aus der RX-Sektion der
CABINET.DLL zulaessig. Sie kopiert einmalig aus dem vorgesehenen Scratch-Bereich
in die privaten RX-Seiten des Images und gibt die Scratch-Seiten frei. Sie
implementiert weder einen Entpacker noch einen allgemeinen Code-Schreib- oder
VirtualProtect-Dienst. Die Quell-/Zielseiten werden vor dem Kopieren geprueft.
DLL-Exporte werden erst nach erfolgreicher Initialisierung freigegeben; erst
anschliessend ist Sharing identischer RX-Seiten moeglich. Weitere Aufrufe des
Wrappers erkennen den bereits abgeschlossenen Entpackzustand. Die alten
Loaderpfade ohne automatische DLL-Initialisierung lehnen gepackte Images ab.

Die Original-Windows-CABINET.DLL ist eine CAB/FDI/FCI-Bibliothek. Unsere DLL ist
keine binaerkompatible Windows-Cabinet-Implementierung, sondern eine private
ReactOS-DE-Kompressionsbibliothek. Die gepackten Programme benoetigen die neue
ReactOS-DE-ABI; sie werden nicht als Windows-kompatibel versprochen.

## Schnittstelle und Dateien

- `src/common/cabinet120.h`: Metadaten und private Systemaufruf-ABI.
- `src/userland/cabinet/cabinet120.c`: C-Entpacker und exports
  RedeCabinetDecompress, RedeCabinetExpandImage, RedeCabinetUnpackImage,
  RedeCabinetVersion. Eingabe- und Ausgabepuffer des Low-Level-Decoders muessen
  getrennt sein.
- `tools/pack_pe120.py`: PE-Packer in Python, Wrapper-Emitter, Ueberpruefung des
  LZSS-Roundtrips, kein eigenes ausfuehrbares Dateiformat.
- `src/kernel/userland/pack120.c/.h`: Formatpruefung und einmalige Commit-Operation.
- `loader50.c/.h`, `service49.c`: Prozess-/Modul-Integration.
- `dll42.c`, `launch45.c`, `pe40.h`: Ablehnung in alten Ladepfaden.
- `tools/shell_bundle54.py`, `shell54.c`: bisheriger 3-Dateien- und neuer
  4-Dateien-Fallback (zusaetzlich CABINET.DLL). ISO und USB nutzen die vorhandene
  Liste der SHA-256-gebundenen PE-Dateien, nun inklusive CABINET.

Die 18 PE-Dateien werden bei expliziter Packoption stets umgebaut. Bei kleinen
Dateien kann die Sektionsausrichtung mehr Platz kosten als LZSS spart. Die
gepackten Dateien belegen temporaer mehr virtuellen Speicher. Kernelmodule
(.kmod), SYS-Treiber, alte Test-EXEs und das native ping.exe werden noch nicht
mit diesem Verfahren gepackt.

## Tests und Grenzen

Siehe STAGE120_TEST_RESULTS.txt. Der Hosttest verwendet den tatsaechlichen
C-Decoder, den PE-Mapper, den automatischen Loader, die Systemaufruf- und
Seitentabellenlogik. Das Ausfuehren des Ring-3-Wrappers wird durch einen Callback
nachgebildet; der i386-Maschinencode wurde strukturell geprueft/disassembliert,
aber nicht vom Gastprozessor ausgefuehrt. NASM, QEMU und xorriso fehlen. Der
vollstaendige Build endete am fehlenden NASM. Test-Linkadressen sind keine
gemessene NASM-Kernelplatzierung; ein Linktest bei 0x120000 war zu gross fuer
diesen spaeten Ladepunkt (siehe Testprotokoll). Die vorhandene Kernelgrenze
wurde nicht stillschweigend aufgehoben.
