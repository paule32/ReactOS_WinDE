# Stage 114 - dBASE file dialogs and DNS settings

Authoritative source base: ReactOS_WinDE_stage113.zip.

## Open and save dialogs

`src/native/textui/open_dialog.inc` retains the existing shared open/save dialog,
including C:, D:, E: selection, TXT/DBF handling, read-only media checks,
folder creation and overwrite confirmation. The bottom OK, Cancel and Help
buttons and their hitboxes move up exactly one character row (21 -> 20 for
the default window). Create Folder retains its existing row. Buttons use a
VGA green background (0x20; selected 0x2f), with the original half-cell
shadow and horizontally offset pressed state. Drive selectors are green too.

Both columns have ten visible rows, thirty character cells, independent
vertical/horizontal offsets, arrow ends and draggable single-cell thumbs.
Clicks on tracks seek to a position; mouse wheel scrolls the column below
it. Focused lists support Up/Down, Page Up/Down, Home/End and Left/Right.
Changing directory, drive, or refreshing resets offsets. Scrolling does not
activate a directory or replace the selected filename. CD display names are
measured after conversion to VGA display characters, while selection continues
to use the original CD name. The existing FAT driver still provides only 8.3
names; disabled horizontal bars are intentional for such names. No VFAT LFN
filesystem implementation is included.

`[x]` in the upper-left title bar closes open/save dialogs and the overwrite
confirmation without accepting. The help viewer (`help.inc`, `textui.c`)
gets its own `[x]` capture target, distinct from the existing Close button,
with normal press/release cancellation. Window moving, help links and scroll
handling are retained.

## Settings > DNS settings

The normal Ring-3 dBASE shell has a new Settings menu (after Help), with DNS
settings. If the DOS prompt is open, EXIT returns to the main dBASE menu.
The dialog reads the selected adapter's effective primary and secondary DNS
addresses through the existing Stage-113 `N113_DNS_CONTROL` syscall.

- Tab/Up/Down or mouse selects a field or button; Del clears a field,
  Backspace removes the last character, Enter applies or activates the
  focused button. Escape, Close or [x] discards unapplied input.
- Apply validates dotted-decimal IPv4, rejects duplicate servers, allows an
  empty secondary, and calls DNS_CONTROL with handle 3. Kernel rejection
  or missing ABI acknowledgement is reported rather than shown as success.
- Use DHCP resets the resolver override to the adapter's default DNS values
  (does not change IP configuration). Successful updates use the existing
  kernel service which also clears the DNS cache.
- Example: primary 192.168.10.1 (FRITZ!Box), secondary 8.8.8.8; neither is
  forced automatically. Existing IPCONFIG /DNS commands remain available.
- Configuration is per selected adapter and volatile, not saved in Registry.
  This dialog does not itself fix an unreachable DNS server or guarantee
  external DNS responses. Recovery/legacy UI has the file-dialog changes
  but not the Ring-3 DNS settings menu.

## Build and verification

The old recovery UI is close to its fixed 64 KiB code limit. The text UI
build now uses -Oz and per-function/data sections with linker garbage
collection, retaining the existing entry-point table and memory assertions.
Use GCC 12+ or Clang. No boot address or memory bounds are relaxed.

Build normal shell and kernel as before:

```
python build.py --stage 30 --native
python build_iso.py --stage 30 --output dist/reactos-de-stage114.iso
```

Stage 114 is the development version, 30 remains the boot-layout parameter.
No QEMU/ISO boot was performed in this environment (NASM, QEMU, xorriso absent).
See STAGE114_TEST_RESULTS.txt for real host-test and compilation results.
