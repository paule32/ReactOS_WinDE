# Network stages 70–78 preview

Cumulative source on Fix 69-R2. Not a completed Fix 78 release.

- 70: private nonblocking RedeNet/RedeSocket ABI through KERNEL32 and WS2_32.DLL;
  PING.EXE and IPCONFIG.EXE. WS2_32 is not yet a binary-compatible Winsock DLL.
- 71: three additional TCP slots alongside the legacy stream; listener and accept.
- 72: FTP client with passive data connections, directory commands, GET and PUT.
- 73: explicitly started single-client, password-protected read-only FTP server.
  Usage `FTPSRV C:\\SHARE [port 1024-65534]`, default port 2121, EPSV port +1.
  User `rede`; password prompted. No anonymous or active-mode service.
- 74: line-oriented Telnet client with IAC option handling, not a complete terminal.
- 75: CRYPTO.DLL SHA-256 and HMAC-SHA-256 only; no SSH key exchange, cipher,
  host-key validation or CSPRNG. No secure SSH implementation is supplied.
- 76: SSH remains open. 77: SFTP/SCP remain open.
- 78: NETSTAT.EXE provides text network and C/D/E device status; graphical device
  manager and full USB hardware integration remain open.

Only one cooperative network application may be active at a time from SHELL32.
Network programs are loaded from ISO DBASE or the validated USB boot volume;
SHA-256 hashes bind these executables to the kernel build. No arbitrary executable
launch is provided. FTP and Telnet are plaintext and intended for isolated test
networks only. The server requires explicit start. Actual guest execution,
network transfers and USB hardware were not verified in QEMU.

Normal build: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
The PE32 network binaries and the matching kernel must be rebuilt together.
