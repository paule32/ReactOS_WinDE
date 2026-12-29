# Stage 336

## D64-Dateien per BASIC ändern

Ein D64-Image auf dem eingebundenen FAT32-Datenträger auswählen, den Befehlskanal 15 öffnen und den neuen Namen links vom Gleichheitszeichen angeben.

~~~basic
OPEN 15,8,15,"C:\C64\D64_0002.D64":CLOSE 15
OPEN 15,8,15
PRINT#15,"R0:NEU=ALT"
CLOSE 15
LOAD "$",8
LIST
~~~

Zum Löschen des PRG `NEU` den Befehl `S0:NEU` senden. Die Kurzform über `OPEN` ist ebenfalls möglich.

~~~basic
OPEN 15,8,15,"S0:NEU":CLOSE 15
LOAD "$",8
LIST
~~~

Die Befehle bearbeiten jeweils eine geschlossene PRG-Datei mit ihrem genauen Namen. Namen mit Platzhaltern, gesperrte PRGs und beim Umbenennen belegte Zielnamen werden abgewiesen. Das Löschen gibt die Datenblöcke in der BAM frei. Vorher prüft es die Blockkette und den Zugriff anderer Dateien auf diese Blöcke. Der FAT32-Datenträger braucht freien Platz für eine zweite Clusterkette in der Größe des D64-Images. Seit Fix 3 wird dafür keine benannte Hilfsdatei angelegt.

## Desktopmuster

Im Tab **Background** ein Muster bearbeiten, mit **Use Pattern** auswählen und mit **Apply** übernehmen. Der 16×16-Pixel-Raster und der Aktivzustand werden als `REG_BINARY`-Wert `Pattern` unter `HKEY_CURRENT_USER\Control Panel\Desktop` gespeichert. Nach einem Neustart wird ein aktives Muster wieder angezeigt. Bei Auswahl eines anderen Hintergrunds bleibt das Muster im Editor verfügbar. Dafür wird ein beschreibbarer FAT32-Datenträger mit der System-Registry benötigt.

## Win32-Registry für PE32-Programme

`KERNEL32.DLL` exportiert `LoadLibraryA`, `GetProcAddress` und `FreeLibrary`. Ein buildgebundenes PE32-Programm kann `LoadLibraryA("ADVAPI32.DLL")` aufrufen und über `GetProcAddress` die folgenden Funktionen beziehen.

- `RegOpenKeyExA` und `RegCreateKeyExA`
- `RegQueryValueExA` und `RegSetValueExA`
- `RegCloseKey`

Die Signaturen für dieses Projekt stehen in `src/userland/advapi32/advapi32.h`. Die Schnittstelle unterstützt `HKEY_CURRENT_USER` für Lese- und Schreibzugriffe und `HKEY_LOCAL_MACHINE` für Lesezugriffe. Sie verarbeitet `REG_SZ`, `REG_BINARY`, `REG_DWORD` und `REG_MULTI_SZ`, einschließlich unbenannter Standardwerte und Abfrage der erforderlichen Puffergröße. Die vorhandene Registry begrenzt Werte auf 64 Byte, Namen auf 31 Zeichen pro Komponente und den gesamten Hive auf 32 Schlüssel und 32 Werte. Neue Schlüssel sind dauerhaft. Registry-Handles mit `RegCloseKey` schließen, bevor die DLL freigegeben wird.
