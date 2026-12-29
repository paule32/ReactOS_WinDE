# Project 294 - Revisioned MDI component delta transfer

Base: `ReactOS_DE_Stage254_Project293_Source.zip` (Stage 254, Project 293).

## Protocol

The GUI runtime keeps an ordered snapshot of the value-only `run_control293` records of the last returned form. A `RUN_CLICK` or `RUN_RESUME` request carries the last fully received revision in `position.revision294`. If the form, generation, runtime slot, acknowledged revision, control count and ordered IDs match, the runtime compares the wire records (ID, kind, state, geometry and displayed text). It sends only records whose representation changed. String tails are zero-filled before comparison, and unused records in delta replies are cleared.

Four additional unsigned fields (`revision294`, `base294`, `delta294`, `changes294`) occupy previously unused space inside the existing 96-byte path/position union. `sizeof(run240)==2244`, the 16-record page capacity and `sizeof(mdi240)<32768` are unchanged. `RUN_PAGE293` is reused for continuation; `control_next293` denotes the object cursor for a full reply, or the changed-record cursor for a delta. Each delta page is ordered by ID. The first reply also contains the ordinary form header (position, size, title, output/log metadata). A no-change event still receives one fixed-size reply with zero component records.

The IDE keeps its existing complete component model. It validates the revision, base, form generation, totals, cursor, count and ordered IDs. Each changed ID is located by binary search in the existing model; the small inline model and larger heap-backed model are both supported. Pages are validated before applying their records; intermediate continuation replies are not painted. A malformed or stale delta is rejected and the displayed model is marked failed, not silently patched. Unknown/missing acknowledged revisions, changed topology (added/deleted IDs), a reopened/switched form, or failure to allocate the snapshot cause a full-snapshot fallback at the sender. No event handler is replayed to repair a malformed packet; reopen the form to recover. Command Window log pagination follows the last component page as before.

The existing kernel and remote RDP forwarding use the same fixed-size `RUN_PAGE293` request. The kernel checks the new revision and delta metadata; the existing continuation bound remains sufficient (at most 512 component pages). This reduces interpreter-to-IDE messages, not necessarily RDP screen traffic: screen dirty rectangles, drawing-list and hit-test limits are unchanged. No WFM or WFO format change. No text-mode runtime change.

## Memory and performance

The runtime snapshot and changed-index array are allocated on demand and released on a new open, close/termination, abort or runtime error. At 8192 controls the two arrays total 573440 bytes (560 KiB), excluding allocator overhead. The comparison still scans all runtime objects after an event; this is not yet a dirty-flag/spatial-index implementation. Structural changes currently trigger full synchronization, rather than add/remove delta records.

Host fixture, 8192 controls, component reply packets only (excludes command logs, requests, draw packets and network overhead):

| Event | Project 293 full reply | Project 294 reply | Component records sent |
| --- | ---: | ---: | ---: |
| First open | 512 | 512 | 8192 |
| One label changed | 512 | 1 | 1 |
| 33 labels changed | 512 | 3 | 33 |
| No change | 512 | 1 | 0 |
| Unknown base revision | 512 | 512 | 8192 |
| Remove one control | 512 | 512 | 8191 |

Each `run240` reply is 2244 bytes: 512 replies = 1148928 bytes; one reply = 2244 bytes (99.8047% reduction in these reply bytes); three replies = 6732 bytes. No elapsed-time measurement on QEMU or RDP is claimed.

## Verification

`python -m unittest tests.test_project294 -v` generates an 8192-control WFM, runs real source event handlers changing one and 33 labels, records actual wire replies, and replays them using the production MDI receiver in a separate host executable. It checks full and delta paging, no-change and repeated same-value events, revision fallback, topology fallback, small forms, close/disposal, Command Window continuation, bad revision, missing ID, duplicate ID across pages, and unused record zeroing. The older `runtime275_host.c` fixture now checks changed records by ID rather than assuming every response contains the whole form.

Regression suites also exercised Project 293 (large WFO and source paging), Project 292, Stage 240/246/267/275/276 and Project 285/286 (GMP and RDP strict compile). The PE catalog test was skipped because a complete PE build was not present; the native IA-32 GMP execution test was skipped because this host does not execute IA-32 ELF binaries. DBIDE, DBASEW and GDBRUN compiled to IA-32 COFF with the regular Clang warnings and GMP flags for the runtime roles; the supervisor translation unit compiled with a generated dummy PE catalog enabling 16 RDP accounts. The RDP strict-build regression uses host fixtures; there is no linked, booted ISO or native QEMU/RDP session test. NASM, QEMU and xorriso are not available here.

Build as usual with `python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16`. Replace the matched Project 294 kernel, IDE, compiler, runtime and RDP build together; do not mix the revised protocol with an older runtime.
