# Fix 69: experimental integrated USB mass storage

Base: Stage 30 Fix 68. The default ISO kernel still uses the original HID
path. Enable the exclusive storage backend explicitly with:

```
python build.py --stage 30 --native --usb-storage
python build_iso.py --stage 30
```

This produces the normal ISO filename (save a copy of the previous ISO first).
The USB boot image generator enables the storage backend automatically:

```
python build_usb.py --stage 30 --output dist/reactos-de-stage30-usb69.img
```

The USB boot layout retains the BIOS EDD payload and the FAT32 MBR partition
from Fix 68. The kernel attempts to load the three PE files from the FAT32 root
of E: if their bytes match the built-in PE boot bundle; the existing ISO/bundle
fallback remains. This protects against loading an unrelated attached disk.

## Host controllers

The optional kernel backend attempts xHCI, EHCI, then UHCI. It handles a direct
root-attached BOT/SCSI device using 512-byte logical sectors, no hubs or UASP.
EHCI uses polled asynchronous QH/qTD transfers (high speed). xHCI uses command,
event and endpoint transfer rings, a DCBAA and device/input contexts, and
32-bit physical DMA addresses. It accepts standard full/high/SuperSpeed speed
IDs, one slot and up to 16 scratchpad pages. A non-storage device addressed
first by xHCI may prevent enumeration of a later storage device on that
controller. There is no multi-controller/device scheduler, EHCI split
transaction support, USB3 streams or SuperSpeedPlus support. Only one USB
volume (E:) is exposed. E: is visible in the PE shell even when unavailable.
The optional path does not start the existing UHCI HID backend; use PS/2
keyboard and mouse. Default builds still start the original HID backend.

The new EHCI/xHCI driver code and kernel linking are experimental. Descriptor
and ring construction have host tests, but no hardware or QEMU transfer has
been verified. A timeout that cannot prove DMA is halted retains the physical
pages and disables further use of that controller in the session.

## Drive E: and removable media

FAT32 superfloppy or a single primary FAT32 partition (MBR 0x0B/0x0C).
Open/Save dialogs expose C:, D:, E:. F5 or selecting E: mounts or refreshes
media, and new media starts at its root. TXT/DBF open, DBF design save, DBF edits
and folder creation use the selected volume. TXT save remains the old editor
limitation. C: is still the primary IDE slave; D: is read-only ISO9660.

In the console select `E:` before accessing it. Use `DIR`, `CD`, `TYPE`,
`ATTRIB`, `MKDIR`, `RMDIR`, `DEL`, and `ECHO hello > NEW.TXT`. `FORMAT E:` is
intentionally refused. Save and close open documents before `EJECT E:`.
A successful eject requires SYNCHRONIZE CACHE (unless write-protected) and a
quiescent controller. A controller refusing cache synchronization is not
reported as safely ejected. Surprise removal can still corrupt FAT32 data;
there is no transactional filesystem. Do not test with valuable data.

Disconnect is polled on shell events and before USB ABI operations. Reinsert
and explicitly select E: or use F5; automatic background mounting is not
implemented. Each attachment gets a new 16-bit nonzero generation; a stale
request or file handle is rejected, including when a new medium has the same
filename. No automatic replay of failed writes. Generations do not wrap:
restart after 65535 successful attachments. This mechanism covers USB-device
removal/replacement, not arbitrary undetectable media changes behind a bridge.

## KERNEL32 ABI

`RedeMountVolume(rede_request54*, char)` initializes a mount request and returns
capacity, cluster size, writability and media generation (flags high 16 bits).
`RedeEjectVolume(rede_request54*, char)` uses the generation from the supplied
request. `RedeFsCall`, `RedeReadFile`, `RedeWriteFile` keep their existing ABI
version/structure size. For removable paths prepend `E:` to the canonical
packed 8.3 FAT path, e.g. `E:DATA       /TEST    TXT`; for a root path use `E:`.
Keep the mount cookie in flags high 16 bits; ATTR uses only the existing low
bits. Legacy C: paths stay unprefixed. All physical I/O stays in kernel mode.
Unknown drive prefixes and USB FORMAT requests are rejected, never redirected
to the internal disk.

## Suggested QEMU tests (not executed here)

Use a new FAT32 test image and an optional copied C: disk. Do not attach real
physical disks. PS/2 keyboard and mouse must remain available.

```
qemu-system-i386 -m 128 -cdrom dist/reactos-de-stage30.iso -boot d \
  -device qemu-xhci,id=xhci -drive if=none,id=stick,format=raw,file=dist/reactos-de-stage30-usb69.img \
  -device usb-storage,bus=xhci.0,drive=stick -debugcon file:usb69.log \
  -global isa-debugcon.iobase=0xe9
```

For UHCI use `-usb` and omit `bus=xhci.0`. For EHCI, use
`-device usb-ehci,id=ehci` and `bus=ehci.0` instead. For BIOS USB boot omit the
CD and `-boot d`, and add `bootindex=1` to usb-storage (BIOS must support that
controller). Logs on successful enumeration would include `USB69 E: FAT32 READY`
(and `USB69 XHCI STORAGE READY` or `USB69 EHCI STORAGE READY` for those backends).
For USB boot, `USB69 SHELL FROM FAT32` indicates actual PE loading from E:.
These are expected messages, not measured QEMU results.

## Verification

75 targeted Python unittest cases passed; these include three new host tests
for controller data structures, the real FAT ABI with simulated USB disks,
and the real SHELL32 UI with mocked KERNEL32. One existing UTF-8 test was
reproduced failing on unchanged Fix 68: it assumed EOL markers enabled by
default. The test now verifies default-off and explicitly toggles F11; no
editor implementation was changed for that test.

Native GCC build passed; PE32 Clang/LLD-link build passed. Optional supervisor
module linked at 0x111180: GCC 61977 bytes, Clang 59816 bytes. Normal GCC
supervisor module: 43253 bytes. GNU LD still warns about an RWX segment.
NASM, QEMU and xorriso are not available in the host environment, so full
BIOS/ISO build, controller register interaction and actual USB boot remain
unverified. Do not treat this experimental build as production storage.
