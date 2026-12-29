# ReactOS DE

Neue PE32-Programme mit grafischer Oberfläche verwenden die gemeinsame `USER32.DLL` des Projekts. Sie erstellen ihre Menüs und Steuerelemente über deren APIs und hinterlegen ihre jeweiligen Aktionen in den Befehls- und Benachrichtigungshandlern des Programms. Der Registry Editor verwendet `CreateMenu` auch für das Kontextmenü.

Ergänze benötigte Standardsteuerelemente und ihr Verhalten zentral in `src/userland/user32`. Verwende für die Ausgabe den gepufferten Zeichenpfad mit Dirty Rectangles. Programmspezifisch gezeichnete Steuerelemente sind einer späteren Erweiterung vorbehalten.

Projektbezogene Markdown-Dateien liegen in `docs/`. Python-Testmodule mit dem Namensmuster `test_*.py` liegen in `tests/`.
