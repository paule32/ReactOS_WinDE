# Stage 193 - graphical file dialogs and USER32 MessageBox

Base: complete Stage 192 Fix 1 source archive. Build commands remain unchanged:

```sh
python build.py --stage 30 --native
python build_iso.py --stage 30
```

The graphical GEDIT Open/Save dialogs share the updated file-name editor. Left,
Right, Home, End, Backspace and Delete edit the name at the caret. The painter
keeps the caret visible by scrolling the text horizontally. Directory rows are
selected by clicking, Ctrl+click toggles a row, and double-click opens it.
Right-click in the left list opens the folder menu. Ctrl+N creates the single
folder named in File name; Ctrl+X cuts, Ctrl+C copies, Ctrl+V pastes into the
currently open directory, Ctrl+A selects all directory entries, and Delete
removes selected directories with their contents after confirmation (when the
list has focus). Tab changes the field/list focus.

Folder clipboard data is independent of the text clipboard. It contains paths,
file contents, DOS attributes and FAT modification dates. Cut stores the entire
snapshot before deleting any source. Delete enumerates the entire tree before
asking for confirmation. Paste refuses existing destination names and attempts
to roll back newly created entries on error. Read-only entries are not forcibly
deleted; the system registry directory on C: is protected. CD-ROM is a
read-only source. The existing packed FAT 8.3 path rules apply (up to 127 bytes
of packed path and 8 MiB total snapshot). A disk failure during deletion may
leave a partially removed tree; this is not a transactional filesystem. The
modification date is preserved, not all FAT time fields. The clipboard is RAM
only and is not retained across reboot.

`src/userland/user32/messagebox.h` declares `MessageBox` and `MessageBoxA`.
Both are PE32 stdcall exports of USER32.DLL, with undecorated and decorated
names. The implementation uses a bounded ANSI request (255 text bytes, 79
caption bytes) and a synchronous graphical system-modal service. It supports
MB_OK, MB_OKCANCEL, MB_YESNO, MB_YESNOCANCEL, default-button flags and simple
icon glyphs, returning IDOK/IDCANCEL/IDYES/IDNO. The owner handle is accepted but
not yet used for per-window modality; the Windows API is not fully implemented.
New cut/delete confirmations default to No. Existing editor confirmations
were retained.

Validation: full PE32 build (including GEDIT.EXE and USER32.DLL) successful;
10 targeted host tests successful, including folder recursion, binary contents,
attributes, modification date, selection, cancel and conflict. The modified
32-bit supervisor C translation units compiled with -Werror. A full supervisor
build succeeded before the final metadata extension; the subsequent full
rebuild was interrupted by the environment time limit. NASM and QEMU were not
available, so final kernel assembly and guest-runtime behavior remain unverified.

```sh
python -m unittest test_folders193 test_editor159 test_desktop158 test_desktop166 test_build192_fix1 -v
```
