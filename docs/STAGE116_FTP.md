# Stage 116 - FTP server in C

Base: Stage 115. The existing FTPSRV.EXE is rebuilt from
src/userland/netapps/ftpsrv_single.c using the existing PE32 toolchain.
No kernel ABI changes. The server runs cooperatively in the DOS console.

## Start

    mkdir C:\SHARE
    ftpsrv C:\SHARE 2121

Use an existing writable directory on C: (not the whole drive). If mount
fails, use DISKINFO C:; do not format. Enter an 8-63 character password
(printable ASCII without spaces) at the masked prompt. User: rede.
ESC stops the server. Only one authenticated client at a time.

In start.sh replace the first -netdev line with:

    -netdev user,id=net0,net=10.0.2.0/24,hostfwd=tcp:127.0.0.1:2121-10.0.2.15:2121,hostfwd=tcp:127.0.0.1:2122-10.0.2.15:2122 \

Keep the RTL8139 device and second adapter parameters as before. Select
adapter 0 before starting the server. Assumes DHCP address 10.0.2.15.
Use Windows curl.exe or a passive FTP client. EPSV is preferred, especially
behind NAT. PASV advertises the guest IP, not the host IP.

    curl.exe --user rede ftp://127.0.0.1:2121/
    curl.exe --user rede -T TEST.TXT ftp://127.0.0.1:2121/TEST.TXT
    curl.exe --user rede -o COPY.TXT ftp://127.0.0.1:2121/TEST.TXT

curl prompts for the password. FTP is plaintext; use only on a trusted
local test environment. The above forwarding is bound to host loopback.
Do not expose to the Internet.

## Operations

USER/PASS, SYST, FEAT, PWD, CWD / or ., NOOP, TYPE I/A, EPSV, PASV,
LIST, NLST, SIZE, RETR, STOR, DELE, MKD, RMD, ABOR, QUIT.
STOR requires TYPE I and creates only new 8.3 files. Existing targets are
not overwritten. Incomplete uploads are removed best-effort on errors,
ABOR, disconnect or stop. On disk errors a partial file may remain.
DELE removes files; RMD is limited to empty directories by FAT32.
Only immediate children of the shared directory can be accessed; no
subdirectory traversal, long names, rename, append, resume or active FTP.
TYPE A is accepted for listing compatibility; no text conversion.
Control and data connections are checked against the same peer IP.
The server is foreground-only, no concurrent clients or TLS.

## Verification

    python tools/build_shell54.py
    cc -std=c99 -O2 -fno-pie -no-pie tests/ftp116_host.c -o /tmp/ftp116_host
    /tmp/ftp116_host

Host harness mocks socket and filesystem services and executes real C
server state machine. Not a real TCP/FAT32 integration or QEMU test.
NASM/QEMU/xorriso unavailable in build environment.
