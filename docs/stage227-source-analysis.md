# Stage 227 - Source manifests and Qt5 source analysis

Basis: Stage 226. Kernel release marker: `REACTOS DE STAGE 227`. Build target remains `--stage 30`.

## Build and audit

The four production wildcard selections in `build_native.py`, `build_boot_userland50.py`, `build_apps45.py` and `build_userland.py` are replaced by explicit source manifests. The NASM boot/loader/kernel source selection reads its manifest. The existing PE32 recipes preserve their per-program compiler/linker flags, but their 52 unique translation units are checked against the PE32 source manifests. Other existing build recipes already select inputs explicitly. The source stamp includes `manifests/`. The manifests record the Stage 226 input selection, not a proposed removal of code. The C64 and Amiga manifests additionally identify included components and assets. Existing regression harnesses are kept unchanged; some still use directory scans when building their host test fixtures.

```
python build.py --stage 30 --native --list-sources
python build.py --stage 30 --native --pack-kernel=lzma --pack-native=lzma --list-sources
python build.py --stage 30 --native --list-dependencies
python build.py --list-unused
python build.py --audit-sources
python build.py --strict-sources --audit-sources
python build.py --stage 30 --native --strict-sources --build-report
python build.py --clean-unused
python build.py --clean-build
```

List/audit/cleanup modes exit without compiling and work without NASM. Strict checking rejects unregistered and missing inventory entries and manifest errors. Strict mode is opt-in. The inventory includes Python, C, GNU assembler (.s and .S), NASM, headers, includes, linker scripts and .def files. To add a source intentionally, register it in the inventory and the relevant compilation group; keep any per-target recipe flags correct. Normal Stage 30 builds no longer automatically pick up an arbitrary new C file placed in one of the former wildcard compilation directories.

Static dependency analysis searches nested includes, Python imports and source-path literals, conservatively retaining ambiguous candidates. It does NOT fully evaluate C/NASM conditional compilation or dynamic Python code, and may report system, generated or external includes as unresolved. Active indicates the selected build's explicit roots and possible dependencies, not proof that every listed source was compiled. Test and host tooling is preserved. The optional profile flags select different explicit roots. `--build-report` records actual subprocess invocations and observed input arguments, not a complete compiler include trace or per-command timing. Reports are written to `dist/reports/`:

- source-audit.txt, source-audit.json, source-audit.html
- source-dependencies.json, unused-sources.txt
- build-commands.jsonl, build-report.json, build-report.html (for a build with --build-report)

## Cleanup safety

`--list-unused` is a preview. `--clean-unused` only moves documented obsolete Stage-132 rename aliases, if the replacement is byte-identical and no static incoming source reference or compilation manifest names the alias. Uncertain files are not moved. Both cleanup commands create timestamped backup directories with SHA-256 indices. `--clean-build` moves known generated intermediate files and invalidates their boot build stamps, not disk images, ISOs or the entire dist directory. Direct tool invocation defaults to preview:

```
python tools/source_cleanup.py
python tools/source_cleanup.py --build
python tools/source_cleanup.py --apply
python tools/source_cleanup.py --build --apply
python tools/source_cleanup.py --restore source-backup-YYYYMMDD-HHMMSS-ffffff
```

Restoration refuses collisions and verifies the hashes. No file in the supplied Stage 226 archive was removed.

## Qt5 application

Install PyQt5 in the host Python environment if required:

```
python -m pip install PyQt5
python tools/analyse.py
```

File -> New (Ctrl+N) opens a modal QDialog containing exclusive QRadioButtons for All, Active, Optional, Test, Host Tool, Legacy, Unused, Unknown, Dependencies. OK starts the analysis in a QThread; Cancel leaves the previous report unchanged. Results appear in a selectable read-only QPlainTextEdit (Qt's actual class name). Edit -> Copy and Select All and standard shortcuts are available. File -> Exit closes the application. The GUI analyses the normal Stage 30 native profile; use CLI flags for alternative profiles. Reports also persist to dist/reports.

## Verification

- 13 targeted tests in test_stage227: 12 passed, 1 skipped (PyQt5 unavailable).
- Manifest selection compared with Stage 226 wildcard rules; all 30 stage selectors and alternative compression/USB/recovery selections checked.
- Native i386 build: success, 124524/196608 bytes; BSS 240988/262144 bytes.
- PE32 application build: success.
- Supervisor shell module built at test base 0x120000: 140265 bytes. Final NASM kernel embedding not tested.
- NASM and QEMU unavailable; full boot image/ISO build and live GUI test not verified.
- Static audit of default profile: 767 entries, 454 Active, 20 Optional, 268 Test, 19 Host Tool, 1 Legacy, 0 Unused, 5 Unknown. Counts may change as sources are added. Unknown files remain in the archive.
