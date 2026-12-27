# Stage 328 – Registry-Import und -Export

Stage 328 basiert auf Stage 327. Das Menü **File** im Registry Editor
enthält **Import .reg**, **Export All** und **Export Selected Branch**.
Der Zweigexport speichert den ausgewählten Schlüssel, auch leere
Unterschlüssel und die Werte darunter. Im Export stehen die vollständigen
Schlüsselpfade, sodass der Import fehlende Elternschlüssel anlegen kann.

Der Export verwendet **Windows Registry Editor Version 5.00** mit
UTF‑16LE und BOM. Der Import akzeptiert dieses Format und **REGEDIT4**.
Er unterstützt Standardwerte, die Typen REG_SZ, REG_BINARY, REG_DWORD
und REG_MULTI_SZ sowie die .reg-Syntax zum Löschen von Schlüsseln oder
Werten. Der Dialog fragt vor dem Import nach einer Bestätigung.
Ein Syntaxfehler meldet die Zeile und verwirft den gesamten Import.

Die Registry verwendet ASCII-Schlüsselnamen und ASCII-Wertnamen.
Importdateien dürfen bis zu 128 KiB groß sein. Die Kapazität des
CM-Speichers beträgt 32 Schlüssel-IDs, 32 Werte und 64 Datenbytes pro
Wert. Der geschützte Druck-Token wird beim Export ausgelassen.
Eine synthetische Registry-Wurzel mit eigenen Werten erscheint im
Zweigkopf `[\]`. Dieser Kopf gehört zum ReactOS-DE-Format und die
regulären HKEY-Zweigköpfe verwenden das .reg-Format.

Die Host-Tests prüfen die Menübefehle und die Dateidialoge sowie den
Export, Import und Wiederanlauf auf einem neu eingehängten FAT32-Volume.
