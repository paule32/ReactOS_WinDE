# ReactOS DE Stage 321 Fix 2

## FTP-Upload

Der Server sammelt eingehende Daten in 32-KiB-Blöcken. Die FAT32-Erweiterung schreibt Nutzdaten direkt in die neuen Sektoren und füllt nur den ungenutzten Rest mit Nullen. Der Server bestätigt `226 Transfer complete`, nachdem die temporäre Datei unter dem Zielnamen veröffentlicht wurde.

Der RTL8139-Empfangsring fasst 32 KiB. Das TCP-Empfangsfenster nimmt vier volle Segmente auf. Bei einer längeren ATA-Wartezeit kann der Desktop reine Mausbewegungen anzeigen. Tastendrücke bleiben in der Eingabewarteschlange und werden zwischen den Arbeitsschritten verarbeitet.

## Starten

Binde `ReactOS_DE_Stage321_Fix2.iso` in QEMU als Start-CD ein und starte die VM mit dem bisherigen Festplattenimage. Starte den FTP-Dienst im DOS Prompt wie gewohnt. `FTPSRV STATUS` muss `FTP Stage 321 Fix 2` anzeigen. Während einer Übertragung zeigt `Largest upload received (bytes)`, wie viele Bytes der Server für den größten aktiven Upload entgegengenommen hat.

## Eigener Build

Der Ordner `reactos-de` im ZIP enthält die geänderten Dateien für Stage 321. Übernimm sie in den Quellbaum und erstelle das ISO mit deinen bisherigen Optionen neu. Der technische Boot-Stage-Parameter bleibt `--stage 30`.

## Prüfung

In QEMU wurden mit `curl` 5.037.056 Byte in 12,6 Sekunden übertragen. Das Gastlaufwerk war auf 700 I/O-Operationen pro Sekunde gedrosselt. Die Datei stimmte bytegenau mit der Vorlage überein. In einem zweiten Lauf zeigten sich Mausbewegung und Tastatureingabe bereits in einer Bildschirmaufnahme rund 250 Millisekunden später, während der Upload noch lief. 87 automatisierte Tests bestanden.
