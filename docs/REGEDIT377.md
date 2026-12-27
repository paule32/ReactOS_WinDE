# Stage 327 – Kontextmenüs im Registry Editor

Stage 327 basiert auf Stage 326. Im Schlüsselbaum öffnet ein Rechtsklick
das Menü **Neuer Schlüssel**, **Umbenennen** und **Löschen**. In der
Werteliste bietet das Untermenü **Neu** die drei Wertetypen **REG_SZ**,
**REG_BINARY** und **REG_DWORD**. Der Rechtsklick in den leeren Bereich
der Werteliste öffnet ebenfalls **Neu** für den aktuellen Schlüssel.

Neue Werte beginnen mit einer leeren Zeichenkette, einer leeren Bytefolge
oder der Zahl null. Ihr Inhalt lässt sich anschließend per Doppelklick
bearbeiten. Beim Umbenennen bleiben Typ und Inhalt erhalten.
Ein gesetzter **(Standard)**-Wert lässt sich löschen und erscheint
anschließend als **(not set)**.

**Löschen** verlangt eine Bestätigung. Bei einem Schlüssel umfasst sie
auch seine Unterschlüssel und Werte. Systemwurzeln und der Druck-Token
sind geschützt. Schlüssel- und Wertnamen werden innerhalb
ihres jeweiligen Bereichs ohne Beachtung der Groß- und Kleinschreibung
auf Duplikate geprüft. Die vorhandene Registry kann bis zu 32 Werte und
32 Schlüssel-IDs verwalten. Schlüssel-IDs werden fortlaufend vergeben.

Der Registry Editor schreibt Änderungen in die Hive-Dateien des Gasts.
Die Host-Tests prüfen die Menüs, die Operationen nach einem FAT32-Remount
sowie das Verhalten bei Namenskonflikten und Schreibfehlern.
