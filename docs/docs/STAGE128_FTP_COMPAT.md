# Stage 128 - FTP client interoperability

Base: ReactOS_WinDE_stage127_source.zip. No binary artifacts are distributed.

## Protocol

* PWD and XPWD return `257 "/" is the current directory.` at the virtual root and canonical absolute virtual paths elsewhere. MKD returns the created absolute virtual path. Double quotes are escaped by doubling.
* SYST continues to identify the virtual path syntax as UNIX. FileZilla Site Manager / Advanced / Server type should be Auto detect or Unix, not DOS, because the FTP namespace uses slash-separated paths and no drive letters. The shorter Stage 127 PWD reply is not proven to be the sole cause of the FileZilla error.
* MLST uses a multiline 250 response. MLSD uses the existing passive listing data channel, 150 and 226 replies. Supported facts: type, size (files), perm. Per-session OPTS MLST supports selecting facts; unsupported facts are ignored. FEAT indicates supported and selected facts. MLSx does not claim Modify or MDTM support because the private FAT ABI exposes a date but no reliable UTC modification timestamp. Existing LIST/NLST remain available. Common LIST flags -a, -l, -al, -la may precede a directory.
* TYPE I and L 8 are binary; A and A N are accepted as before with no new ASCII conversion. MODE S and STRU F select the existing stream/file mode. EPSV 2 is rejected with 522 on IPv4. Active mode remains disabled. No TLS/FTPS support.
* MLST uses existing read-only attribute and file/directory queries. Every pathname goes through the same virtual-root resolver as CWD, RETR and STOR. Foreign accounts are inaccessible, the public /000001 alias is read-only, active temporary uploads are not listed, and unreachable/non-roundtripping FAT short names are not emitted. Metadata permissions are advisory and do not replace enforcement by the existing commands. On-disk SHARE.INI and credential logic are unchanged.

## NAT / QEMU

For the reported host connection 127.0.0.1:8021 and guest 10.0.2.15:2121, forward TCP host port 8021 to guest 2121, plus host ports 2122-2153 to identical guest ports. EPSV uses the control connection address. PASV normally reports the NIC address, or the loopback address for a local loopback client. To explicitly advertise the host address on forwarded sessions, stop the server and run:

```
ftpsrv stop
ftpsrv /config /all /pasv:127.0.0.1 /bg
ftpsrv status
```

The override is process-local, not persisted in SHARE.INI; Start/Apply in the dialog uses the saved config and default PASV selection. Local connections to the guest's own addresses retain their local address. The data connection must still have the same guest-observed peer IP as the control connection. For a trusted LAN test, the override must be the actual reachable host LAN IP instead of 127.0.0.1. Do not expose this unencrypted prototype on the internet.

Example MSYS2 start-script fragment (add to existing net0 configuration, not as a second net0):

```bash
FTP_FORWARD="hostfwd=tcp:127.0.0.1:8021-10.0.2.15:2121"
for ((p=2122; p<=2153; p++)); do
    FTP_FORWARD+=",hostfwd=tcp:127.0.0.1:${p}-10.0.2.15:${p}"
done
# QEMU options:
# -netdev "user,id=net0,net=10.0.2.0/24,${FTP_FORWARD}"
```

## Build and verification

Use the existing normal build (`python build.py --stage 30 --native && python build_iso.py --stage 30`) or add `--pack-pe` to build.py. The new server still builds from `src/userland/netapps/ftpsrv.c`; check its Stage 128 greeting/status after reboot to avoid stale binaries.

Host tests include an exact-byte protocol regression plus a FileZilla-like raw TCP session using the real guest socket stack and real FAT32 code on simulated storage. This is not a test of the actual FileZilla application or a QEMU ISO boot. See STAGE128_TEST_RESULTS.txt.
