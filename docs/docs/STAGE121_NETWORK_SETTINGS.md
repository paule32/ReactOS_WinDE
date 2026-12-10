# Stage 121: Network settings

Base: Stage 120 source-only archive. Main dBASE PE32 shell: = > Network > DNS Settings / NIC A Settings / NIC B Settings; separator before Network. The former Settings menu is removed. Keyboard and mouse support. Each NIC dialog queries the actual current configuration by adapter index; Apply sets a static configuration only if changed, Cancel/[x]/Escape discards edits, Help opens the network topic. No lease means zero fields, missing adapters disable Apply. Empty gateway or 0.0.0.0 means no default gateway.

The native network owner serializes the single-default-gateway check for the new N121_NIC_CONFIG operation, existing static-IP calls, default ROUTE ADD and DHCP bound events. First accepted DHCP default wins; a second DHCP gateway is suppressed, not the lease itself. To transfer ownership, first clear the old gateway, then set the new one. More-specific routes are permitted. Current selected adapter is not changed by the dialogs; no automatic adapter selection or failover is added. A real IPv4 change resets the affected interface's connections and routes, preserving effective primary/secondary DNS. Apply is blocked while the background FTP service runs. Settings last until reboot. No persistent registry configuration added.

N121_NIC_CONFIG: peer = adapter index (0/1), handle = 0 query or 1 apply; ip/mask/gateway are IPv4 values. Reply local = other owner index + 1 (0 none), rtt = other gateway, port = configuration flags. Existing ABI structure and acknowledgement fields retained. N121_GATEWAY_CONFLICT and N121_CONFIG_BUSY are distinct results.

The recovery text UI keeps the original help catalog (help_legacy.po) to stay within its existing 64 KiB link region. Main shell uses help.po with network topic. Build can compile the PO in memory when the MO is absent. Source-only archive contains no compiled programs; retain the trusted original C64 character ROM required by the full image build. No changes to antivirus settings.

Build: python build.py --stage 30 --native && python build_iso.py --stage 30

See STAGE121_TEST_RESULTS.txt for actual host/build validation and limits.
