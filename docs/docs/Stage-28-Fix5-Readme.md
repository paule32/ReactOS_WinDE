# Stage 28 Fix 5: Native Font-Auswahl und Verwaltung

Basis: Stage 28 Fix 4 Kernel. Build: `python build.py --stage 28 --native` und `python build_iso.py --stage 28`.

F öffnet den Font Viewer im ersten Fensterslot und zeigt TTF-Dateien aus dem FAT32-Hauptverzeichnis. OPEN FONT öffnet diese Liste erneut. FONTS (L) zeigt installierte Schriften aus FONTS. Eine Liste hat bis zu zehn Einträge; Auswahl per Klick oder 0–9, P/N wechseln die Seite. Nach Auswahl rendert der native Rasterizer den Beispieltext in sechs Größen. INSTALL (I) kopiert eine ausgewählte Quelldatei unter ihrem 8.3-Namen nach FONTS; vorhandene Dateien werden nicht überschrieben. Das Verzeichnis ist der persistente Font-Katalog; keine separate Registrierung jedes Fonts in der RAM-Registry. CLOSE/Esc beendet die Vorschau. Die bisherige SYSTEM.TTF-API bleibt für Kompatibilität bestehen.

Der Dateiauswahldialog ist eine Ansicht innerhalb des Viewers, kein allgemeiner modaler Dialog. Nur das Hauptverzeichnis und FONTS werden angeboten; keine VFAT-Langnamen, keine rekursive Navigation, keine Deinstallation oder globale Auswahl der Systemschrift. Zusammengesetzte Glyphen und Hinting fehlen weiterhin.

Native API: bisherige Tabelle unverändert, zusätzliche Zeiger bei +28 (list), +32 (name), +36 (select), +40 (install_selected). `fat_enum` liefert 1 für Eintrag, 0 für Ende und -1 bei Fehler. Der Hosttest prüft zwei echte TTF-Dateien, Installation, Duplikatabweisung, Remount, erneute Auswahl und RGB565-Ausgabe. NASM/QEMU-Gasttest nicht durchgeführt.
