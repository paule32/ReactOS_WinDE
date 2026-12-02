# Fix 65: editor focus, USB storage and network migration

The active editor is composited above desktop accessories when raised. Opening a TXT document creates a separate editor and activates it after a successful read. Clicking an exposed accessory puts the accessory layer above the editors again. F7 cycles editors. This is not a global per-window compositor: other modal dialogs and DBF/Help retain their existing behavior.

## USB storage

`src/drivers/usb/storage65.c` implements synchronous USB mass storage Bulk-Only Transport CBW/data/CSW framing and SCSI READ CAPACITY(10), READ(10), WRITE(10). It requires a backend that transfers exactly the requested bytes or returns an error and implements BOT reset recovery. Only 512-byte logical sectors and 32-bit LBA are supported, with 1-128 blocks per transfer. Failed commands invalidate the ready state; writes are not blindly retried. No physical UHCI bulk backend or filesystem registration is provided yet. Do not use this as a bootable or hardware-tested storage driver.

Next: enumerate class 08/subclass 06/protocol 50, discover bulk endpoints, GET MAX LUN, reset recovery and endpoint toggles; integrate a generic block device into FAT32; test a separate USB image in QEMU; add BIOS USB boot media image layout (El Torito alone is not sufficient). Later add EHCI/xHCI support. Keep the existing IDE C: and optical D: paths intact.

## Networking

Existing RTL8139, ARP, DHCP, IPv4, ICMP, DNS, UDP and experimental single active TCP stream are retained. The existing PING.EXE uses an old trusted native execution interface, not the current Ring-3 shell ABI. No new network command is advertised by SHELL32 in this revision.

Next: expose bounded, ownership-checked asynchronous network operations through a kernel dispatcher and KERNEL32/WS2_32; port PING.EXE to PE32 imports and provide a general shell process launch and stdout mechanism. Use QEMU RTL8139 and user networking for isolated tests. Add multiple TCP sockets and passive open/listen/accept before implementing FTP client/server (separate control and data connections, passive mode, bounded paths, authentication, server disabled by default). TELNET requires TCP stream and IAC handling; warn that credentials and traffic are plaintext. SSH requires an interoperable SSH-2 implementation, verified host keys, secure random source, vetted cryptographic primitives and authenticated encryption; do not implement a plaintext fallback or invent crypto. None of FTP, FTPSRV, TELNET or SSH are implemented in Fix 65.

## Validation

34 selected host tests passed; shell PE32 rebuild succeeded, standalone storage C compiles freestanding for i386. No NASM, QEMU or physical USB/network guest tests were run. Existing source and build paths remain available.
