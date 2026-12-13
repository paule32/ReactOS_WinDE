# Stage 228 - controlled power off in GUI and dBASE

Basis: Stage 227. Internal release: REACTOS DE STAGE 228.

## User interface

The movable graphical Shut Down dialog now contains the three existing
navigation buttons, an extra 24-pixel gap (one button height), Power Off,
and Cancel. Cancel is selected initially. Existing press/cancel/release and
keyboard navigation rules are retained. The dBASE `= / Display Settings`
submenu has `Power Off ...` below `Start GUI Desktop`, independent of the
availability of a graphics adapter. This opens a movable Yes/No confirmation
(default No). On confirmation, the existing safe editor-save path saves all
modified named documents before closing any editor. Unnamed/read-only
files require Save As; select Power Off again after saving. Other active
applications, FTP, paging and formatting may block shutdown. GUI programs
must be closed normally before attempting Power Off.

## Kernel path

Both interfaces enqueue target 5 for the serialized kernel idle loop. The
supervisor validates that no child operation is active, and accepts only the
known enabled QEMU/SeaBIOS PIIX4 or ICH9 ACPI PM I/O BAR (0x600 or 0xb000).
The existing native CM save runs when the native registry is mounted. The
supervisor commits and reads back both unified registry files on C:, preserving
all existing registry values and the large independent FTP record. One damaged
copy is repaired; two invalid existing CM copies, I/O errors, locked/read-only
storage or failed writes prevent shutdown. ATA FLUSH CACHE is issued; the
optional USB storage backend is synchronized and stopped before proceeding.
Only then does the kernel request ACPI S5 via the validated PM1 control port.
No host command, reset or debug-exit port is used. With normal QEMU shutdown
handling, S5 exits the emulator; `-no-shutdown` or custom shutdown actions can
prevent this. A failed request returns to the originating UI with an error.
This is not a general ACPI AML interpreter or physical-PC shutdown driver.

Registry sync covers settings already represented in the existing registry
(e.g. print, display, FTP and native CM values). This stage does not invent
persistence for previously volatile settings (e.g. live IPv4/DNS configuration).
A writable mounted/formatted C: is required; failure does not force power-off.

## Validation

- `python -m unittest test_stage221 test_desktop141 test_stage214.Stage214.test_unified_registry -v`: four tests pass (GUI modal assembly translated into GNU syntax, simulated PCI/ACPI and storage preparation, real dBASE UI and FAT mock in all seven modes, registry redundancy and write failures).
- `python tools/build_boot_userland50.py --shell --base 0x120000`: successfully compiled PE32 application set and linked i386 supervisor (141097 bytes at test base; actual NASM kernel base is determined by the full build). Existing RWX linker warning remains.
- `python build.py --strict-sources --audit-sources`: no manifest errors, unregistered or missing inventory sources.
- NASM, QEMU and xorriso are not available in this environment. No complete NASM kernel/ISO build, real ACPI S5 VM exit or graphical guest runtime has been verified.
