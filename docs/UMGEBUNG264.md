# Projekt 264 – Vordefinierte dBASE-Makros

| Umgebung | Interpreter | Vordefiniert | Standardmäßig undefiniert |
| --- | --- | --- | --- |
| ReactOS DE GUI | DBASEW.EXE | WIN32 = 1 | DOS32 |
| dBASE-Textumgebung | DBASEC.EXE | DOS32 = 1 | WIN32 |

Der Präprozessor unterscheidet bei Makronamen keine Groß- und Kleinschreibung. Das aktive Umgebungsmakro ist wie __LINE__ fest eingebaut. Ein eigenes #define ist überflüssig. Ein früheres #define oder #undef für das aktive Makro bitte entfernen. Zeichenketten und Kommentare bleiben unverändert.

## Beispiel

```prg
#ifdef DOS32
    ? "dBASE Text"
#else
    ? "ReactOS DE GUI"
#endif

#ifdef WIN32
    ? "WIN32"
#else
    ? "DOS32"
#endif
```

Der vollständige Quelltext steht in examples/env264/TARGET.PRG. Dieselbe Datei in beiden Umgebungen mit F2 ausführen. Die GUI gibt ReactOS DE GUI und WIN32 aus. Die Textumgebung gibt dBASE Text und DOS32 aus.

Auch #ifndef, #if defined(WIN32) und #if DOS32 == 1 werden unterstützt. Eingebundene Dateien und mit DO ausgeführte Programme verwenden das Makro des ausführenden Interpreters. Das gilt auch für RunScript in der Textumgebung.

## Build und Test

Basis ist Project 263. Bei einer frischen Installation wie bisher das Ressourcenarchiv aus Stage 243 in denselben übergeordneten Ordner entpacken. Beide Interpreter im Ordner reactos-de neu bauen.

```sh
python build.py --stage 30 --native --pack-pe
python build_iso.py --stage 30
```

Automatisierte Integrationstests unter Linux mit GCC und Clang ausführen.

```sh
python -m unittest -v tests.test_stage264 tests.test_stage218 tests.test_stage248 tests.test_stage262 tests.test_stage263 tests.test_stage240
```
