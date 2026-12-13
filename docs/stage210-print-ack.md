# Stage 210 - Print server acknowledgement

Based on Stage 209, without changing the host server, registry or print protocol.
The guest PRINT/SPOOLSV client calls RedeSocketRecv with a one-byte buffer.
The previous native TCP receive routine rejected a buffer smaller than the
whole pending TCP segment. Therefore a valid `OK 42\n` acknowledgement could
be rejected after the Windows host already durably accepted the print job.

The native TCP receive routine now returns up to the requested byte count,
retains the unread suffix, and reopens the receive window only when the
pending segment is fully consumed. A FIN does not discard buffered data.
UDP datagram semantics are unchanged. This also applies to local TCP streams.

Tests: `python -m unittest test_network30 test_network127 test_stage207.Stage207.test_bridge test_stage207.Stage207.test_guest` (15 passing tests). The new test injects an RP1 acknowledgement in a single segment or two segments, including FIN, and reads it one byte at a time through the native TCP API. Native stage-30 i386 build passed. Full NASM/ISO and QEMU/Windows printing not verified here.

Do not resend an existing local spool job after an unknown acknowledgement
without checking the host queue (`py tools/printserver209.py --list`) and archive.
This change does not add idempotent retry or automatic deletion of local spool
files. `OK` indicates durable host queue acceptance, not physical print completion.

Build: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
