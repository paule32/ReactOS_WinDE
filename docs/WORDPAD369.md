# WordPad in ReactOS DE Stage 321

**File → Open** zeigt `.DOC`, `.RTF` und `.DOCX` an. Für eine neue
DOCX-Datei unter **File → Save As** den Namen mit `.docx` eingeben.
Bei einem geöffneten DOCX ergänzt der Dialog diese Endung, wenn der neue
Name keine Endung enthält. Auf FAT speichert WordPad echte lange
Dateinamen mit bis zu 63 UTF-8-Bytes pro DOCX-Dateiname. Die übergeordneten
Verzeichnisse verwenden weiterhin die gepackten 8.3-Namen des Systems.

Die vorhandenen Menüs **Font**, **Size** und **Align** gelten für DOCX
genauso wie für RTF. Schriftartnamen, Schriftgrößen in Halbpunkt-Schritten
und die vier Absatzausrichtungen bleiben bei der Konvertierung erhalten.
Der Import berücksichtigt einfache vererbte Formatvorlagen und
Schriftnamen aus Office-Designs. Schriftfamilien außerhalb der drei
Vorschaufamilien werden im Editor durch eine passende Rasterfamilie
dargestellt. In der Datei bleibt der Schrifttyp erhalten.

DOCX übernimmt den Haupttext einschließlich Unicode, weicher Umbrüche,
Tabulatoren und direkter Zeichenformatierung. Der Export baut daraus
ein neues Dokument. Bilder, Kopf- und Fußzeilen, eingebettete Objekte
und komplexes Layout werden dabei ausgelassen. Kennwortgeschützte
Dokumente werden abgewiesen. Die Datei und der importierte UTF-8-Text
sind jeweils auf 8 MiB begrenzt.

Der Editor speichert auf FAT mit demselben geprüften Dateiaustausch wie
bei DOC und RTF. Beim ersten Speichern nach einem Import fragt er
weiterhin nach dem Ziel, damit das Original bei eingeschränkter
Konvertierung erhalten werden kann.

```text
python build.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma
python build_iso.py --stage 30
python -m unittest tests.test_project369 tests.test_project368 tests.test_project367 tests.test_editor159
```

Der vollständige ISO-Build nutzt wie Stage 320 die Start-Icons, die
Amiga-Bootgrafik und das C64-Zeichen-ROM aus dem vorhandenen Projektordner.
