# Stage 185 - Quellcodeformatierung

Reine Formatierung auf Basis von Stage 185; die Release-Kennung bleibt unveraendert.

- 450 Quellcodedateien geprueft (.c, .h, .inc, .asm, .S).
- C und Header: vier Leerzeichen, Allman-Klammern, Zielbreite 100 Zeichen; Include-Reihenfolge und Praeprozessorzeilen unveraendert.
- Assembler: konservative Formatierung, Labels und Leerzeilen; vorhandene Makros und Anweisungsreihenfolge erhalten.
- Fuenf automatisch erzeugte Header/Includes und ein generierter Test-Assembler bleiben unveraendert.
- 380 Quellcodedateien geaendert, sechs Python-Quelltexttests auf whitespace-tolerante Pruefungen angepasst.
- Tokenvergleich fuer C und Vergleich der nichtleeren Assemblerzeilen (ohne aeussere Leerzeichen).
- 36 gezielte Host-Regressionstests bestanden.
- Clang i386 Native-Build mit identischer Binardatei: 95.004 Bytes Image, 178.456 Bytes BSS.
- Vollstaendiger NASM-/ISO-/QEMU-Build nicht ausgefuehrt (Werkzeuge fehlen).

Die Formatierung ist keine neue Funktionsversion.
