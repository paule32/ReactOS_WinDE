# Stages 202-207: Printing
> Superseded for host setup and token handling by [Stage 209](stage209-printing.md).


The Stage 201 source tree is retained. Printing is implemented as cooperative
Ring-3 PE32 clients and a Windows Python host service, not a native Windows
SMB/RPC printer client. The host renders UTF-8 TEXT via Windows GDI/Consolas
10 pt; RAW is passed unchanged to a printer that understands its format.

## Windows host (QEMU user-mode networking)

Install pywin32 in the Python environment used to launch the server. In PowerShell:

```powershell
python -m pip install pywin32
python -c "import win32print; print(win32print.GetDefaultPrinter())"
$env:REDE_PRINT_TOKEN = (python -c "import secrets; print(secrets.token_hex(16))")
$env:REDE_PRINT_TOKEN
$printer = python -c "import win32print; print(win32print.GetDefaultPrinter())"
python tools/printserver202.py --queue "office=$printer"
```

The default listener is 127.0.0.1:9200. With ordinary QEMU user networking,
10.0.2.2 refers to the host loopback. Keep the listener local and the token
private. The protocol is authenticated but not encrypted; do not expose it to
untrusted networks. No host-forwarding rule is needed for a guest-to-host
connection. For other network layouts the console accepts another numeric IP;
the editor shortcut uses 10.0.2.2 and alias `office` by design. A Windows share
can be selected by supplying an installed/accessible Windows printer name
(including a UNC name accepted by Windows). The default printer may instead
be replaced by the desired printer name.

Host queue status: `python tools/printserver202.py --list` (same --db path).
`--cancel ID` cancels jobs still queued, `--purge` removes submitted/cancelled
records. `submitted` means Windows accepted the document, not physical print
completion. An uncertain job is never automatically resubmitted.

## dBASE editor

File -> Print or Ctrl+P takes the complete open document, including unsaved
changes. It does not change the editor, clipboard, or original file. EDIT.EXE
calls WINSPOOL.DRV and publishes a complete C:\SPOOL\Pnnnnnnn.TXT. It then
returns the job ID to SHELL32, which opens a console and starts SPOOLSV with
`BRIDGE 10.0.2.2 office C:\SPOOL\Pnnnnnnn.TXT`. Enter the token at the masked
prompt. The host queues and prints the job. A writable, mounted C: is required;
empty or >1 MiB documents are rejected. Local spool files are retained even on
host acknowledgement, for manual cleanup/recovery; do not blindly resend an
uncertain job. The print console can be closed after acknowledgement. No
separate native print dialog or stored credentials are provided yet.

## Console and API

```
PRINT BRIDGE 10.0.2.2 office C:\TEST.TXT
PRINT BRIDGERAW 10.0.2.2 office C:\TEST.PRN
PRINT RAW 192.168.1.50 C:\TEST.PRN
PRINT LPR 192.168.1.50 lp C:\TEST.PRN
PRINTMGR LIST
SPOOLSV BRIDGE 10.0.2.2 office C:\SPOOL\P0000001.TXT
```

RAW uses TCP 9100, LPR TCP 515 (source port 721), bridge TCP 9200. The direct
RAW/LPR transport needs printer-ready data. Windows host has a persistent
SQLite queue with one worker; guest SPOOLSV is a manually invoked cooperative
sender, not a resident automatic service. PRINTMGR.EXE lists/deletes local
spool files; graphical Print Manager provides selection, refresh, paging and
confirmed deletion. It is not a full native Windows printer settings dialog.

WINSPOOL.DRV exports OpenPrinterA, ClosePrinter, StartDocPrinterA,
StartPagePrinter, WritePrinter, EndPagePrinter, EndDocPrinter and AbortPrinter.
Only local SPOOL is supported; datatype TEXT or RAW; no native W/RPC/Enum API.

```
LOCAL p
p = NEW PRINTER()
p.BeginDoc()
p.WriteLn("Hello from ReactOS DE")
p.EndDoc()
? p.JobId()
p.Free()

SET PRINTER TO "SPOOL"
SET PRINTER ON
? "Text"
?? " more text"
SET PRINTER OFF
```

Both dBASE forms produce a local spool file; send using SPOOLSV as above.

## Checks

`python -m unittest -v test_stage207` tests Windows bridge protocol and SQLite
queue using a mocked Windows submitter, catalog, guest transport with partial
TCP writes and mocked acknowledgements, dBASE printing, and the real dBASE
menu and shortcut path through SHELL32/EDIT/CONSOLE with a FAT32 test volume.
`python tools/build_shell54.py` builds all PE32 clients and DLLs. The actual
Windows driver, QEMU guest and physical print have not been tested here.
