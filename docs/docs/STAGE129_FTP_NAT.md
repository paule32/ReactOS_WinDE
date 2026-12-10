# Stage 129: Persistent FTP NAT and passive data settings

Stage 128 is the baseline. The FTP server remains a C PE32 program with 32 simultaneous clients, private home directories and read-only public /000001. No authentication or filesystem authorization rule has been removed.

## Dialog

Open `= -> Network -> FTP Settings`. Beneath the Add User / Del User buttons and their shadow, a horizontal CP437 separator starts in logical column 3 and ends in column 70 of the 72-column dialog. Logical rows 28, 31, 34, 37 and 40 contain PASV Address, Passive Port Start, Passive Port End, Data Timeout (seconds) and the NAT Mode checkbox. All are in the clipped, scrollable body; the six bottom buttons, server status and message row stay fixed. Scroll with the mouse wheel, outer scrollbar or Page Up/Down; Tab reveals fields and moves through the NAT checkbox before the fixed buttons. Space/Enter or a mouse click toggles the checkbox. Existing nonmodal window dragging, user-list scrolling and Help remain intact.

## Values and validation

- Listen port is unchanged (default 2121).
- PASV Address is a dotted decimal IPv4 address. Default 127.0.0.1; NAT mode defaults off, preserving the old automatic interface-address behavior. NAT mode on requires a valid nonzero unicast IPv4 address. An empty address is permitted only with NAT off (stored as 0.0.0.0).
- Passive range defaults to 2122-2153 with the default control port. Ports must be between 1024 and 65535 inclusive, ordered, contain at least 32 ports, and exclude the control port. A previously automatic range follows a changed control port if neither range field was edited. Other ranges are retained. The server allocates each of the 32 client slots its own disjoint lane; in a wider range, a lane's port is selected using the kernel tick on session entry.
- Data Timeout defaults to 60 seconds, preserving Stage 128's 6000-tick timeout. Allowed range: 1-3600 seconds. A data channel that never connects expires with FTP 425; an established but idle channel expires with FTP 426. The existing 100-Hz PIT clock drives both. A configured server timeout cannot override a shorter client or lower-layer timeout.
- With NAT mode on, PASV advertises the configured address to remote clients. Connections from the guest itself retain their local address. EPSV returns only the allocated port. Command-line `/pasv:IP` still overrides the saved mode/address for that server process only.

## Persistence and server lifecycle

Apply validates all values before attempting to stop FTP, saves the hidden `C:\DBASE\SHARE.INI`, then restarts FTP using `/config`. Start loads the saved configuration. Cancel and Close discard unsaved changes; Help stays modeless. The configuration is still Version=1, with five optional-as-a-group keys under [FTP]:

```ini
PASVAddress=127.0.0.1
PassivePortStart=2122
PassivePortEnd=2153
DataTimeout=60
NATMode=1
```

A previous INI without all five keys is read with the old defaults. A partial new block or invalid values are rejected instead of silently substituting data. New files contain all five keys and effective numeric ports; older server builds do not recognize this extension, so retain a backup before downgrading. User IDs, salts/verifiers, home paths, and hidden attribute remain unchanged. `FTPSRV STATUS` shows the configured passive range, timeout, NAT mode and any effective PASV address.

## QEMU / FileZilla (same Windows host)

Set NAT Mode on, PASV Address 127.0.0.1, control port 2121 and passive range 2122-2153, then Apply. The host control port remains 8021 if forwarded to guest 2121. Forward each passive port using the same port number on host and guest; use FileZilla at 127.0.0.1:8021 in passive mode. The server cannot create QEMU forwarding rules itself. A changed passive range requires corresponding forwarding updates. The FTP control and data channels are unencrypted; this remains a local test configuration, not a public Internet deployment.

## Validation

See STAGE129_TEST_RESULTS.txt. Host tests use the real renderer, server, socket stack and FAT32 implementation behind simulated hardware. No Windows/QEMU or FileZilla runtime test was run for this stage.
