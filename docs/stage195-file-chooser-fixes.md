# Stage 195 - File chooser fixes

Base: complete Stage 194 source ZIP. Existing Stage 30 build command and
Stage 193/194 features are retained.

## Drive selection

- The fixed C: drive is always included in the drive mask, independently of
  FAT mount success. The actual operation still validates the volume and may
  report a read or mount error. D: is listed if the ISO root is detected or
  the document already refers to D:. USB drives E: through Z: are probed with
  a separate temporary FAT descriptor.
- Selecting a drive changes the current location, not the available drive
  mask. The same code serves Open File and Save File. The ComboBox wheel
  clamps to the last full visible page, so C: cannot be scrolled out when
  both C: and D: fit. Partial, undrawn popup rows cannot be selected.

## Create Folder

The shared folder action invokes USER32.DLL MessageBoxA with the editor
owner handle, caption `Create Folder`, and `MB_OK | MB_ICONERROR`. The
status line also records the error. Both the context menu and CTRL+N use
this path. Errors include read-only CD-ROM, missing/invalid name, path
separators, FAT 8.3/path limits, unavailable or read-only FAT volume,
existing file/folder, and failed directory creation. The filesystem API does
not distinguish disk full from write and directory errors in this path, so
those use a combined message. The chooser and typed name remain open on
failure. Successful creation refreshes the directory list without an alert.
MessageBox is still system-modal as in Stage 193.

## Validation

`python -m unittest -v test_folders193 test_desktop158 test_desktop162 test_desktop165 test_desktop166 test_desktop167 test_desktop168 test_desktop169 test_input194`

20 tests: 19 passed, one PE-dependent test skipped by its environment guard.
The folder host mock asserts 16 error notifications across both chooser modes,
including the keyboard shortcut and menu command, and validates title, owner,
flags, retained name and mode. The chooser mock covers round trips C/D and
Save As with a failed C: mount. The assembly host harness checks the popup
wheel at both two and 24 drives. Host tests do not boot the actual OS or
visually verify the modal dialog. NASM and QEMU are unavailable in this environment.
