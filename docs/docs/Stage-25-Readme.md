---
layout: default
title: Stage 25 – Grafik und GDI-Grundlagen
---
# Stage 25 – Grafik und GDI-Grundlagen

Basis: Stage 24 einschließlich Stage 23 Fix 1. Das 40-KiB-Kernelbudget und die FAT12-Sektorposition LBA 97 bleiben unverändert. Stage 1–24 bleiben als Buildziele erhalten.

![Grafikarchitektur](images/stage25-gfx.svg)

Der Kernel verwendet den bereits vom BIOS-Bootloader geprüften VESA-Modus 0x114 (800 × 600, RGB565). Alle Adressen werden mit dem tatsächlichen Pitch aus BootInfo berechnet. Textmodus bleibt verfügbar. Die Grafikfunktionen sind private Kernelroutinen, keine Windows-GDI32-Exporte.

| Routine | Register / Verhalten |
| --- | --- |
| `gfx_setpixel` | EAX=x, EBX=y, DX=RGB565; ungültige Koordinaten ignorieren |
| `gfx_getpixel` | EAX=x, EBX=y; EAX=Farbe, CF bei ungültiger Position |
| `gfx_fillrect` | EAX=x, EBX=y, ECX=Breite, ESI=Höhe, DX=Farbe; unsigned Größen, rechts/unten begrenzt, negative Ursprünge abgewiesen |
| `gfx_rectangle` | Wie fillrect, Umriss muss vollständig passen |
| `gfx_line` | EAX=x0, EBX=y0, ECX=x1, ESI=y1, DX=Farbe; Bresenham, beide Endpunkte müssen passen |
| `gfx_bitblt` | EAX=x, EBX=y, ECX=Breite, ESI=Höhe, EBP=gepackte RGB565-Quelle; keine Überlappung, Ziel muss passen |
| `gfx_textout` | EAX=x, EBX=y, ESI=ASCII-Zeiger, DX=Farbe; 5×7 Testfont A–Z, 0–9, !; maximal 128 Zeichen |
| `gfx_cursor_show/hide` | Softwarecursor 8×12 mit Hintergrundsicherung |
| `gfx_mouse_event` | EDI=PS/2-Ereignis aus Stage 24, Koordinatenbegrenzung |

Die Zeichenfunktionen außer getpixel erhalten die allgemeinen Register. Sie erwarten vertrauenswürdige Kernelpuffer. Der Softwarecursor wird ausschließlich im Idle-Consumer bewegt, nicht im IRQ-Handler. Beim späteren Zeichnen muss der Cursor zuerst verborgen werden, um alte Hintergrunddaten zu vermeiden. Kein Backbuffer, keine Hardwarebeschleunigung, kein GDI-Handle-Manager, kein User-Mode-Zugriff.

## Selbsttests

`GFX SELFTEST OK`: 8×8 RAM-Testfläche mit Pitch 20 statt 16, Pixelzugriffe und Grenzen, Füllrechteck, Linie, Umriss, Bitmapkopie und Testglyph. `GFX VESA OK`: tatsächliches Framebuffer-Readback und Cursor-Sicherung/Wiederherstellung, anschließend farbige Testszene. `GFX CURSOR MOVE OK`: Positionsänderung durch ein Mausereignis. Der QEMU-Test fordert diese Meldung im Grafikmodus nach der bereits vorhandenen Eingabeinjektion. Die Meldungen sind erwartete Ergebnisse; NASM und QEMU standen bei der Erstellung nicht zur Verfügung.

```bash
python build.py --stage 25
python build_iso.py --stage 25
python regression.py --stages 25 --qemu /ucrt64/bin/qemu-system-i386.exe
```

Stage 26: Window Manager und USER32-Vorstufe.
