# Stage 117 - resident multi-client FTP server

Stage 116 is the source baseline. `FTPSRV.EXE` is built from `src/userland/netapps/ftpsrv_multi.c` (C, i386 PE32); the old sources are retained.

## Start and stop

```
mkdir C:\SHARE
ftpsrv C:\SHARE 2121 /all /bg
ftpsrv status
ftpsrv stop
```

The password prompt requires 8-63 printable non-space characters; user is `rede`. Without `/bg`, the server occupies the console as before. `/all` or `/bind:0.0.0.0` listens on the ready IPv4 interfaces (currently up to two RTL8139 adapters); `/bind:10.0.2.15` chooses a specific address. Without a binding argument, the selected adapter is used. At least one matching interface must be ready at startup. Address changes close old interface sessions and renew listeners. No IPv6/loopback listener is implemented.

One cooperative server process maintains at most 32 authenticated or unauthenticated client slots in total, each with independent login, current directory, control/data handles and passive port. Port range is control+1 through control+32. There are 68 extra TCP streams and 35 listeners per adapter. The supervisor schedules the resident process during dBASE ticks, separately from ordinary foreground applications; not a preemptive general service manager or boot autostart. The supervisor tracks process-owned sockets and blocks adapter reconfiguration, kernel-module switching and formatting while FTP is active. Stop FTP before changing those settings.

CWD/CDUP/PWD support nested FAT short-name directories. Absolute FTP paths start at the share root and `..` cannot leave it. RNFR/RNTO renames regular files within the same directory to unused names. STOR writes to a uniquely named temporary sibling and replaces an existing regular writable file only after successful data completion. ABOR/normal STOP remove incomplete files where possible. FAT metadata ambiguity disables further writes. The replacement is not a journaled or power-loss-atomic transaction: an interrupted cross-sector commit can leak clusters; use backups. Other FTP sessions cannot mutate busy paths; concurrent local DOS writes to the same file are not coordinated. 8.3 ASCII names, binary upload, passive FTP only; no FTPS/SFTP, persistent users or resume. Passwords and data travel in plaintext.

## QEMU host forwarding (MSYS2 Bash)

```
fwd='hostfwd=tcp:127.0.0.1:2121-10.0.2.15:2121'
for ((p=2122;p<=2153;p++)); do
    fwd+=",hostfwd=tcp:127.0.0.1:${p}-10.0.2.15:${p}"
done
# Replace net0's original -netdev option with:
# -netdev "user,id=net0,net=10.0.2.0/24,$fwd" \
# -device rtl8139,netdev=net0,mac=52:54:00:12:34:56
```

Connect to `127.0.0.1:2121`, passive/EPSV, binary. PASV clients behind NAT must ignore the advertised guest IP or use EPSV. `/all` binds guest interfaces, not the Windows host. Additional host forwards are needed to access the second guest adapter. Keep forwards on loopback because FTP is unencrypted.

Rebuild all components together (`python build.py --stage 30 --native`, `python build_iso.py --stage 30`). Host-side builds and tests are not a substitute for QEMU runtime validation. Test with one client first, then 32 connections and independent uploads, and verify STOP while another foreground application runs.
