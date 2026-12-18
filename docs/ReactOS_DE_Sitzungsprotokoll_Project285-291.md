# ReactOS DE – Sitzungsprotokoll

**Stage 254 · Project 285–291**  
**Sitzung vom 16.–17. Dezember 2026**

Dieses Dokument enthält die im vorliegenden Gespräch sichtbaren Assistentenantworten in chronologischer Reihenfolge, einschließlich der Zwischenmeldungen. Die Aussagen zu Implementierungen, Downloads und Testergebnissen geben den jeweiligen damaligen Antwortstand wieder; sie stellen keine erneute Verifikation dar. ChatGPT-spezifische Karten, Diagramme und interaktive Elemente sind als Markdown-Tabellen, Mermaid-Diagramme, Textgrafiken oder Rechenmodelle übertragen. Die Download-Verweise sind relative Dateinamen der damaligen Lieferungen; die referenzierten Archive und Einzeldateien sind nicht in dieser Markdown-Datei eingebettet. Codeblöcke sind als Quelltext erhalten.

## Inhaltsverzeichnis

1. [Project 285 – GNU GMP und Command Window](#project-285--gnu-gmp-und-command-window)
2. [Project 286 – GMP32.DLL und Scrollbalken](#project-286--gmp32dll-und-scrollbalken)
3. [Project 286 – NASM-Hotfix](#project-286--nasm-hotfix)
4. [Project 286 – CABINET-Kompression](#project-286--cabinet-kompression)
5. [Project 286 – RDP-Calculator-Hotfix](#project-286--rdp-calculator-hotfix)
6. [Project 287 – Residente INT-21h-Schnittstelle](#project-287--residente-int-21h-schnittstelle)
7. [Project 288 – Zwölf DOS-Dienste und TSR](#project-288--zwölf-dos-dienste-und-tsr)
8. [Project 289 – Dynamischer Standalone-EXEC](#project-289--dynamischer-standalone-exec)
9. [Project 290 – Datenträgerbeschleunigung](#project-290--datenträgerbeschleunigung)
10. [Project 291 – Globaler Disk-Cache](#project-291--globaler-disk-cache)

---

## Project 285 – GNU GMP und Command Window

### Zwischenmeldungen

> Ich prüfe die ZIP-Basis auf den vorhandenen Compiler, die numerische Runtime, CALC.EXE und die MDI-Verwaltung. Die Erweiterungen sollen in die bestehende PE32-Architektur integriert werden, ohne die bisherigen dBASE- und GUI-Funktionen zu ersetzen.

> Die Basis enthält einen 32-Bit-Zahlentyp im dBASE-Interpreter und einen Festkomma-Taschenrechner. Außerdem werden bereits bis zu zwölf Ausgabezeilen zwischen DBRUN und Project Manager übertragen. Diese Schnittstelle kann ich für das Command Window nutzen. Für echtes GNU GMP fehlt im Archiv dagegen der Bibliotheksquellcode; der direkte Download ist in dieser Umgebung nicht erreichbar.

> Ich trenne die Ausgabe vom Laufzeitfenster: Das Command Window bekommt eine eigene MDI-ID, einen Verlauf und Scrollmöglichkeiten. Damit können auch Ausgaben eines Programms mit geöffnetem Formular erfasst werden, ohne das Formular durch die Ausgabe zu ersetzen. Für GMP bereite ich eine echte `mpz_t`-/`mpf_t`-Anbindung mit Host-Tests vor; der freestanding-PE32-Port bleibt gesondert prüfbar.

> Das Command Window ist jetzt im MDI-Code verankert. Ich übertrage die Ausgabe seitenweise über das vorhandene PE32-Nachrichtenformat, sodass der bisherige 32-KiB-Nachrichtenrahmen unverändert bleibt. Die ersten Interpreter- und Bytecode-Regressionstests sind erfolgreich; ein alter Menütest muss wegen des bewusst hinzugefügten Menüeintrags angepasst werden.

> Die ersten Tests mit der tatsächlich installierten GNU-GMP-Bibliothek laufen: `BigInteger`, `BigFloat` mit 512 Bit Präzision, gemischte Rechenoperationen und auch die Ausgabe von 2^1000 über mehrere Zeilen funktionieren im Host-Interpreter. Als Nächstes prüfe ich den Taschenrechner und die Integration der Bibliothek in den PE32-Build.

> Ja, die dBASE-Textumgebung wird ausdrücklich mit einbezogen. `DBASEC.EXE` und `DBRUN.EXE` verwenden dieselbe GMP-fähige Runtime wie die GUI-Varianten. Der noch fehlende Baustein ist die native GNU-GMP-Bibliothek für dein eigenes PE32-System, nicht die Anbindung der Textumgebung.

> Die Host-Tests für beide Bytecode-Ziele (`DOS32` und `WIN32`) sind mit echtem GNU GMP erfolgreich. Auch der Taschenrechner rechnet über die bisherige 32-Bit-Grenze hinaus. Das Command Window hat seinen Menü-, Verlaufs- und Seitentransfertest bestanden. Ein QEMU-Nachweis steht noch aus.

### Antwort

Ja, GMP soll in **beiden dBASE-Umgebungen** zur Verfügung stehen. Deshalb habe ich die Anbindung in der gemeinsamen Runtime vorgesehen, statt sie auf die GUI zu beschränken.

### ReactOS DE – Stage 254 / Project 285

Als verbindliche Basis habe ich ausschließlich deine hochgeladene Project-284-ZIP verwendet.

**[ReactOS_DE_Stage254_Project285_Source.zip](ReactOS_DE_Stage254_Project285_Source.zip)**  
Vollständiger Quellcode · 1.070 Archiveinträge · 3,1 MB

[Technische Dokumentation GMP285.md](work/reactos-de/GMP285.md)

#### 1. GNU GMP – Integration

Die gemeinsame numerische Runtime ist für folgende Anwendungen vorbereitet:

| Anwendung | GMP-Anbindung |
|---|---|
| DBASEC.EXE | dBASE-Textumgebung |
| DBRUN.EXE | Text-Bytecode-Runtime |
| DBASEW.EXE | GUI-Compiler |
| GDBRUN.EXE | GUI-Bytecode-Runtime |
| CALC.EXE | GUI-Taschenrechner |

Dabei werden die tatsächlichen GNU-GMP-Datentypen verwendet:

| dBASE-Datentyp | GNU GMP |
|---|---|
| BigInteger | `mpz_t` |
| BigFloat | `mpf_t` |
| Rationale Zahlen im Taschenrechner | `mpq_t` |

**Beispiel eines dBASE-Programms**

```dbase
LOCAL a, b, c

a = BigInteger("123456789012345678901234567890")
b = BigInteger("987654321098765432109876543210")

? a + b
? a - b
? a * b
? a / b

c = BigPow(BigInteger("2"), 1000)

? c
```

**BigFloat mit einstellbarer Präzision**

```dbase
LOCAL a, b, c

a = BigFloat("1", 1024)
b = BigFloat("3", 1024)

c = a / b

? c
? BigPrecision(c)
```

Die Standardpräzision beträgt 256 Bit. Sie kann bei der Erzeugung eines BigFloat individuell angegeben werden.

Die bisherigen 32-Bit-Integer bleiben aus Kompatibilitätsgründen erhalten.

#### 2. Command Window im Project Manager

Der neue Menüeintrag befindet sich unterhalb der Trennlinie im Window-Menü.

```text
┌─ dBASE Project Manager ──────────────────── _ □ × ┐
│ File    Edit    Window    Help                     │
│                ┌─────────────────┐                 │
│                │ Cascade         │                 │
│                │ Tile            │                 │
│                ├─────────────────┤                 │
│                │ Command Window  │                 │
│                └─────────────────┘                 │
│ ┌─ Command Window ──────────────────────── _ □ × ┐ │
│ │ Hallo Welt                                     │ │
│ │ 1111111110111111111011111111100                 │ │
│ │ 0.333333333333333333333333333333               │ │
│ │ 1024                                           │ │
│ ├────────────────────────────────────────────────┤ │
│ │ [Clear]                      [←] [→] [↑] [↓]  │ │
│ └────────────────────────────────────────────────┘ │
└────────────────────────────────────────────────────┘
```

![Command Window 285](grafiken/11_Command_Window_285.png)

*Schematische Darstellung des implementierten MDI-Fensters, kein QEMU-Screenshot.*

Das Command Window besitzt einen eigenen Ausgabe-Verlauf mit 512 Zeilen, horizontale und vertikale Scrollmöglichkeiten sowie eine Clear-Funktion. Es ist verschiebbar, größenveränderbar und nichtmodal.

Ausgaben durch `?` und `??` werden erfasst. Der Verlauf bleibt auch beim Schließen und erneuten Öffnen des Fensters innerhalb derselben Project-Manager-Sitzung erhalten.

#### 3. Taschenrechner

Der Taschenrechner verwendet bei aktivierter GMP-Unterstützung exakte rationale Arithmetik.

- Keine bisherige 32-Bit-Überlaufgrenze.
- Große positive und negative Ganzzahlen.
- Hochpräzise Nachkommastellen.
- Quadratwurzel, Prozentrechnung und Kehrwert.
- Speicherfunktionen mit GMP-Zahlen.
- Wissenschaftliche Darstellung bei langen Ergebnissen, ohne den intern gespeicherten Wert entsprechend zu kürzen.

#### 4. Testergebnisse

**11 von 11 Host-Tests erfolgreich**

| Test | Ergebnis |
|---|---|
| GMP DOS32-Bytecode | Bestanden |
| GMP WIN32-Bytecode | Bestanden |
| Berechnung von 2^1000 | Bestanden |
| BigFloat mit 512 Bit | Bestanden |
| Taschenrechner | Bestanden |
| Command Window und MDI | Bestanden |
| Bestehende Bytecode-Regressionstests | Bestanden |
| ZIP-Integritätsprüfung | Bestanden |
| GMP unter QEMU | Noch nicht getestet |

#### 5. Build – noch offener Punkt

**Die native GNU-GMP-Portierung für dein Betriebssystem fehlt noch.** Der GMP-Quellcode war nicht in deiner ZIP enthalten und konnte hier auch nicht heruntergeladen werden. Die Host-Tests verwenden dagegen die echte installierte GNU-GMP-Bibliothek.

Die Build-Anbindung erwartet daher noch folgende Dateien:

```text
third_party/
└── gmp285/
    ├── gmp.h
    └── gmp.lib
```

Dabei muss `gmp.lib` eine freestanding IA-32-COFF-Bibliothek sein, die keine fremde Windows-CRT voraussetzt.

Sobald diese native Bibliothek vorliegt, aktiviert folgender Build GMP gleichzeitig in der Textumgebung, der GUI-Umgebung und im Taschenrechner:

```bash
python build.py --stage 30 --native --pack-pe --gmp
python build_iso.py --stage 30
```

Ohne `--gmp` bleibt die bisherige numerische Runtime aktiv. Das neue Command Window ist davon unabhängig.

Weitere bestehende Grenzen sind der VM-Ausgabepuffer, die String-Länge und der 32-Bit-Adressraum. Die strikte Quellcode-Inventarprüfung meldet zudem bereits in Project 284 vorhandene, nicht registrierte Dateien.

**Project 285 ist damit der neue Quellcode-Zwischenstand.** Die native GMP-Portierung einschließlich ihrer Speicherverwaltung und des abschließenden QEMU-Tests ist der noch ausstehende Entwicklungsschritt.

---

## Project 286 – GMP32.DLL und Scrollbalken

### Zwischenmeldungen

> Ich nehme Project 285 als Ausgangspunkt und prüfe zuerst die vorhandenen NASM-DLLs sowie die Scrollbar-Komponenten. Die GMP32.DLL soll ohne C-Compiler und ohne Windows-CRT im Host-Build erzeugt werden.

> Die vier bisherigen Einzel-Pfeilbuttons sind durch zwei Scrollbalken mit verschiebbaren Schiebern, Seitenklicks und integrierten Pfeilen ersetzt; Clear bleibt erhalten. Die bestehenden MDI-Tests laufen weiterhin erfolgreich. Bei GMP ist eine wichtige Unterscheidung nötig: Ohne den GNU-Quellcode wird GMP32.DLL eine eigene, GMP-API-orientierte Mehrpräzisionsbibliothek, kein unveränderter GNU-GMP-Port.

> Die neue Mehrpräzisionsarithmetik besteht aus dynamisch allozierten 32-Bit-Limbs. Die ersten Vergleichstests des Rechenkerns und des bisherigen Taschenrechners sind erfolgreich. Ich habe auch eine PE32-DLL mit 55 exportierten Funktionen und ohne CRT-Importe aus demselben IA-32-Instruktionsstrom erzeugt. NASM selbst ist hier nicht installiert; deshalb prüfe ich die NASM-Quellen zusätzlich über eine alternative Assemblierung und kennzeichne den Unterschied in der Lieferung.

> Die drei Anwendungstests (DOS32-Bytecode, WIN32-Bytecode und CALC) sind bestanden. Die neue DLL lässt sich auch als PE32 mit Relokationen linken. Die Umgebung kann allerdings keine 32-Bit-Programme starten, daher ist eine Ausführung der DLL selbst hier nicht nachweisbar. Ich ergänze noch die Loader-Prüfung und einen gezielten MDI-Test für das Ziehen beider Schieber.

> Die Schieber-Tests sind erfolgreich, einschließlich Ziehen bis zu den Randpositionen und Zurücksetzen durch Clear. DBASEC.EXE, DBRUN.EXE, DBASEW.EXE, CALC.EXE und DBIDE.EXE wurden im ergänzenden PE-Build erzeugt. Der vollständige Build hat das Zeitlimit der Umgebung erreicht; ich liefere daher den Quellstand und kennzeichne die noch fehlende End-to-End-Prüfung.

### Antwort

### ReactOS DE – Stage 254 / Project 286

Die Erweiterungen wurden auf Basis von **Project 285** umgesetzt. Die GMP32.DLL erhält dabei eine eigene NASM-basierte Implementierung, die keinen C-Compiler innerhalb deines Betriebssystems benötigt.

**[ReactOS_DE_Stage254_Project286_Source.zip](ReactOS_DE_Stage254_Project286_Source.zip)**  
Vollständiger Quellcode · 1.081 Archiveinträge · 3,27 MB

[GMP32.DLL – experimentelle PE32-Testdatei](gmp286-test/GMP32.DLL)  
22 KB · 55 exportierte Funktionen

[Technische Dokumentation – GMP286.md](work/reactos-de/GMP286.md)

#### 1. Command Window

Die bisherigen vier separaten Pfeilbuttons wurden entfernt und durch horizontale und vertikale Scrollbalken ersetzt.

```text
┌─ Command Window ─────────────────────────── _ □ × ┐
│ Hallo Welt                                      ▲ │
│ 123456789012345678901234567890                   ░ │
│ 107150860718626732094842504906                   █ │
│ 000181056140481170553360744375                   █ │
│ 0.3333333333333333333333333333                   ░ │
│                                                 ▼ │
├─◀─██████████████████░░░░░░░░░░░░░░░░░░░░░░░─▶───┤
│ [ Clear ]                                         │
└───────────────────────────────────────────────────┘
```

![Command Window 286](grafiken/12_Command_Window_286.png)

*Schematische Darstellung des neuen Command Window.*

Die Scrollbalken unterstützen das Ziehen der Schieber mit der Maus, seitenweises Scrollen, integrierte Richtungspfeile, Tastatursteuerung und vertikales Scrollen mittels Mausrad.

Der **Clear-Button** bleibt erhalten und löscht den Ausgabeverlauf. Dabei werden auch die beiden Scrollpositionen zurückgesetzt.

#### 2. GMP32.DLL – native Mehrpräzisionsarithmetik

Die Bibliothek wird als eigenständige PE32-Ring-3-DLL bereitgestellt. Sie benötigt weder eine Windows-CRT noch einen C-Compiler auf dem Zielsystem.

| Eigenschaft | Implementierung |
|---|---|
| Architektur | IA-32 / x86 |
| Assembler | NASM |
| Objektformat | COFF32 |
| Bibliotheksformat | PE32 DLL |
| Aufrufkonvention | `cdecl` |
| Exportierte Funktionen | 55 |
| Externe DLL-Importe | 0 |
| Speicherverwaltung | Dynamisch über Allocator-Callbacks |
| Relokationen | Vorhanden |
| Bevorzugte ImageBase | `0x61A00000` |
| Installationspfad | `/DBASE/GMP32.DLL` |

**Interne Zahlendarstellung**

BigInteger verwendet dynamisch angelegte 32-Bit-Limbs. Jedes Limb repräsentiert einen Teil der Zahl zur Basis 2^32.

```mermaid
flowchart TD
  A["_mp_alloc: Allozierte Limbs"]
  B["_mp_size: Anzahl und Vorzeichen"]
  C["_mp_d: 32-Bit-Zeiger auf dynamischen Speicher"]
  C --> D["Limb 0 · 32 Bit | Limb 1 · 32 Bit | Limb 2 · 32 Bit | Limb 3 · 32 Bit | ..."]
```

![BigInteger Limbs](grafiken/01_BigInteger_Limbs.png)

Niederwertig → Höherwertig

$$N=\sum_{i=0}^{k-1}a_i\cdot 2^{32i}$$

Somit existiert keine feste Beschränkung auf 32, 64, 128 oder 256 Bit für BigInteger. Die praktische Grenze ergibt sich aus dem verfügbaren Heap und dem 32-Bit-Adressraum.

BigFloat besitzt dagegen eine individuell einstellbare Rechengenauigkeit.

**Implementierte Funktionsgruppen**

| Funktionsgruppe | Beispiele |
|---|---|
| Speicherverwaltung | `mp_set_memory_functions` |
| Initialisierung | `mpz_init`, `mpf_init`, `mpq_init` |
| Freigabe | `mpz_clear`, `mpf_clear`, `mpq_clear` |
| Konvertierung | `mpz_set_str`, `mpz_get_str` |
| Addition | `mpz_add`, `mpf_add`, `mpq_add` |
| Subtraktion | `mpz_sub`, `mpf_sub`, `mpq_sub` |
| Multiplikation | `mpz_mul`, `mpf_mul`, `mpq_mul` |
| Division | `mpz_tdiv_q`, `mpf_div`, `mpq_div` |
| Potenzierung | `mpz_pow_ui`, `mpf_pow_ui` |
| Quadratwurzel | `mpz_sqrt`, `mpf_sqrt` |
| Vergleiche | `mpz_cmp`, `mpf_cmp`, `mpq_cmp` |
| Präzision | `mpf_init2`, `mpf_get_prec` |

**Wichtig:** Es handelt sich um eine eigenständige, GMP-API-orientierte NASM-Implementierung, nicht um eine vollständige Portierung der originalen GNU-GMP-Bibliothek. Die für unsere Anwendungen benötigte Teilmenge wurde umgesetzt.

#### 3. Gemeinsame Nutzung durch die Anwendungen

```mermaid
flowchart TD
  A[DBASEC.EXE] --> F[GMP32.DLL]
  B[DBRUN.EXE] --> F
  C[DBASEW.EXE] --> F
  D[GDBRUN.EXE] --> F
  E[CALC.EXE] --> F
  F["GMP32.DLL: BigInteger · BigFloat · Rational"] --> G["HeapAlloc / HeapReAlloc / HeapFree"]
```

![GMP32 Architektur](grafiken/02_GMP32_Architektur.png)

Es muss damit keine eigene Mehrpräzisionsarithmetik für jede Anwendung entwickelt werden.

Sowohl die dBASE-Textumgebung als auch die grafische Umgebung und der Taschenrechner greifen auf dieselbe Bibliothek zurück.

**Beispiel: BigInteger**

```dbase
LOCAL a, b, c

a = BigInteger("123456789012345678901234567890")
b = BigInteger("987654321098765432109876543210")

? a + b
? a - b
? a * b
? a / b

c = BigPow(BigInteger("2"), 1000)

? c
```

**Beispiel: BigFloat**

```dbase
LOCAL a, b, c

a = BigFloat("1", 1024)
b = BigFloat("3", 1024)

c = a / b

? c
? BigPrecision(c)
```

Die Standardpräzision beträgt weiterhin 256 Bit. Bei der Erzeugung eines BigFloat kann eine höhere Präzision angegeben werden.

**Testprogramm**

```dbase
? "Hallo Welt"
? "GMP32.DLL Test"
? BigPow(BigInteger("2"), 256)
? BigFloat("1", 512) / 3
```

Die Ausgabe erfolgt in der Textumgebung beziehungsweise im Command Window des Project Managers.

#### 4. Neue Quellcode-Dateien

```text
src/
└── userland/
    └── gmp32/
        ├── gmp32.asm
        ├── gmp32.inc
        ├── gmp32.def
        ├── gmp.h
        └── reference286.c

tools/
├── build_gmp32.py
└── generate_gmp32_286.py

GMP286.md
```

Der NASM-Quellcode wurde aus einer eigens entwickelten Referenzimplementierung erzeugt und liegt vollständig im Projekt vor.

Die Datei `reference286.c` dient ausschließlich der Entwicklung und den Vergleichstests. Für die reguläre Erstellung der GMP32.DLL wird sie nicht benötigt.

#### 5. GMP32.DLL separat erstellen

Mit folgendem Befehl kannst du die Bibliothek unabhängig vom restlichen Betriebssystem erstellen:

```bash
python tools/build_gmp32.py
```

Intern werden NASM und der PE32-Linker verwendet.

```bash
nasm -f win32 \
    src/userland/gmp32/gmp32.asm \
    -o dist/gmp32/gmp32.obj
```

Anschließend:

```bash
lld-link \
    /dll \
    /noentry \
    /machine:x86 \
    /nodefaultlib \
    /safeseh:no \
    /dynamicbase:no \
    /base:0x61a00000 \
    /def:src/userland/gmp32/gmp32.def \
    /out:dist/gmp32/GMP32.DLL \
    /implib:dist/gmp32/GMP32.lib \
    dist/gmp32/gmp32.obj
```

Das Ergebnis:

```text
dist/gmp32/
├── gmp32.obj
├── GMP32.DLL
└── GMP32.lib
```

#### 6. Gesamtes Betriebssystem erstellen

Wie gewohnt in deiner MSYS2-Umgebung:

```bash
python build.py --stage 30 --native --pack-pe --gmp
python build_iso.py --stage 30
```

GMP ist beim regulären Stage-30-Build standardmäßig aktiviert.

Für Vergleichstests kann die bisherige numerische Runtime weiterhin verwendet werden:

```bash
python build.py --stage 30 --native --no-gmp
```

#### 7. Testergebnisse

| Tests bestanden | DLL-Exporte | CRT-Importe |
|---:|---:|---:|
| 6 / 7 | 55 | 0 |

| Test | Ergebnis |
|---|---|
| Horizontale MDI-Scrollbar | Bestanden |
| Vertikale MDI-Scrollbar | Bestanden |
| Clear und Scrollposition | Bestanden |
| DOS32-Bytecode mit Mehrpräzisions-Referenz | Bestanden |
| WIN32-Bytecode mit Mehrpräzisions-Referenz | Bestanden |
| Taschenrechner-Referenztests | Bestanden |
| PE32-Loader und DLL-Relokationen | Bestanden |
| Native Ausführung der GMP32.DLL | Ausstehend |
| Vollständiger QEMU-Test | Ausstehend |

**Noch bestehende Einschränkungen**

NASM stand in meiner Testumgebung nicht zur Verfügung. Die beigefügte experimentelle DLL wurde deshalb über eine alternative LLVM-Assemblierung desselben IA-32-Instruktionsstroms erzeugt. Der eigentliche NASM-Build ist vorbereitet, konnte hier jedoch nicht ausgeführt werden.

Auch der vollständige Betriebssystem-Build erreichte das Zeitlimit der Testumgebung. Die PE32-Loader-Prüfung war erfolgreich, eine abschließende Laufzeitprüfung innerhalb von QEMU steht aber noch aus.

Die Mehrpräzisionsarithmetik verwendet zunächst grundlegende Rechenalgorithmen. Optimierungen wie Karatsuba-Multiplikation, Toom-Cook und FFT-Multiplikation sind noch nicht Bestandteil der Bibliothek.

**Project 286 ist der neue Entwicklungsstand**, mit eigenständiger GMP32.DLL, gemeinsamer Mehrpräzisionsarithmetik für die beiden dBASE-Umgebungen und den Taschenrechner sowie den überarbeiteten Scrollbalken im Command Window.

---

## Project 286 – NASM-Hotfix

### Zwischenmeldungen und Antwort

> Ich prüfe die elf gemeldeten Assemblerzeilen aus Project 286 und den Generator, damit die Korrektur bei einer erneuten Generierung nicht verloren geht.

Ich habe die Ursache gefunden. **Alle elf Fehlermeldungen haben denselben Ursprung:** Der Generator für `gmp32.asm` hat die Syntax von LLVM nicht vollständig in die von NASM erwartete Syntax übersetzt.

Konkret fehlt bei den Schiebebefehlen `SHR` und `SAR` der zweite Operand, also die Anzahl der zu verschiebenden Bits.

Beispielsweise steht in Zeile 1189:

```nasm
shr edi
```

NASM erwartet dagegen:

```nasm
shr edi, 1
```

Dasselbe gilt für `SAR`. Die eigentliche Berechnungslogik muss dafür nicht verändert werden.

#### 1. Betroffene Assemblerzeilen

| Zeile | Fehlerhaft | Korrigiert |
|---:|---|---|
| 1189 | `shr edi` | `shr edi, 1` |
| 1525 | `shr eax` | `shr eax, 1` |
| 1879 | `shr edx` | `shr edx, 1` |
| 1933 | `shr eax` | `shr eax, 1` |
| 2100 | `shr eax` | `shr eax, 1` |
| 2132 | `shr edi` | `shr edi, 1` |
| 2403 | `shr ebp` | `shr ebp, 1` |
| 4327 | `shr eax` | `shr eax, 1` |
| 4577 | `shr esi` | `shr esi, 1` |
| 4589 | `sar esi` | `sar esi, 1` |
| 6151 | `shr edx` | `shr edx, 1` |

Ich korrigiere zusätzlich `tools/generate_gmp32_286.py`, damit dieser Fehler bei einer erneuten Generierung des NASM-Quellcodes nicht wieder auftritt.

> Die elf Stellen sind korrigiert. Der neue Syntax-Regressionstest und die bisherigen Tests für DOS32, WIN32, CALC sowie den PE32-Loader sind erfolgreich. Ich packe den Hotfix als kleines Update und als vollständiges Project-286-Archiv; NASM selbst ist hier weiterhin nicht verfügbar.

#### 2. Korrigierte Dateien herunterladen

**[Project286_NASM_Hotfix.zip](Project286_NASM_Hotfix.zip)**  
Empfohlen – nur die vier geänderten Dateien, 23 KB

**[ReactOS_DE_Stage254_Project286_NASM_Fix_Source.zip](ReactOS_DE_Stage254_Project286_NASM_Fix_Source.zip)**  
Vollständiger korrigierter Project-286-Quellcode

[gmp32.asm – korrigierte Einzeldatei](gmp286_fix_work/reactos-de/src/userland/gmp32/gmp32.asm)

Den Hotfix kannst du direkt nach `T:/GitHub/ReactOS_WinDE` entpacken und die vorhandenen Dateien überschreiben.

#### 3. Generator dauerhaft korrigiert

In `tools/generate_gmp32_286.py` wurde folgende Konvertierung ergänzt:

```python
# NASM requires an explicit shift/rotate count.
if re.fullmatch(
    r'(?:sal|sar|shl|shr|rol|ror|rcl|rcr)\s+[^,]+',
    code,
    re.I
):
    code += ', 1'
```

Damit werden auch andere Schiebe- und Rotationsbefehle berücksichtigt:

- `SHL`, `SHR`
- `SAL`, `SAR`
- `ROL`, `ROR`
- `RCL`, `RCR`

Befehle mit bereits angegebenem zweiten Operanden bleiben unverändert.

#### 4. Erneuter Build

Du kannst unmittelbar wieder folgenden Befehl ausführen:

```bash
python tools/build_gmp32.py
```

Anschließend den vollständigen Build starten:

```bash
python build.py --stage 30 --native --pack-pe --gmp
python build_iso.py --stage 30
```

#### 5. Testergebnisse

| Prüfung | Ergebnis |
|---|---|
| Alle elf fehlerhaften Instruktionen korrigiert | OK |
| Vollständiger ASM-Quellcode auf fehlende Shift-Operanden geprüft | OK |
| Generator-Regressionstest | OK |
| DOS32-Bytecode | OK |
| WIN32-Bytecode | OK |
| Taschenrechner | OK |
| PE32-DLL-Loader | OK |
| 55 DLL-Exporte | OK |
| Native NASM-Assemblierung | Noch nicht geprüft |
| QEMU-Laufzeittest | Ausstehend |

NASM ist in meiner Arbeitsumgebung weiterhin nicht verfügbar. Die alternative LLVM-Assemblierung und der PE32-Linkvorgang sind jedoch erfolgreich.

**Es handelt sich ausschließlich um einen Syntax-Hotfix für Project 286.** Die übrigen 1.077 Archiveinträge sind bytegenau unverändert geblieben, einschließlich des Command Windows und der GMP-Rechenalgorithmen.

---

## Project 286 – CABINET-Kompression

### Zwischenmeldungen

> Ich prüfe, wie `build.py --pack-pe` den vorhandenen CABINET-Packer aufruft, damit der eigenständige GMP32-Build dieselbe Packroutine verwendet und keine zweite Implementierung benötigt.

> Ich habe die entscheidende Stelle gefunden: Der bisherige Gesamtbuild nimmt GMP32.DLL ausdrücklich vom Packen aus. Ich entferne diese Ausnahme und ergänze `--pack-pe` im separaten Buildskript. Der vorhandene Packer kann DLLs ohne ursprünglichen Einstiegspunkt bereits verarbeiten.

> Die Packprüfung ist erfolgreich: Die GMP32-Test-DLL schrumpft von 22.016 auf 13.824 Bytes. Mit dem originalen Kernel-PE-Mapper und dem CABINET-Dekompressor habe ich außerdem geprüft, dass alle 55 Exportadressen und der Maschinen­code auch nach einer Relokation unverändert wiederhergestellt werden.

### Antwort

Erledigt. Die **GMP32.DLL kann jetzt über den bestehenden CABINET.DLL-Packmechanismus komprimiert werden**. Als verbindliche Basis habe ich Project 286 einschließlich des letzten NASM-Hotfixes verwendet.

#### 1. Download

**[Project286_GMP32_CABINET_Hotfix.zip](Project286_GMP32_CABINET_Hotfix.zip)**  
Empfohlen – 4 geänderte Dateien, 14 KB

**[ReactOS_DE_Stage254_Project286_CABINET_Pack_Source.zip](ReactOS_DE_Stage254_Project286_CABINET_Pack_Source.zip)**  
Vollständiger Quellcode, 1.081 Archiveinträge

#### 2. GMP32.DLL erstellen

**Mit Kompression:**

```bash
python tools/build_gmp32.py --pack-pe
```

**Ohne Kompression:**

```bash
python tools/build_gmp32.py
```

Der Parameter `--pack-pe` muss hinter dem Python-Skriptnamen stehen, da er vom Buildskript und nicht vom Python-Interpreter verarbeitet wird.

Das Ausgabeverzeichnis bleibt unverändert:

```text
dist/gmp32/
├── gmp32.obj
├── GMP32.DLL
└── GMP32.lib
```

Die Importbibliothek `GMP32.lib` bleibt ungepackt.

#### 3. Kompressionsergebnis

Größenvergleich der GMP32-Test-DLL: **37,21 % Platzersparnis**.

```text
Ungepackt  ████████████████████████████████  22.016 Bytes
Gepackt    ████████████████████              13.824 Bytes
```

![CABINET Kompression](grafiken/15_CABINET_Kompression.png)

Eingesparte Bytes: **8.192 Bytes**.

#### 4. PE32-Sektionen

Der bereits vorhandene Packer `tools/pack_pe120.py` wird wiederverwendet.

| Sektion | Behandlung |
|---|---|
| `.text` | Komprimiert |
| `.data` | Initialisierte Daten werden komprimiert, sofern vorhanden |
| `.rdata` | Komprimiert, einschließlich Exporttabelle |
| `.idata` | Komprimiert, sofern ursprünglich vorhanden |
| `.reloc` | Bleibt erhalten |
| `.loader` | Neuer Dekompressions-Einstiegspunkt |
| `.packed` | Komprimierte Daten |
| `.scratch` | Temporärer Dekompressionsspeicher |

Beim Laden der GMP32.DLL wird die Funktion `RedeCabinetUnpackImage` aus der CABINET.DLL aufgerufen.

Alle 55 exportierten GMP-Funktionen und ihre ursprünglichen RVAs bleiben erhalten.

#### 5. Integration in den Gesamtbuild

Auch die bisherige Ausnahme für GMP32.DLL in `tools/build_shell54.py` wurde entfernt.

```bash
python build.py --stage 30 --native --pack-pe --gmp
python build_iso.py --stage 30
```

Damit wird GMP32.DLL automatisch zusammen mit den anderen PE32-Anwendungen und Bibliotheken gepackt. Die CABINET.DLL selbst bleibt selbstverständlich ungepackt, um eine zyklische Abhängigkeit zu verhindern.

#### 6. Testergebnisse

**6 Tests bestanden, 1 übersprungen**

| Prüfung | Ergebnis |
|---|---|
| Buildmodus mit und ohne `--pack-pe` | OK |
| CABINET-Dekompression | OK |
| Alle 55 GMP-Exporte | OK |
| Bytegenaue Wiederherstellung des Maschinencodes | OK |
| DLL-Relokationen | OK |
| dBASE DOS32 | OK |
| dBASE WIN32 | OK |
| Taschenrechner | OK |
| NASM-Build und QEMU-Laufzeit | Ausstehend |

Die Dekompression wurde mit dem tatsächlichen CABINET-Quellcode und dem vorhandenen Kernel-PE-Mapper geprüft. Mangels NASM in meiner Testumgebung wurde die Test-DLL über den bisherigen LLVM-Testadapter erzeugt.

**Die übrigen 1.077 Archiveinträge sind bytegenau unverändert geblieben.** Die GMP-Rechenalgorithmen, das Command Window und die RDP-Funktionen wurden nicht verändert.

---

## Project 286 – RDP-Calculator-Hotfix

### Antwort

Der Fehler ist eindeutig: **Der RDP-Server bindet den Taschenrechner aus `calculator168.h` ein, verwendet aber die neue Funktion `cal_clear_memory168()` nicht direkt.**

Da der RDP-Server mit `-Wall -Wextra -Werror` kompiliert wird, führt bereits eine unbenutzte statische Funktion zum Build-Abbruch.

Das Problem liegt weder an GMP32.DLL noch an CABINET.DLL, LZMA oder den 16 RDP-Benutzerkonten.

#### 1. Korrektur

Datei:

```text
src/userland/win32/calculator168.h
```

Die Funktion wird im Quellcode vor `cal_input168()` verschoben:

```c
static void cal_clear_memory168(void)
{
    cal_memory168 = 0;
}
```

Innerhalb von `cal_input168()` wird anschließend der bisherige Code:

```c
if (ch == 'M')
{
    cal_memory168 = 0;
    return;
}
```

durch folgenden Code ersetzt:

```c
if (ch == 'M')
{
    cal_clear_memory168();
    return;
}
```

Die bisherige Funktionsdefinition am Ende der Header-Datei wird entfernt.

Damit verwenden sowohl CALC.EXE als auch der RDP-Taschenrechner dieselbe Funktion zum Löschen des Zahlenspeichers. Die strenge Compilerprüfung `-Werror` bleibt vollständig erhalten.

> Ich konnte exakt denselben Fehler mit Clang und den von dir geposteten Compileroptionen reproduzieren. Nach der Korrektur werden `server.obj` und `crt.obj` erfolgreich erzeugt. Auch die Taschenrechnertests mit und ohne GMP sind bestanden.

#### 2. Download – korrigiertes Project 286

**[Project286_RDP_Calculator_Hotfix.zip](Project286_RDP_Calculator_Hotfix.zip)**  
Empfohlen – 2 geänderte Dateien, 6,8 KB

**[ReactOS_DE_Stage254_Project286_RDP_Fix_Source.zip](ReactOS_DE_Stage254_Project286_RDP_Fix_Source.zip)**  
Vollständiger Quellcode einschließlich aller bisherigen Hotfixes

[calculator168.h – korrigierte Einzeldatei](rdp286_fix/reactos-de/src/userland/win32/calculator168.h)

Den Hotfix direkt in `T:/GitHub/ReactOS_WinDE` entpacken und die vorhandenen Dateien überschreiben.

#### 3. Testergebnisse

**3 von 3 Regressionstests bestanden**

| Prüfung | Ergebnis |
|---|---|
| Ursprünglichen Compilerfehler reproduziert | Ja |
| RDP `server.c` mit `-Werror` | OK |
| RDP `crt.c` mit `-Werror` | OK |
| Taschenrechner ohne GMP | OK |
| Taschenrechner mit GMP | OK |
| ZIP-Integritätsprüfung | OK |

Anders als beim vorherigen NASM-Problem konnte ich diesmal den tatsächlichen Compilerfehler reproduzieren und die Korrektur mit denselben Clang-Compileroptionen erfolgreich überprüfen.

#### 4. Build erneut starten

Dein bisheriger Build-Befehl kann unverändert bleiben:

```bash
python build_iso.py --stage 30  \
    --pack-pe                   \
    --pack-kernel=lzma          \
    --pack-native=lzma          \
    --rebuild --rdp 16
```

Dabei bleiben erhalten:

- GMP32.DLL einschließlich CABINET-Kompression
- LZMA-Kompression
- Command Window mit Scrollbalken
- RDP Bitmap-, Glyphen- und Bildschirm-Cache
- Adaptive Bildübertragung und RDP-Statistikfenster
- Deine bestehenden 16 RDP-Eingabecodes

**Von den 1.081 Archiveinträgen sind 1.079 bytegenau unverändert.** Geändert wurden ausschließlich `calculator168.h` und `test_project286.py`.

Der gemeldete Compilerfehler ist nachweislich behoben. Ein vollständiger ISO-Build und QEMU-Laufzeittest wurden in meiner Umgebung nicht durchgeführt.

---

## Project 287 – Residente INT-21h-Schnittstelle

### Zwischenmeldungen

> Ich prüfe die bestehende INT-21h-Schnittstelle, den PE32-Loader und die Programmstartlogik beider Umgebungen. Ziel ist eine residente DOS-Kompatibilitätsschicht mit einer klaren Unterscheidung zwischen DOS32- und WIN32-Anwendungen.

> Dabei ist ein wichtiger Konflikt aufgetaucht: Der PIC verwendet Interrupt `0x21` derzeit für die Tastatur (IRQ1). Ich verlege die Hardware-IRQs auf `0x30–0x3F`, damit `INT 21h` als eigener Ring-3-Softwareinterrupt verfügbar wird. Die bestehende PE-Katalogprüfung und der GUI-MessageBox-Mechanismus bleiben erhalten.

> Die residente INT-21h-Schnittstelle und die PE32-Erkennung sind im Quellcode integriert. Der Text-Prompt erkennt nun WIN32-Programme und weist auf die GUI hin; unter der GUI läuft der Start über den vorhandenen geprüften Loader. Ich prüfe noch die Registerübergabe und die Kompilierung beider DOS-Prompts.

> Die ersten fünf Regressionstests sind bestanden. Sie prüfen unter anderem die INT-21h-Register und Carry-Flags, den Schutz vor ungültigen Benutzerzeigern, die Trennung von INT 80h sowie die GUI-Start- und MessageBox-Logik. Beide DOS-Prompts wurden außerdem als IA-32-COFF-Objekte kompiliert.

### Antwort

### ReactOS DE – Stage 254 / Project 287

Die residente **DOS-Interrupt-21h-Kompatibilitätsschicht** wurde auf Grundlage von Project 286 einschließlich aller bisherigen Hotfixes implementiert.

#### 1. Download

**[ReactOS_DE_Stage254_Project287_Source.zip](ReactOS_DE_Stage254_Project287_Source.zip)**  
Vollständiger Quellcode · 1.085 Archiveinträge · 3,28 MB

**[Project287_DOS21_Update.zip](Project287_DOS21_Update.zip)**  
Update für Project 286 · 20 Dateien · 89 KB

[Technische Dokumentation – DOS21_287.md](project287/reactos-de/DOS21_287.md)

#### 2. Aufbau der residenten INT-21h-Schnittstelle

`INT 0x21` steht sowohl in der dBASE-Textumgebung als auch in der ReactOS DE GUI als Ring-3-Softwareinterrupt zur Verfügung.

```mermaid
flowchart TD
  subgraph U[User Mode]
    A["dBASE Text · DOS32"] --> C["INT 0x21 · Ring 3"]
    B["ReactOS DE GUI · WIN32"] --> C
  end
  subgraph K[Kernel Mode]
    D["DOS21 Resident Service · Ring 0 · Environment Detection"]
    D --> E["OS Detection · REDE / DOS32 / GUI"]
    D --> F["PE32 Loader · Subsystem Check"]
    D --> G["DOS Services · Version / Exit"]
  end
  C --> D
```

![INT21 Resident Service](grafiken/03_INT21_Resident_Service.png)

*Gemeinsame residente Interrupt-Schnittstelle für beide Betriebsumgebungen.*

Die Schnittstelle bleibt beim Wechsel zwischen Textumgebung und GUI verfügbar. Technisch handelt es sich um einen residenten Protected-Mode-Kernelservice, also eine TSR-ähnliche Implementierung, nicht um ein klassisches 16-Bit-DOS-TSR-Programm.

#### 3. Verhalten beim Programmstart

| Aktuelle Umgebung | Programmtyp | Verhalten |
|---|---|---|
| dBASE Text | DOS32 | Bestehende DOS-Programmausführung |
| dBASE Text | WIN32 | ReactOS DE erkennen und auf GUI hinweisen |
| ReactOS DE GUI | WIN32 | Programm direkt starten |
| ReactOS DE GUI | DOS32 | Modale MessageBox anzeigen |

**dBASE DOS Prompt**

Bei folgender Eingabe:

```dos
C:\> CALC.EXE
```

erfolgt die Ausgabe:

```text
ReactOS DE detected: WIN32 application.
Start the GUI Desktop to run this program.
```

Der Benutzer kann anschließend in die ReactOS DE GUI wechseln.

**ReactOS DE GUI**

Wird dort eine unterstützte WIN32-Anwendung gestartet:

```dos
C:\> CALC.EXE
```

wird diese direkt über den vorhandenen PE32-Loader ausgeführt.

Wird dagegen beispielsweise folgende DOS32-Anwendung gestartet:

```dos
C:\> D:\DBASE\DBASEC.EXE
```

erscheint eine modale MessageBox.

```text
┌─ Application Error ─────────────────────────── × ┐
│                                                   │
│ (X) This DOS32 application cannot run under WIN32. │
│     Please use the dBASE text environment.       │
│                                                   │
│                      [ OK ]                       │
└───────────────────────────────────────────────────┘
```

![Application Error](grafiken/13_Application_Error.png)

*Schematische Darstellung der Fehlermeldung.*

#### 4. Neue INT-21h-Funktionen

Neben den klassischen DOS-Funktionsnummern wurden zwei ReactOS-DE-spezifische Funktionen eingeführt.

| AX / AH | Funktion |
|---|---|
| `AH = 0x30` | DOS-Kompatibilitätsversion abfragen |
| `AH = 0x4C` | Laufendes Programm beenden |
| `AX = 0xFEDA` | ReactOS DE und Betriebsumgebung erkennen |
| `AX = 0xFEDB` | PE32-Programmtyp ermitteln |

**ReactOS DE erkennen – NASM**

```nasm
BITS 32

REDE_SIGNATURE equ 0x45444552

ENV_DOS32      equ 1
ENV_WIN32      equ 2
ENV_OTHER      equ 3

DetectReactOS:
    mov eax, 0xFEDA
    int 0x21

    jc .unsupported

    cmp eax, REDE_SIGNATURE
    jne .unsupported

    cmp ebx, ENV_DOS32
    je .dos32

    cmp ebx, ENV_WIN32
    je .win32

    jmp .unsupported

.dos32:
    ; dBASE Text Environment
    ret

.win32:
    ; ReactOS DE GUI
    ret

.unsupported:
    ; Unsupported environment
    ret
```

Die Rückgabesignatur `0x45444552` entspricht im Speicher der ASCII-Zeichenfolge `REDE`.

**Rückgaberegister**

| Register | Bedeutung |
|---|---|
| `EAX` | ReactOS-DE-Signatur |
| `EBX = 1` | dBASE-Textumgebung |
| `EBX = 2` | ReactOS DE GUI |
| `EBX = 3` | Andere Betriebsumgebung |
| `CF = 0` | Erfolgreich |
| `CF = 1` | Fehler |

**Programmtyp ermitteln**

```nasm
section .data

    filename db "CALC.EXE", 0

section .text

    mov eax, 0xFEDB
    mov edx, filename
    int 0x21

    jc .error

    cmp eax, 2
    je .win32

    cmp eax, 3
    je .dos32
```

Hierfür wird der PE32-Header der angegebenen Datei untersucht.

#### 5. Änderungen am PIC und der IDT

Die bisherige Interruptbelegung führte zu einem Konflikt: `INT 0x21` war bereits durch IRQ1 (Tastatur) belegt.

Deshalb wurde der Hardware-Interruptbereich für den produktiven Stage-30-Kernel verschoben.

| Interrupt | Bisher | Neu |
|---|---:|---:|
| Timer IRQ0 | `0x20` | `0x30` |
| Tastatur IRQ1 | `0x21` | `0x31` |
| Master PIC | `0x20–0x27` | `0x30–0x37` |
| Slave PIC | `0x28–0x2F` | `0x38–0x3F` |
| DOS-Softwareinterrupt | — | `0x21` |
| System Calls | `0x80` | `0x80` |

Die vorhandene INT-80h-Schnittstelle bleibt unverändert.

#### 6. Neuer DOS-Befehl zur Diagnose

In beiden DOS-Prompts steht zusätzlich der Befehl `DOS21` zur Verfügung.

```dos
C:\> DOS21
ReactOS DE / INT 21h resident / DOS32

C:\> DOS21 CALC.EXE
PE32: WIN32 graphical application

C:\> DOS21 DBASEC.EXE
PE32: DOS32/console application
```

Damit kannst du die residente Schnittstelle und die Programmerkennung direkt testen, ohne ein eigenes Assemblerprogramm erstellen zu müssen.

#### 7. Build

Dein bisheriger Build-Befehl bleibt unverändert:

```bash
python build_iso.py --stage 30  \
    --pack-pe                   \
    --pack-kernel=lzma          \
    --pack-native=lzma          \
    --rebuild --rdp 16
```

Die GMP32.DLL, CABINET-Kompression, RDP-Erweiterungen und das Command Window bleiben erhalten.

#### 8. Testergebnisse

**8 von 8 Regressionstests bestanden**

| Prüfung | Ergebnis |
|---|---|
| INT-21h-Service-Dispatcher | OK |
| Registerübergabe und Carry-Flag | OK |
| Prüfung ungültiger Benutzerzeiger | OK |
| IA-32-Interrupt-Handler assembliert | OK |
| PIC- und IDT-Zuordnung | OK |
| PE32-Programmerkennung | OK |
| MessageBox-Logik | OK |
| DOS-Prompt als IA-32-COFF kompiliert | OK |
| ZIP-Integritätsprüfung | OK |
| Vollständiger ISO-Build und QEMU-Test | Ausstehend |

#### 9. Aktuelle Grenzen und weitere Ausbaumöglichkeiten

Noch nicht implementiert sind die vollständigen klassischen DOS-Interruptfunktionen:

| DOS-Funktion | Bedeutung |
|---|---|
| `AH = 0x09` | Zeichenkettenausgabe |
| `AH = 0x25` | Interruptvektor setzen |
| `AH = 0x31` | Terminate and Stay Resident |
| `AH = 0x35` | Interruptvektor abfragen |
| `AH = 0x3C` | Datei erstellen |
| `AH = 0x3D` | Datei öffnen |
| `AH = 0x3E` | Datei schließen |
| `AH = 0x3F` | Datei lesen |
| `AH = 0x40` | Datei schreiben |
| `AH = 0x48` | Speicher reservieren |
| `AH = 0x49` | Speicher freigeben |
| `AH = 0x4B` | EXEC – Programm laden und ausführen |

Die aktuelle Implementierung nutzt für den Programmstart weiterhin den vorhandenen PE32-Loader mit seinen Sicherheitsprüfungen. Beliebige externe Windows-Programme werden dadurch noch nicht automatisch kompatibel. Auch ist die Unterscheidung anhand des PE-Subsystems eine projektspezifische Konvention, da echte Windows-Konsolenprogramme ebenfalls Subsystem 3 verwenden können.

Ich habe bewusst noch keinen automatischen Wechsel von der Textumgebung zur GUI eingebaut. Die native Interruptausführung und die geänderte Hardware-IRQ-Belegung müssen außerdem noch unter QEMU überprüft werden.

**Project 287 ist der neue Entwicklungsstand.** Gegenüber Project 286 wurden 16 Dateien geändert und vier hinzugefügt. Die übrigen 1.065 Archiveinträge sind bytegenau unverändert.

---

## Project 288 – Zwölf DOS-Dienste und TSR

### Zwischenmeldungen

> Ich prüfe Project 287 auf die vorhandenen Kernel-Funktionen für Dateien, Speicher und Prozessstart. Die DOS-Dienste sollen diese nutzen; insbesondere beim Setzen von Interruptvektoren und bei TSRs muss die Trennung zwischen Ring 0 und Ring 3 erhalten bleiben.

> Die vorhandene Runtime hat keine Real-Mode-Segmentverwaltung, aber bereits einen privaten Ring-3-Adressraum, FAT32-Zugriff und einen VM-Allocator. Ich verwende deshalb für INT 21h eine dokumentierte 32-Bit-ABI: Dateihandles pro Prozess, flache Speicheradressen und virtuelle Interruptvektoren. Ein TSR darf nicht die Hardware-IDT des Kernels überschreiben.

> Die zwölf DOS-Funktionsnummern sind im Dispatcher umgesetzt. Für TSRs gibt es jetzt zusätzlich die virtuellen Softwareinterrupts `60h–67h`; dabei bleibt der residente Code im eigenen Prozessadressraum. Die vier kleinen Test-EXEs für DOS32 und WIN32 wurden bereits als importfreie PE32-Dateien assembliert und gelinkt. Jetzt prüfe ich die Dateioperationen, das Entladen von TSRs und die Einbindung in beide Prompts.

> Der neue Host-Test hat die FAT32-Dateioperationen, Speicherreservierung und -freigabe, die Handle-Isolation sowie den TSR-Zustandswechsel erfolgreich geprüft. Auch die vier Test-EXEs lassen sich mit dem vorhandenen PE32-Loader in getrennte Adressräume laden. Die tatsächliche Interruptausführung in QEMU ist noch nicht geprüft.

### Antwort

### ReactOS DE – Stage 254 / Project 288

Die zwölf zusätzlichen DOS-Interruptfunktionen wurden auf Basis von **Project 287** implementiert. Sie stehen sowohl in der dBASE-Textumgebung als auch unter der ReactOS DE GUI zur Verfügung.

#### 1. Download

**[ReactOS_DE_Stage254_Project288_Source.zip](ReactOS_DE_Stage254_Project288_Source.zip)**  
Vollständiger Quellcode · 1.093 Archiveinträge · 3,30 MB

**[Project288_DOS21_Update.zip](Project288_DOS21_Update.zip)**  
Update für Project 287 · 32 Dateien · 125 KB

[Technische Dokumentation – DOS21_288.md](p288/reactos-de/DOS21_288.md)

#### 2. Implementierte DOS-Funktionen

| AH | Funktion | Status |
|---|---|---|
| `0x09` | Zeichenkettenausgabe | Implementiert |
| `0x25` | Interruptvektor setzen | Virtuelle Vektoren |
| `0x31` | Terminate and Stay Resident | Implementiert |
| `0x35` | Interruptvektor abfragen | Virtuelle Vektoren |
| `0x3C` | Datei erstellen | Implementiert |
| `0x3D` | Datei öffnen | Implementiert |
| `0x3E` | Datei schließen | Implementiert |
| `0x3F` | Datei lesen | Implementiert |
| `0x40` | Datei schreiben | Implementiert |
| `0x48` | Speicher reservieren | Implementiert |
| `0x49` | Speicher freigeben | Implementiert |
| `0x4B` | EXEC – Programm ausführen | Für registrierte Standalone-PE32 |

Die Implementierung nutzt den vorhandenen FAT32-Treiber, den ISO9660-Treiber, den Virtual Memory Manager und die PE32-Prozessverwaltung.

#### 3. Aufbau der DOS-Kompatibilitätsschicht

```mermaid
flowchart TD
  subgraph U[Ring 3]
    A["dBASE Text · DOS32"] --> C["INT 21h / INT 60h–67h"]
    B["ReactOS DE GUI · WIN32"] --> C
  end
  subgraph K[Ring 0]
    D["DOS21 Dispatcher · Register · CF · Pointer Validation"]
    D --> E["Dateisystem · FAT32 / ISO9660"]
    D --> F["Speicherverwaltung · Virtual Memory"]
    D --> G["PE32 Loader · EXEC / Process"]
    D --> H["TSR Manager · Virtual Interrupts"]
  end
  C --> D
```

![DOS21 Dispatcher](grafiken/04_DOS21_Dispatcher.png)

Alle Funktionen verwenden eine gemeinsame 32-Bit-Protected-Mode-Schnittstelle. Benutzerprogramme bleiben im Ring 3 und erhalten keinen direkten Schreibzugriff auf die Hardware-IDT des Kernels.

#### 4. Programmierung mit NASM

Die DOS-Funktionsnummern bleiben erhalten. Statt der klassischen 16-Bit-Segmentadressen werden lineare 32-Bit-Adressen verwendet.

**AH = 09h – Zeichenkettenausgabe**

```nasm
BITS 32

section .data

    message db "Hallo Welt", 13, 10, "$"

section .text

    mov eax, 0x0900
    mov edx, message
    int 0x21

    jc .error
```

**AH = 3Ch / 40h / 3Eh – Datei erstellen und schreiben**

```nasm
section .data

    filename db "C:\TEST.TXT", 0
    content  db "Hallo Welt", 13, 10
    size     equ $ - content

section .text

    ; Datei erstellen
    mov eax, 0x3C00
    xor ecx, ecx
    mov edx, filename
    int 0x21
    jc .error

    ; Datei-Handle sichern
    mov ebx, eax

    ; Daten schreiben
    mov eax, 0x4000
    mov ecx, size
    mov edx, content
    int 0x21
    jc .write_error

    ; Datei schließen
    mov eax, 0x3E00
    int 0x21
    jc .error

    jmp .done

.write_error:
    mov eax, 0x3E00
    int 0x21

.error:
    ; Fehlerbehandlung

.done:
```

**AH = 48h / 49h – Dynamische Speicherverwaltung**

Die Speichergröße wird weiterhin in Paragraphen zu jeweils 16 Bytes angegeben.

```nasm
; 4096 Bytes reservieren
mov eax, 0x4800
mov ebx, 256
int 0x21
jc .error

; EAX enthält die lineare Speicheradresse
mov edi, eax

mov dword [edi], 0x12345678

; Speicher wieder freigeben
mov eax, 0x4900
mov ebx, edi
int 0x21
jc .error
```

Der Speicher wird dem jeweiligen Prozess zugeordnet und kann nicht von anderen Prozessen freigegeben werden.

#### 5. TSR – Terminate and Stay Resident

Für residente Programme wurden acht virtuelle Softwareinterrupts reserviert.

| Interruptbereich | Verwendung |
|---|---|
| `0x00–0x1F` | CPU-Ausnahmen |
| `0x21` | DOS-Kompatibilitätsschicht |
| `0x30–0x3F` | Hardware-IRQs |
| `0x60–0x67` | TSR-Softwareinterrupts |
| `0x80` | Bestehende Kernel-Systemaufrufe |

Ein TSR besitzt den neuen Prozesszustand `UL_RESIDENT`.

```mermaid
flowchart TD
  A[UL_READY] --> B[UL_RUNNING]
  B -->|AH=4Ch| C[UL_EXITED]
  B -->|AH=31h| D[UL_RESIDENT]
  D -->|Unload| E[Freigegeben]
```

![TSR Prozesszustaende](grafiken/05_TSR_Prozesszustaende.png)

**Beispiel eines TSR-Programms**

```nasm
BITS 32

section .text

start:

    ; Interrupt 60h registrieren
    mov eax, 0x2560
    mov edx, MyInterrupt
    int 0x21
    jc .error

    ; Programm resident halten
    mov eax, 0x3100
    xor edx, edx
    int 0x21

.error:

    mov eax, 0x4C01
    int 0x21

MyInterrupt:

    mov eax, [esp + 4]
    add eax, 42
    clc

    ret 28
```

Ein anderes Programm kann anschließend den residenten Dienst aufrufen:

```nasm
mov eax, 7
int 0x60

; Ergebnis: EAX = 49
```

Der Handler verwendet eine definierte 32-Bit-`stdcall`-Schnittstelle mit sieben Registerargumenten. Deshalb erfolgt die Rückkehr über `RET 28` und nicht über `IRET`.

Bis zu acht TSR-Prozesse können gleichzeitig resident gehalten werden. Sie behalten ihren privaten Adressraum und können auch beim Wechsel zwischen Textumgebung und GUI erhalten bleiben.

#### 6. Dateisystem und DOS-Fehlercodes

| Eigenschaft | Unterstützung |
|---|---|
| Laufwerk C: | FAT32, Lesen und Schreiben |
| Laufwerk D: | ISO9660, nur Lesen |
| Dateinamen | DOS 8.3 |
| Dateihandles pro Prozess | 16 |
| Standardausgabe | Handle 1 |
| Standardfehlerausgabe | Handle 2 |
| Maximale Größe je Lese-/Schreibaufruf | 65.535 Bytes |
| Automatische Handle-Freigabe | Beim Prozessende |
| Zugriffsschutz | Registry- und Auslagerungsdateien |

Bei einem Fehler wird das Carry-Flag gesetzt und ein Fehlercode in EAX zurückgegeben.

| EAX | Bedeutung |
|---:|---|
| 1 | Invalid function |
| 2 | File not found |
| 3 | Invalid path |
| 4 | Too many open files |
| 5 | Access denied |
| 6 | Invalid handle |
| 8 | Insufficient memory |
| 9 | Invalid memory block |
| 11 | Invalid executable format |
| 29 | Write fault |
| 30 | Read fault |
| 32 | Sharing violation |

#### 7. Vier neue PE32-Testprogramme

Die folgenden Testprogramme werden beim Build automatisch erzeugt und in die ISO integriert.

| Programm | Umgebung | Funktion |
|---|---|---|
| `DOS21T.EXE` | dBASE Text | Datei-, Speicher- und Interrupttest |
| `DOS21G.EXE` | GUI | Datei-, Speicher- und Interrupttest |
| `TSR21T.EXE` | dBASE Text | Residenter INT-60h-Dienst |
| `TSR21G.EXE` | GUI | Residenter INT-60h-Dienst |

**Beispiel im dBASE DOS Prompt**

```dos
DOS21 RUN DOS21T.EXE
DOS21 RUN TSR21T.EXE
DOS21 CALL 7
```

Erwartete Ausgabe:

```text
C:\> DOS21 RUN DOS21T.EXE
DOS21: memory, local vector and file test.
DOS21 tests OK.
Exit code: 0

C:\> DOS21 RUN TSR21T.EXE
TSR21 installed on INT 60h.
Exit code: 0
Resident PID: ...

C:\> DOS21 CALL 7
INT 60h result: 49
```

![DOS21 Testkonsole](grafiken/14_DOS21_Testkonsole.png)

*Erwartete Testausgabe, kein QEMU-Screenshot.*

Zum Entladen des TSRs verwendest du `DOS21 UNLOAD`, gefolgt von der ausgegebenen Prozess-ID.

**Hinweis:** Der Dateitest erstellt beziehungsweise überschreibt `C:\DOS21TST.TXT`.

#### 8. Build

Dein bisheriger Build-Befehl bleibt unverändert:

```bash
python build_iso.py --stage 30  \
    --pack-pe                   \
    --pack-kernel=lzma          \
    --pack-native=lzma          \
    --rebuild --rdp 16
```

GMP32.DLL, CABINET-Kompression, Command Window und sämtliche bisherigen RDP-Erweiterungen bleiben erhalten.

#### 9. Testergebnisse

**6 von 6 automatisierten Regressionstests bestanden**

| Prüfung | Ergebnis |
|---|---|
| Bestehende Project-287-Funktionen | OK |
| FAT32-Dateioperationen | OK |
| ISO9660-Dateioperationen | OK |
| Speicherreservierung und Freigabe | OK |
| Handle-Isolation | OK |
| Virtuelle Interruptvektoren | OK |
| TSR-Prozesszustände | OK |
| Assemblierung der acht Interrupt-Gates | OK |
| Erstellung der vier PE32-Testprogramme | OK |
| Laden der Testprogramme durch PE32-Loader | OK |
| Kompilierung beider DOS-Prompts | OK |
| ZIP-Integritätsprüfung | OK |
| Native Interruptausführung unter QEMU | Ausstehend |

Die Regressionstests kannst du auch separat starten:

```bash
python -m unittest test_project287 test_project288 -v
```

#### 10. Aktuelle Einschränkungen

Die DOS-Kompatibilitätsschicht ist bewusst auf Protected Mode ausgelegt. Sie stellt noch keine vollständige Emulation des klassischen MS-DOS dar.

Insbesondere akzeptiert `AH=4Bh` momentan nur registrierte, importfreie PE32-Standalone-Programme, deren SHA-256-Prüfsumme im Kernel hinterlegt ist. Beliebige externe EXE- und COM-Dateien sowie klassische DOS-EXEC-Parameterblöcke werden noch nicht unterstützt. Die bisherige GUI-Programmstartlogik bleibt davon unabhängig.

Auch werden TSRs momentan ausschließlich über Softwareinterrupts aufgerufen, nicht über Hardware-IRQs oder einen Hintergrund-Scheduler.

Die Host-Tests prüfen die tatsächliche Dateisystem- und Speicherverwaltung. Die EXEC- und TSR-Aufrufübergänge wurden mit simulierten Ausführungscallbacks getestet. Ein vollständiger ISO-Build und die native Interruptausführung konnten mangels NASM, QEMU und xorriso hier nicht überprüft werden.

**Project 288 ist der neue Entwicklungsstand.** Es wurden 24 Dateien geändert und acht hinzugefügt. Die übrigen 1.061 Dateien sind gegenüber deiner Project-287-Basis bytegenau unverändert geblieben.

---

## Project 289 – Dynamischer Standalone-EXEC

### Zwischenmeldungen

> Ich prüfe die EXEC-Freigabe in Project 288. Die feste SHA-256-Zulassung soll entfallen, während die PE32-Validierung und die Isolation der Ring-3-Prozesse erhalten bleiben.

> Die SHA-256-Liste ist nur für die bisherigen Standalone-Programme erforderlich; die internen GUI- und Netzwerkmodule verwenden sie ebenfalls, allerdings für eine andere, privilegiertere Startschnittstelle. Ich entferne deshalb die Bindung ausschließlich für `INT 21h / AH=4Bh` und lasse die Vertrauensprüfung der Systemmodule unverändert. Eine EXE kann dann direkt von FAT32 (C:) oder ISO9660 (D:) geladen werden.

> Die neue Ladeprüfung funktioniert bereits mit drei frisch erzeugten EXE-Dateien, die in keinem Kernel-Katalog stehen. Darunter ist ein PE32-Programm mit der üblichen ImageBase `0x00400000`, das der Loader bei vorhandenen Relokationen in den Ring-3-Adressbereich verschiebt. Auch die bisherigen DOS21-Tests und die SHA-256-Prüfung der internen Systemmodule sind weiterhin erfolgreich.

### Antwort

### ReactOS DE – Stage 254 / Project 289

Die feste SHA-256-Zulassungsliste für PE32-Standalone-Programme wurde entfernt. Als verbindliche Basis habe ich **Project 288** verwendet.

Du kannst jetzt kompatible PE32-Programme nachträglich auf dein FAT32-Diskimage kopieren und ausführen, **ohne den Kernel oder das ISO erneut erstellen zu müssen.**

#### 1. Download

**[ReactOS_DE_Stage254_Project289_Source.zip](ReactOS_DE_Stage254_Project289_Source.zip)**  
Vollständiger Quellcode · 1.096 Archiveinträge · 3,31 MB

**[Project289_Standalone_EXEC_Update.zip](Project289_Standalone_EXEC_Update.zip)**  
Update für Project 288 · 10 Dateien · 40 KB

[Technische Dokumentation – DOS21_289.md](p289/reactos-de/DOS21_289.md)

#### 2. Neuer dynamischer PE32-Loader

Der Aufruf `INT 21h` mit `AH = 0x4B` benötigt keine Registrierung des auszuführenden Programms mehr.

```mermaid
flowchart TD
  A["dBASE Text · DOS Prompt"] --> C["INT 21h / AH = 4Bh · EXEC"]
  B["ReactOS DE GUI · DOS Prompt"] --> C
  C --> D["Datei laden · FAT32 / ISO9660"]
  D --> E["PE32-Validierung · Header, Sektionen, Subsystem"]
  E --> F["Privater Prozessadressraum · Relokationen und Speicherzuordnung"]
  F --> G["EntryPoint ausführen · Ring 3"]
```

![PE32 EXEC Loader](grafiken/06_PE32_EXEC_Loader.png)

| Eigenschaft | Project 288 | Project 289 |
|---|---|---|
| SHA-256-Registrierung | Erforderlich | Nicht erforderlich |
| Kernel-Neubuild für neue EXEs | Erforderlich | Nicht erforderlich |
| Eigene EXE-Dateien auf C: | Nein | Ja |
| Eigene EXE-Dateien auf D: | Nein | Ja |
| Automatische EXE-Erkennung | Katalogbasiert | Dynamisch |
| Privater Adressraum | Ja | Ja |
| TSR-Unterstützung | Ja | Ja |
| PE32-Validierung | Ja | Ja |

Die SHA-256-Prüfung der internen Kernelmodule, Systembibliotheken und kooperativen GUI- und Netzwerk-Anwendungen bleibt erhalten.

#### 3. Programme ausführen

Angenommen, du hast folgende Dateien auf deinem FAT32-Datenträger:

```text
C:\
├── HELLO.EXE
├── TEST.EXE
├── MYTSR.EXE
└── BIN\
    └── MYAPP.EXE
```

Dann kannst du im DOS Prompt beispielsweise eingeben:

```dos
C:\> HELLO.EXE

C:\> TEST

C:\> C:\BIN\MYAPP.EXE

C:\> DOS21 RUN MYTSR.EXE
```

Die Dateiendung `.EXE` kann bei einfachen Programmnamen entfallen.

Auch Programme auf der ISO können über einen absoluten Pfad ausgeführt werden:

```dos
D:\> D:\DBASE\HELLO.EXE
```

**Verhalten der Betriebsumgebungen**

| Programmtyp | dBASE Text | ReactOS DE GUI |
|---|---|---|
| DOS32 Standalone | Ausführen | MessageBox |
| WIN32 Standalone | Hinweis auf GUI | Ausführen |
| DOS32 TSR | Installieren | Abweisen |
| WIN32 TSR | Abweisen | Installieren |
| Fehlerhafte PE32-Datei | Abweisen | Abweisen |

#### 4. Eigenes PE32-Programm mit NASM erstellen

Als einfaches Testprogramm kannst du folgende Datei `hello.asm` erstellen:

```nasm
BITS 32

section .text

global _entry

_entry:

    mov eax, 0x0900
    mov edx, message
    int 0x21

    mov eax, 0x4C00
    int 0x21

section .rdata

    message db "Hallo Welt!", 13, 10, "$"
```

**Assemblieren**

```bash
nasm -f win32 hello.asm -o hello.obj
```

**Als DOS32-Programm linken**

```bash
lld-link \
    /entry:entry \
    /subsystem:console \
    /machine:x86 \
    /nodefaultlib \
    /safeseh:no \
    /fixed \
    /base:0x64000000 \
    /out:HELLO.EXE \
    hello.obj
```

**Als WIN32-Programm linken**

```bash
lld-link \
    /entry:entry \
    /subsystem:windows \
    /machine:x86 \
    /nodefaultlib \
    /safeseh:no \
    /fixed \
    /base:0x64000000 \
    /out:HELLOW.EXE \
    hello.obj
```

Anschließend genügt es, die EXE-Dateien auf das Diskimage zu kopieren.

Eine Änderung an `build.py`, `build_shell54.py` oder der Kernel-SHA-256-Tabelle ist dafür nicht mehr notwendig.

#### 5. Dynamische Relokationen

Der Loader unterstützt auch PE32-Programme, deren bevorzugte ImageBase außerhalb des vorgesehenen Benutzeradressraums liegt, sofern gültige Relokationen vorhanden sind.

```mermaid
flowchart TD
  A["Ursprüngliche PE32 ImageBase: 0x00400000"] -->|HIGHLOW Relokationen| B["Neue ImageBase im Ring 3: 0x40000000"]
```

![PE32 Relokation](grafiken/07_PE32_Relokation.png)

| Eigenschaft | Wert |
|---|---|
| Architektur | IA-32 |
| Dateiformat | PE32 |
| Maximale Dateigröße | 32 MiB |
| Maximale Imagegröße | 32 MiB |
| Standalone-Imagebereich | `0x40000000–0x67FFFFFF` |
| Relokationstyp | `IMAGE_REL_BASED_HIGHLOW` |
| Ausführungsebene | Ring 3 |

#### 6. EXEC innerhalb eines eigenen Programms

Ein PE32-Programm kann jetzt weitere kompatible Programme dynamisch starten.

```nasm
section .data

    filename db "C:\BIN\MYAPP.EXE", 0

section .text

    mov eax, 0x4B00
    xor ebx, ebx
    mov edx, filename
    int 0x21

    jc .error

    ; EAX = Exit-Code
    ; EBX = Resident PID oder 0

    jmp .done

.error:

    ; EAX = DOS-Fehlercode

.done:
```

Auch nachträglich hinzugefügte TSR-Programme können auf diese Weise geladen werden.

#### 7. Betriebssystem erstellen

Für den einmaligen Wechsel auf Project 289 verwendest du weiterhin deinen bisherigen Build-Befehl:

```bash
python build_iso.py --stage 30  \
    --pack-pe                   \
    --pack-kernel=lzma          \
    --pack-native=lzma          \
    --rebuild --rdp 16
```

Danach ist für neue kompatible Standalone-EXE-Dateien kein weiterer Kernel-Build erforderlich.

#### 8. Testergebnisse

**8 von 8 Regressionstests bestanden**

| Prüfung | Ergebnis |
|---|---|
| Dynamisches Laden von FAT32 | OK |
| Dynamisches Laden von ISO9660 | OK |
| Drei neu erzeugte, nicht registrierte EXEs | OK |
| Relokation von `0x00400000` | OK |
| Ablehnung ungültiger PE32-Header | OK |
| Ablehnung inkompatibler DLL-Importe | OK |
| Bestehende TSR-Funktionen | OK |
| SHA-256-Prüfung der Systemmodule | OK |
| Kernel-Supervisor kompiliert | OK |
| dBASE DOS Prompt kompiliert | OK |
| GUI DOS Prompt kompiliert | OK |
| ZIP-Integritätsprüfung | OK |
| Native QEMU-Ausführung | Ausstehend |

Die Regressionstests können separat ausgeführt werden:

```bash
python -m unittest \
    test_project287 \
    test_project288 \
    test_project289 -v
```

#### 9. Verbleibende Einschränkungen

Die Registrierungspflicht ist vollständig aufgehoben. Es handelt sich aber weiterhin um einen **Standalone-PE32-Loader**.

Noch nicht unterstützt werden:

- Beliebige externe DLL-Importe.
- CABINET-gepackte externe Standalone-Programme.
- PE64-Anwendungen.
- Klassische DOS-COM- und 16-Bit-MZ-Programme.
- Kommandozeilenparameter und Environment-Blöcke für externe Prozesse.
- Direkter Start beliebiger EXEs per Doppelklick im Explorer.

Darüber hinaus fehlt noch ein Scheduler beziehungsweise Watchdog, der fehlerhafte Programme mit Endlosschleifen automatisch beendet. Solche Programme können momentan das System blockieren. Die Host-Tests haben das Laden und die Speicherabbildung geprüft, nicht die tatsächliche Programmausführung unter QEMU.

**Project 289 ist der neue Entwicklungsstand.** Sieben Dateien wurden geändert und drei hinzugefügt. Die übrigen 1.086 Archiveinträge sind gegenüber Project 288 bytegenau unverändert geblieben.

---

## Project 290 – Datenträgerbeschleunigung

### Zwischenmeldungen

> Ja. Ich schaue mir in Project 289 besonders die FAT32-Clusterketten, den IDE-Treiber und die Schreibzugriffe an. Bei vielen kleinen Datenträgerzugriffen lässt sich häufig deutlich mehr Geschwindigkeit herausholen, ohne das Dateisystemformat zu ändern.

> Ich habe zwei konkrete Bremsen gefunden: Beim Öffnen vieler Dateidialoge wird C: erneut vollständig gemountet, einschließlich des Vergleichs beider FAT-Kopien. Außerdem zerfällt ein 4-KiB-ATA-Transfer ohne aktiven MULTIPLE-Modus in acht einzelne Befehle. Ich optimiere beide Stellen, ohne die FAT-Spiegelprüfung beim echten Mount oder die Schreib-Flushes abzuschalten.

> Die ersten Regressionstests sind bestanden. Im ATA-Testmodell benötigt eine 4-KiB-Leseoperation jetzt nur noch einen statt acht ATA-Befehlen. Ich ergänze noch gezielte Tests für fragmentierte Dateien und stelle sicher, dass ein ausdrücklich angefordertes `MOUNT C:` weiterhin beide FAT-Kopien kontrolliert.

> Die Messungen im Host-Test zeigen jetzt: Ein erneuter interner Mount-Aufruf benötigt keine Datenträgerzugriffe mehr, während der ausdrückliche Mount des Testdatenträgers weiterhin 1.102 Sektorlesevorgänge ausführt. Bei einer Datei mit 200 zusammenhängenden FAT32-Clustern sinkt die Zahl der FAT-Metadatenlesevorgänge von 199 auf zwei. Auch der gemeinsame FAT-/ATA-Test mit blockweiser Datenübertragung und simuliertem Schreibfehler ist bestanden.

### Antwort

Ja, definitiv. Ich habe den Datenträgerzugriff von **Project 289 analysiert und als Project 290 optimiert**. Dabei lagen die größten Bremsen im FAT32-Dateisystem, der wiederholten Datenträgerinitialisierung und den einzelnen ATA-Sektorzugriffen.

### ReactOS DE – Stage 254 / Project 290

**[ReactOS_DE_Stage254_Project290_Source.zip](ReactOS_DE_Stage254_Project290_Source.zip)**  
Vollständiger Quellcode · 1.097 Archiveinträge · 3,31 MB

**[Project290_Storage_Performance_Update.zip](Project290_Storage_Performance_Update.zip)**  
Update für Project 289 · 12 Dateien · 59 KB

[Technische Dokumentation – STORAGE290.md](p290/reactos-de/STORAGE290.md)

#### 1. Messergebnisse der Optimierungen

**Anzahl benötigter Datenträgeroperationen**

| Operation | Project 289 | Project 290 |
|---|---:|---:|
| Wiederholtes internes Mounten von C: | 1.102 | 0 |
| ATA-Lesebefehle für 4 KiB | 8 | 1 |
| ATA-Datenschreibbefehle für 4 KiB | 8 | 1 |
| FAT-Metadatenzugriffe bei 200 Clustern | 199 | 2 |

```text
Wiederholtes internes Mounten von C:
289 ████████████████████████████████ 1102
290                                    0
ATA-Lesebefehle für 4 KiB
289 ████████████████████████████████    8
290 ████                                1
ATA-Datenschreibbefehle für 4 KiB
289 ████████████████████████████████    8
290 ████                                1
FAT-Metadatenzugriffe bei 200 Clustern
289 ████████████████████████████████  199
290 ▏                                   2
```

![Storage Performance](grafiken/16_Storage_Performance.png)

*Ergebnisse aus den Host-Regressionstests. Die Anzahl der Operationen ist nicht mit der tatsächlichen Zeitersparnis unter QEMU gleichzusetzen. Die Balken sind jeweils auf den Ausgangswert der Operation normiert.*

#### 2. Implementierte Beschleunigungen

**FAT32-Sektor-Cache**

Bisher wurde beim Durchlaufen einer Clusterkette häufig derselbe FAT-Sektor erneut vom Datenträger gelesen.

Ein FAT32-Sektor enthält bereits 128 Clustereinträge. Jetzt wird dieser Sektor während des Durchlaufens einer Clusterkette im Arbeitsspeicher gehalten.

```mermaid
flowchart TD
  subgraph A["Bisher – wiederholte Datenträgerzugriffe"]
    direction LR
    C1[Cluster 1] --> R1[Disk Read]
    C2[Cluster 2] --> R2[Disk Read]
    C3[Cluster 3] --> R3[Disk Read]
    C4[Cluster 4] --> R4[Disk Read]
    C5[Cluster 5] --> R5[Disk Read]
  end
  subgraph B["Jetzt – FAT-Sektor im RAM"]
    D["Disk Read · 512 Bytes"] --> S["FAT-Sektor im RAM: 1 | 2 | 3 | 4 | 5"]
  end
```

![FAT32 Sektorcache](grafiken/08_FAT32_Sektorcache.png)

Der Cache wird nicht über Änderungen der FAT-Clusterketten hinweg wiederverwendet. Dadurch werden veraltete Clustereinträge vermieden.

**Blockweises ATA-Lesen und -Schreiben**

Der IDE-Treiber kann nun mehrere aufeinanderfolgende Sektoren mit einem einzigen ATA-Befehl übertragen, auch wenn der ATA-MULTIPLE-Modus nicht aktiviert wurde.

| Eigenschaft | Wert |
|---|---:|
| Sektorgröße | 512 Bytes |
| Sektoren pro Transfer | Bis zu 8 |
| Blockgröße | 4.096 Bytes |
| ATA READ SECTORS | `0x20` |
| ATA WRITE SECTORS | `0x30` |
| ATA READ MULTIPLE | `0xC4` |
| ATA WRITE MULTIPLE | `0xC5` |
| ATA FLUSH CACHE | `0xE7` |

Aufeinanderfolgende Schreiboperationen werden nach Möglichkeit zusammengefasst. Ein notwendiger Cache-Flush erfolgt nach Abschluss des Blocks, statt nach jedem einzelnen Datensektor.

**Zusammenhängende Cluster erkennen**

Aufeinanderfolgende Cluster werden zu größeren zusammenhängenden Bereichen zusammengefasst.

Das verbessert insbesondere das Laden größerer Dateien, beispielsweise:

- PE32-Anwendungen und DLLs.
- dBASE-Programme und Bytecode-Dateien.
- DBF- und DBT-Dateien.
- Grafiken im Taschenrechner- und Paint-Umfeld.
- Schriftarten und Projektdateien.

Auch fragmentierte Dateien werden weiterhin korrekt verarbeitet.

**Wiederholtes Mounten vermeiden**

Beim Öffnen eines Dateidialogs wurde bisher teilweise das gesamte FAT32-Dateisystem erneut geprüft.

Das bereits erfolgreich eingebundene Laufwerk C: wird jetzt bei gewöhnlichen Dateizugriffen wiederverwendet.

Die ausdrücklichen DOS-Befehle behalten ihre bisherige Funktion:

```dos
MOUNT C:
DISKINFO C:
CHKDSK C:
```

Die vollständige FAT-Spiegelprüfung bleibt somit erhalten.

#### 3. INT 21h ebenfalls beschleunigt

Auch die in Project 288 eingeführten DOS-Dateifunktionen profitieren von den Änderungen.

| Funktion | Optimierung |
|---|---|
| `AH = 0x3C` | Beschleunigte Clusterreservierung |
| `AH = 0x3D` | Wiederverwendung des eingebundenen Datenträgers |
| `AH = 0x3F` | Blockweises Lesen |
| `AH = 0x40` | Blockweises Schreiben |
| `AH = 0x4B` | Beschleunigtes Einlesen von PE32-Programmen |

Die internen Transferpuffer der INT-21h-Dateioperationen wurden von 512 auf 4.096 Bytes vergrößert.

#### 4. Weitere sinnvolle Performance-Erweiterungen

Mit Project 290 sind noch nicht alle Möglichkeiten ausgeschöpft.

| Erweiterung | Erwartetes Potenzial | Status |
|---|---|---|
| FAT-Sektor-Cache | Hoch | Implementiert |
| Multi-Sector-I/O | Hoch | Implementiert |
| Zusammenhängende Cluster | Hoch | Implementiert |
| Mount-Cache | Hoch | Implementiert |
| Globaler Datenträger-Cache | Sehr hoch | Offen |
| Read-Ahead-Cache | Hoch | Offen |
| Write-Back-Cache | Sehr hoch | Offen |
| IDE Bus-Master DMA | Sehr hoch | Offen |
| AHCI-DMA für Festplatten | Sehr hoch | Offen |
| Asynchrones Disk-I/O | Sehr hoch | Offen |
| I/O-Scheduler | Hoch | Offen |
| Datenträger-Statistikfenster | Diagnose | Offen |

**Empfohlener nächster Schritt: globaler Disk-Cache**

Ich würde als nächste Erweiterung einen zentralen, dynamisch dimensionierbaren Datenträger-Cache im Kernel implementieren.

**Konfiguration eines zukünftigen Disk-Caches**

*Interaktives Berechnungsmodell – noch nicht Bestandteil des Betriebssystems. Hier als statische Markdown-Darstellung mit den ursprünglichen Eingabeoptionen und Formeln erhalten.*

- Installierter Arbeitsspeicher: 64, 128, 256 oder 512 MB; Vorgabe 128 MB.
- Disk-Cache: 1 MiB bis zu einem Viertel des Arbeitsspeichers, Schrittweite 1 MiB; Vorgabe 8 MiB.

| RAM | Einstellbarer Cache | Sektoren bei 8 MiB | 4-KiB-Blöcke bei 8 MiB | Übriger RAM | Anteil |
|---:|---:|---:|---:|---:|---:|
| 64 MiB | 1–16 MiB | 16.384 | 2.048 | 56 MiB | 12,50 % |
| 128 MiB | 1–32 MiB | 16.384 | 2.048 | 120 MiB | 6,25 % |
| 256 MiB | 1–64 MiB | 16.384 | 2.048 | 248 MiB | 3,13 % |
| 512 MiB | 1–128 MiB | 16.384 | 2.048 | 504 MiB | 1,56 % |

Für beliebige Werte `ram` und `cache` in MiB:

```text
Cachebare Sektoren = cache * 2048
4-KiB-Cache-Blöcke = cache * 256
RAM ohne Disk-Cache = ram - cache
Cache-Anteil = 100 * cache / ram
```

```text
128 MiB RAM, 8 MiB Cache:
██░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
██ Disk-Cache 8 MiB    ░ Übriger RAM 120 MiB
```

![Diskcache Konfiguration](grafiken/17_Diskcache_Konfiguration.png)

Für deine bisherige QEMU-Konfiguration mit 128 MB Arbeitsspeicher würde ich zunächst einen **8 MiB großen Disk-Cache** vorsehen.

Dieser könnte später über die Registry konfiguriert werden und sowohl der dBASE-Textumgebung als auch ReactOS DE und der Amiga-Umgebung zur Verfügung stehen.

#### 5. Build

Dein bisheriger Build-Befehl bleibt unverändert:

```bash
python build_iso.py --stage 30  \
    --pack-pe                   \
    --pack-kernel=lzma          \
    --pack-native=lzma          \
    --rebuild --rdp 16
```

#### 6. Testergebnisse

**22 von 22 Regressionstests bestanden**

| Prüfung | Ergebnis |
|---|---|
| ATA-Multi-Sector-Read | OK |
| ATA-Multi-Sector-Write | OK |
| ATA-Fehler während Blocktransfer | OK |
| FAT32-Sektor-Cache | OK |
| Fragmentierte Dateien | OK |
| FAT-Spiegelprüfung | OK |
| Registry-Speicherung und Wiederherstellung | OK |
| Paint-Dateispeicherung | OK |
| INT-21h-Dateioperationen | OK |
| Dynamischer PE32-Programmstart | OK |
| IA-32-Kompilierung mit `-Werror` | OK |
| ZIP-Integritätsprüfung | OK |
| QEMU-Geschwindigkeitsmessung | Ausstehend |

Ich habe bewusst noch keinen asynchronen Write-Back-Cache eingebaut, damit die Datenträgersicherheit und die Konsistenz der beiden FAT-Kopien erhalten bleiben.

Die Optimierungen betreffen hauptsächlich das FAT32-Laufwerk C: am IDE-Controller. ISO9660-, ATAPI- und USB-Zugriffe benötigen weitere, separate Optimierungen. Ein vollständiger ISO-Build und ein QEMU-Laufzeittest waren in meiner Umgebung nicht möglich.

**Project 290 ist der neue Entwicklungsstand.** Elf bestehende Dateien wurden geändert und eine Dokumentationsdatei hinzugefügt. Die übrigen 1.085 Archiveinträge sind unverändert.

---

## Project 291 – Globaler Disk-Cache

### Zwischenmeldungen

> Ich nehme Project 290 als Basis und prüfe die Schnittstellen der Datenträgertreiber. Der globale Cache soll gemeinsam von den Betriebsumgebungen genutzt werden, mit sicherer Invalidierung bei Schreibzugriffen und ohne verzögertes Schreiben als Standard.

> Ich setze den Cache unterhalb des Dateisystems an, damit FAT32, INT 21h und die normalen Programm- und Dateidialoge automatisch davon profitieren. Für die Speicherverwaltung nutze ich PMM-Seiten außerhalb des begrenzten Supervisor-Heaps. Schreibzugriffe bleiben synchron; bei einem Fehler darf keine veraltete Cache-Kopie zurückgegeben werden.

> Der Cache-Kern ist integriert: 4-KiB-Seiten werden erst bei Bedarf reserviert und bei Speicherdruck wieder freigegeben. Ich habe auch den separaten nativen Registry-/Font-Treiber berücksichtigt, damit dessen Schreibzugriffe keine veralteten Cache-Daten hinterlassen. Der native Kernelbaustein wurde bereits erfolgreich gelinkt. Jetzt prüfe ich gezielt Cache-Treffer, Schreibfehler und Speicherfreigabe.

> Die Cache-Tests zeigen jetzt bei 25 wiederholten 4-KiB-Leseoperationen keine weiteren ATA-Befehle und keine weiteren ISO-Sektorlesevorgänge. Auch Schreib- und Flush-Fehler, Gerätewechsel durch erneuten Probe-Aufruf sowie das Freigeben aller Cache-Seiten bei Speicherdruck wurden erfolgreich geprüft. Der Stage-30-Supervisor ließ sich mit aktiviertem Cache und RDP-Konfiguration für 16 Konten linken; dafür wurden PE-Katalog-Testdateien verwendet, kein vollständiges ISO.

> Die erweiterte Regression hat 27 Tests bestanden, einschließlich FAT32, Registry, DOS21, PE32-EXEC und VMM. Auch die separat gelinkte native Schreibstrecke wurde geprüft. Ich füge noch die dokumentierte Wahl zwischen automatischer Größe, 8 und 16 MiB sowie einer deaktivierten Cache-Konfiguration hinzu und erstelle das vollständige Project-291-Archiv.

### Antwort

### ReactOS DE – Stage 254 / Project 291

Der **globale Disk-Cache wurde implementiert**. Als verbindliche Basis dient Project 290 einschließlich der bisherigen FAT32- und ATA-Optimierungen.

#### 1. Download

**[ReactOS_DE_Stage254_Project291_Source.zip](ReactOS_DE_Stage254_Project291_Source.zip)**  
Vollständiger Quellcode · 1.103 Archiveinträge · 3,32 MB

**[Project291_Global_Disk_Cache_Update.zip](Project291_Global_Disk_Cache_Update.zip)**  
Update für Project 290 · 22 Dateien · 87 KB

[Technische Dokumentation – STORAGE291.md](p291/reactos-de/STORAGE291.md)

#### 2. Architektur des globalen Disk-Caches

Der Cache befindet sich unterhalb der Dateisystemschicht im Kernel. Dadurch profitieren alle drei Betriebsumgebungen automatisch von der Beschleunigung.

```mermaid
flowchart TD
  A["dBASE · Textumgebung"] --> D["Dateisystem · FAT32 / ISO9660"]
  B["ReactOS DE · GUI"] --> D
  C["AMIGA · Workbench"] --> D
  D --> E["Global Disk Cache 291 · Ring 0 · LRU · Write-Through"]
  subgraph P["Dynamische PMM-Speicherseiten"]
    P1[4 KiB] --- P2[4 KiB] --- P3[4 KiB] --- P4[4 KiB] --- P5[4 KiB] --- P6[4 KiB] --- P7[4 KiB] --- P8[4 KiB]
  end
  E --- P
  E --> F["IDE / ATA · Multi-Sector I/O"]
  E --> G["ATAPI / AHCI · Optische Datenträger"]
  F --> H["C: · FAT32"]
  G --> I["D: · ISO9660"]
```

![Globaler Diskcache](grafiken/09_Globaler_Diskcache.png)

| Eigenschaft | Implementierung |
|---|---|
| Ausführungsebene | Ring 0 |
| Standardgröße bei ausreichend RAM | 8 MiB |
| Konfigurierbare Maximalgröße | 16 MiB |
| Cache-Blockgröße | 4.096 Bytes |
| Speicherreservierung | Dynamisch über PMM |
| Cache-Organisation | 4-Way Set-Associative |
| Verdrängungsstrategie | LRU |
| Schreibstrategie | Write-Through |
| Cache-Invalidierung | Automatisch |
| Freigabe bei Speichermangel | Automatisch |
| Betriebsumgebungsübergreifend | Ja |

Der Cache bleibt auch beim Wechsel zwischen der dBASE-Textumgebung, der GUI und der Amiga-Umgebung erhalten.

#### 3. Dynamische Speicherverwaltung

Der Cache reserviert nicht sofort seine gesamte konfigurierte Größe. Stattdessen werden Speicherseiten erst dann angefordert, wenn tatsächlich Daten zwischengespeichert werden müssen.

Bei Speichermangel werden Cache-Seiten wieder an den Physical Memory Manager zurückgegeben.

**Disk-Cache bei 128 MiB Arbeitsspeicher**

*Interaktive Auswahl im Original: 2 MiB, 4 MiB, 8 MiB oder 16 MiB; Vorgabe 16 MiB. Alle Auswahlwerte sind hier als Tabelle wiedergegeben.*

| Maximaler Cache-Speicher | 4-KiB-Cache-Seiten | ATA-Sektoren (512 Bytes) | ISO-Sektoren (2.048 Bytes) | Verbleibender RAM |
|---:|---:|---:|---:|---:|
| 2 MiB | 512 | 4.096 | 1.024 | 126 MiB |
| 4 MiB | 1.024 | 8.192 | 2.048 | 124 MiB |
| 8 MiB | 2.048 | 16.384 | 4.096 | 120 MiB |
| 16 MiB | 4.096 | 32.768 | 8.192 | 112 MiB |

```text
 2 MiB  ▌░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
 4 MiB  █░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
 8 MiB  ██░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
16 MiB  ████░░░░░░░░░░░░░░░░░░░░░░░░░░░░
        █ Cache    ░ Verbleibender RAM
```

![Diskcache Kapazitaet](grafiken/18_Diskcache_Kapazitaet.png)

*Theoretische Kapazität ohne Kernel-, Verwaltungs- und sonstigen Speicherbedarf.*

Die automatische Konfiguration orientiert sich am tatsächlich verfügbaren physischen Speicher.

| Verfügbarer physischer Speicher bei Initialisierung | Automatisches Cache-Limit |
|---|---:|
| Unter 48 MiB | 2 MiB |
| Ab 48 MiB | 4 MiB |
| Ab 96 MiB | 8 MiB |
| Manuell konfiguriert | Bis zu 16 MiB |

Bei unzureichendem freiem Speicher wird das Limit entsprechend reduziert.

#### 4. Performance-Messungen

Die folgenden Ergebnisse wurden anhand des tatsächlichen Cache-Quellcodes mit simulierten Datenträgerzugriffen ermittelt.

**Wiederholtes Lesen eines 4-KiB-Datenblocks**  
25 weitere Leseoperationen nach erstmaligem Einlesen

```text
ATA / FAT32
Ohne globalen Cache  █████████████████████████ 25
Mit globalem Cache                             0
ISO9660
Ohne globalen Cache  █████████████████████████ 50
Mit globalem Cache                             0
```

![Diskcache Messungen](grafiken/19_Diskcache_Messungen.png)

| Cache-Trefferrate im Test | Zusätzliche Datenträgerzugriffe |
|---:|---:|
| 100 % | 0 |

Insbesondere beim wiederholten Laden von Programmen, DLLs, Schriftarten, DBF-Dateien, Verzeichnissen und dBASE-Include-Dateien sollte sich der Cache positiv bemerkbar machen.

Die tatsächliche Zeitersparnis unter QEMU wurde noch nicht gemessen.

#### 5. Cache-Kohärenz und Datenträgersicherheit

Ich habe bewusst zunächst einen **Write-Through-Cache** implementiert.

```mermaid
flowchart TD
  subgraph R[Leseoperation]
    A[Read Request] --> B{Cache Lookup}
    B -->|Hit| C[RAM]
    B -->|Miss| D[Disk]
    C --> E[Daten zurückgeben]
    D --> E
  end
  subgraph W[Schreiboperation]
    F[Write Request] --> G[Cache invalidieren]
    G --> H[Disk Write]
    H --> I[Disk Flush]
    I --> J[Status zurückgeben]
  end
```

![Cache Lese und Schreibpfad](grafiken/10_Cache_Lese_und_Schreibpfad.png)

Bei Schreiboperationen werden betroffene Cache-Einträge invalidiert. Die Daten werden weiterhin unmittelbar an den Datenträger geschrieben.

Auch folgende Situationen werden berücksichtigt:

- Schreib- und Lesefehler.
- Fehler beim ATA-Cache-Flush.
- Erneutes Mounten eines Laufwerks.
- Erneute Geräteinitialisierung.
- Änderungen an FAT32-Clusterketten.
- Registry-Speicherung durch den nativen Treiber.
- Freigabe von Cache-Seiten bei Speicherdruck.
- Herunterfahren des Betriebssystems.

Die Auslagerungsdatei `PAGEFILE.SYS` umgeht den globalen Disk-Cache, damit ausgelagerte Speicherseiten nicht unnötig wieder Arbeitsspeicher belegen.

#### 6. Build mit 16 MiB Disk-Cache

Für deine QEMU-Konfiguration mit 128 MiB kannst du jetzt auch einen 16 MiB großen Cache verwenden.

```bash
export REDE_DISKCACHE_MIB=16

python build_iso.py --stage 30  \
    --pack-pe                   \
    --pack-kernel=lzma          \
    --pack-native=lzma          \
    --rebuild --rdp 16
```

Folgende Werte werden unterstützt:

| Wert | Bedeutung |
|---|---|
| `auto` | Automatische Dimensionierung |
| `0` | Globalen Cache deaktivieren |
| `1` | 1 MiB |
| `2` | 2 MiB |
| `4` | 4 MiB |
| `8` | 8 MiB |
| `16` | 16 MiB |

Für die automatische Konfiguration genügt:

```bash
unset REDE_DISKCACHE_MIB
```

Die Einstellung wird beim Build übernommen. Die tatsächliche Belegung des Cache-Speichers erfolgt dagegen dynamisch zur Laufzeit.

#### 7. Disk-Cache-Statistik

Der Kernel gibt beim Start Informationen über den initialisierten Cache über den Debug-Port `0xE9` aus.

Beispielsweise:

```text
DISKCACHE291 READY: LIMIT 8192 KiB, CLEAN PAGES, WRITE THROUGH
```

Intern werden folgende Statistiken geführt:

| Statistik | Bedeutung |
|---|---|
| Hits | Erfolgreiche Cache-Treffer |
| Misses | Nicht vorhandene Datenblöcke |
| Evictions | Verdrängte Cache-Einträge |
| Invalidated | Invalidierte Cache-Einträge |
| Resident KiB | Aktuell belegter Speicher |
| Peak KiB | Maximale bisherige Speicherbelegung |
| Pressure Reclaims | Freigaben bei Speichermangel |
| Bypasses | Datenträgerzugriffe ohne Cache |

Diese Informationen werden auch bei der regulären Shutdown-Vorbereitung protokolliert.

#### 8. Neue Kernel-Dateien

```text
src/
└── kernel/
    └── userland/
        ├── disk_cache291.c
        └── disk_cache291.h

test_project291.py
STORAGE291.md
```

Der Cache ist eine zentrale Kernelkomponente und wird nicht in jede PE32-Anwendung separat eingebunden.

Damit profitieren auch `DBASEC.EXE`, `DBRUN.EXE`, `DBASEW.EXE`, `DBIDE.EXE`, `PAINT.EXE` und die INT-21h-Dateioperationen von der Erweiterung.

#### 9. Testergebnisse

**27 von 27 Regressionstests bestanden**

| Prüfung | Ergebnis |
|---|---|
| Globaler ATA-Disk-Cache | OK |
| Globaler ISO9660-Disk-Cache | OK |
| LRU-Verdrängung | OK |
| Dynamische Speicherreservierung | OK |
| Automatische Freigabe bei Speichermangel | OK |
| Cache-Invalidierung beim Schreiben | OK |
| Schreib- und Flush-Fehler | OK |
| Trennung unterschiedlicher Datenträger | OK |
| FAT32 und FAT-Spiegelprüfung | OK |
| Registry-Speicherung | OK |
| INT 21h und PE32-EXEC | OK |
| Virtual Memory Manager | OK |
| Nativer Kernelbaustein kompiliert und gelinkt | OK |
| Supervisor mit 16 MiB Cache und RDP 16 | OK, mit PE-Testkatalog |
| ZIP-Integritätsprüfung | OK |
| Vollständiger ISO-Build und QEMU-Test | Ausstehend |

#### 10. Weitere Performance-Erweiterungen

| Erweiterung | Status |
|---|---|
| FAT32-Sektor-Cache | Implementiert |
| Multi-Sector-I/O | Implementiert |
| Zusammenhängende Cluster | Implementiert |
| Mount-Cache | Implementiert |
| Globaler Disk-Cache | Implementiert |
| Dynamische Cache-Speicherverwaltung | Implementiert |
| Read-Ahead-Cache | Offen |
| Write-Back-Cache | Offen |
| IDE Bus-Master DMA | Offen |
| AHCI-DMA für Festplatten | Offen |
| Asynchrones Disk-I/O | Offen |
| I/O-Scheduler | Offen |
| Disk-Cache-Statistikfenster | Offen |
| Cache-Konfiguration über Registry | Offen |

Als nächsten Schritt würde ich einen **adaptiven Read-Ahead-Cache** implementieren. Damit könnte der Kernel bei sequentiellen Dateizugriffen die nächsten Datenblöcke bereits vor dem eigentlichen Leseaufruf in den globalen Cache übernehmen.

Der aktuelle Cache unterstützt das feste IDE-Laufwerk C: und das eingebundene ISO9660-Laufwerk D:. USB-Wechseldatenträger werden vorerst nicht global gecacht. Auch ein verzögertes Schreiben wurde aus Gründen der Datenträgersicherheit noch nicht aktiviert.

Mangels NASM, QEMU und xorriso konnte hier kein vollständiger bootfähiger Build überprüft werden.

**Project 291 ist der neue Entwicklungsstand.** 16 bestehende Dateien wurden geändert und sechs hinzugefügt. Die übrigen 1.081 Archiveinträge sind gegenüber Project 290 bytegenau unverändert geblieben.

---

*Ende der archivierten Antworten vor dem Auftrag zur Erstellung dieses Sitzungsprotokolls.*
