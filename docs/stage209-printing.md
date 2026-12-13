# Stage 209 - automatic printing and shared settings

Based on Stage 207 (no separate Stage 208 input). The native Windows host
bridge uses Python standard-library ctypes and Windows GDI/Winspool, not
pywin32. A native Windows Python installation and the installed Microsoft Print
to PDF driver are required. No pip package is needed.

## Windows host

In PowerShell, from the project directory, set a private token (16-64 ASCII
letters/digits/underscore/hyphen). Generate it once, store it securely, and
reuse it on subsequent starts. Configure the same value in the guest.

```powershell
$env:REDE_PRINT_TOKEN = (py -3.14 -c "import secrets; print(secrets.token_hex(16))")
$env:REDE_PRINT_TOKEN
py -3.14 tools\printserver209.py --queue "office=Microsoft Print to PDF" --archive ".\printouts"
```

This produces PDFs only. To archive PDFs and also print on the Windows default
physical printer, stop the first server and start:

```powershell
$printer = py -3.14 tools\printserver209.py --default-printer
py -3.14 tools\printserver209.py --queue "office=$printer" --archive ".\printouts"
```

The original tools/printserver202.py entry point also works. A Windows share
can be selected with `--queue "office=\\SERVER\PRINTER"`, provided it is
accessible to the Windows process. The PDF queue must be installed; override
its name with --pdf-printer if necessary. Only start one server for a database.
The default listener is 127.0.0.1:9200 (QEMU user networking host 10.0.2.2).
Keep the listener local: authentication is not TLS.

TEXT jobs are stored in SQLite on receipt, then the background worker renders
using GDI and archives via the PDF driver with an absolute DOCINFO output
filename. No Save As dialog or per-job confirmation is invoked by this
application. Names use local Windows reception time, e.g.
`printouts/2026-12-10_18_54_12_test.pdf`. Same-second collisions use a
`job-ID` subdirectory with the same basename. Physical printing follows
successful PDF creation; PDF-only queues do not print the same job twice.
RAW bridge jobs are archived as .prn (not falsely labeled PDF). RAW/LPR direct
printing does not go through the host bridge. Drivers that display their own
UI cannot be guaranteed unattended; known file/interactive ports are rejected.
Uncertain jobs are not retried blindly. `--list` reports host queue states.

## Guest

Open Print Manager in the graphical Start menu (F2 for Settings) or the dBASE
`=` menu (Print Manager). Enter Server 10.0.2.2, Port 9200, Queue office,
and the same token; save the settings (F10 or Enter in the text UI).
Both use the same persistent registry printing sub-hive C:\WIN32\PRINT.R32,
with two CRC-checked slots; values are mirrored into the live CM registry
under HKEY_CURRENT_USER\SOFTWARE (PrintServer, PrintPort, PrintQueue,
PrintToken). The token is masked in UI, not encrypted on disk. C: must be
mounted and writable; this stage does not repair FAT mirror corruption.

File -> Print / Ctrl+P in dBASE sends the current editor contents, including
unsaved edits, via WINSPOOL and SPOOLSV AUTO. No token prompt occurs. Without
valid configuration or a successful write, report an error rather than prompt.
The console can show transfer status. Local spool files remain for recovery,
even after acknowledgement; do not resend acknowledged jobs blindly.
For manual transfer: `SPOOLSV AUTO C:\SPOOL\P0000001.TXT` (use actual filename).
`PRINT AUTO file` also uses the configured host. The dBASE PRINTER and
SET PRINTER facilities still produce local spool files; the guest has no
continuous background spool scanner. GUI Print Manager lists and deletes
local jobs; text Print Manager lists local jobs and edits settings. The
Windows worker processes received jobs automatically.

## Validation

Nine tests from test_stage209 and test_stage207 pass, plus the registry
viewer regression. PE32 build and native 32-bit supervisor link pass (RWX
segment warning). Host PDF tests use a simulated printer, not a real Windows
GDI driver. No NASM/QEMU ISO boot or physical print was verified here.
