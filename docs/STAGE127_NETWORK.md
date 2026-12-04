# Stage 127 - Local TCP and FTP diagnostics

Based on Stage 126. Build a fresh ISO including the new network.kmod (network service ABI 7). The previous ABI is incompatible with the enlarged network state.

Local connections to 127.0.0.1 and either configured NIC address are delivered internally, with paired TCP endpoints and ordinary listener acceptance. Each local connection consumes two TCP endpoint slots. An IPv4-configured adapter is still required; this is not an independent NIC-less loopback device. Native UDP sockets also support local datagram delivery; a general userland UDP socket API is not added. Adapter choice for new TCP connections uses local addresses, connected or explicit routes and the default gateway. Subsequent requests retain the adapter encoded in the owned handle.

FTP accepts `ftp host [port]`, `ftp host:port`, `ftp user@host:port` and `ftp ftp://user@host:port`. Passwords are prompted, never included in the URL. German CP1252 input is converted to UTF-8 for USER/PASS. Existing account isolation and public read-only directory rules are retained. The client closes its passive data connection before waiting for the final download reply. FTP remains unencrypted.

`netstat -a` shows endpoints on both adapters; `netstat -tcp` shows cumulative per-adapter counters for wire SYN/SYN-ACK, establishment/accept, no listener/bad TCP, local connect/refused, route wait/timeout and Ethernet RX/TX/errors. `ftpsrv status` reports active listeners and acceptance/login counters.

QEMU user networking requires host forwarding to the actual guest IPv4 address. For a localhost-bound rule, connect from the host to 127.0.0.1:2121, not directly to 10.0.2.15. Forward passive ports 2122-2153 as well for the default configuration. A separate LAN binding is needed for other hosts. The simulated external handshake test does not prove that the real QEMU forwarding works.

Build: `python build.py --stage 30 --native && python build_iso.py --stage 30`. Optional `--pack-pe` on the first command.
