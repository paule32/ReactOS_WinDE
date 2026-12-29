# Stage 331 – Gemeinsame USER32-Steuerelemente im Registry Editor

Basis ist Stage 330 Fix 2 mit der IDE-Korrektur und dem erweiterten BIOS-Ladebereich.

`REGEDIT.EXE` erzeugt das Kontextmenü über `USER32.DLL!CreateMenu`. Die DLL übernimmt die Darstellung und die Bedienung von Hauptmenü, Kontextmenü, Baumansicht, Werteliste, Scrollleisten und Splitter. Die Anwendung liefert sichtbare Zeilen und führt Registry-Aktionen nach Empfang der Nachrichten `WM_COMMAND` und `WM_NOTIFY` aus. Die vorhandenen Bearbeitungs-, Such- und Dateidialoge verwenden weiterhin die gemeinsame Dialogimplementierung.

USER32 zeichnet in ein GDI-Bitmap und aktualisiert im persistenten RGB565-Puffer nur den beschädigten Bereich. Der Desktop übernimmt dieselben Dirty Rectangles für die Ausgabe. Die Ausgabe verwendet zwei Puffer.

Der Quellcode wird mit der bestehenden Toolchain gebaut.

```sh
python build_iso.py --stage 30 --rebuild --pack-pe --rdp 16 --pack-kernel lzma --pack-native lzma
```

## Stage 332 – Untermenüs nebeneinander

USER32 hält beim Öffnen eines Untermenüs die übergeordneten Menüs sichtbar. Ein Pfeil am rechten Rand weist auf das Untermenü hin. Die DLL bevorzugt die rechte Seite und verwendet die linke, wenn dort mehr Platz für das Untermenü verfügbar ist. Die Position und Größe werden an der verfügbaren Zeichenfläche des Fensters ausgerichtet.

Die gemeinsamen Menüs zeichnen in den vorhandenen Doppelpuffer. Öffnen und Schließen eines Untermenüs aktualisieren dessen Rechteck. Die Auswahlmarkierung aktualisiert die betroffenen Menüzeilen. Pfeil links und Escape schließen jeweils die aktuelle Untermenüebene.

## Stage 333 – Kontextmenüs auf dem Desktop

Der Registry Editor meldet USER32 die Position seiner Clientfläche und die sichtbare Desktop-Arbeitsfläche oberhalb der Taskleiste. USER32 platziert Kontextmenüs und Untermenüs innerhalb dieser Arbeitsfläche. Sie dürfen dabei über die Fensterkanten hinausragen. Ein Rechtsklick auf den sichtbaren Teil eines dahinterliegenden Registry Editors öffnet sein Kontextmenü, ohne dessen Fenster nach vorn zu holen.

Die Menüs werden in eigenen GDI-Bitmaps gezeichnet. Der Compositor hält den fertig zusammengesetzten Desktop als Hintergrund vor und legt die RGB565-Menüflächen erst bei der Ausgabe darüber. Das Schließen eines Menüs gibt die betroffenen Rechtecke aus diesem Hintergrund wieder frei, auch wenn zur selben Zeit ein darunterliegendes Fenster neu zeichnet.

Kontextmenüs verwenden Arial Regular 11 pt bei 96 DPI. Der ISO-Build erzeugt dafür `ui11.a8` aus `arial.ttf`, das wie die vorhandene 10-pt-Schrift aus `REDE_FONT_DIR` beziehungsweise dem Windows-Fonts-Ordner bezogen wird. Ist Arial beim Build nicht vorhanden, greift die vorhandene Ersatzdarstellung.
