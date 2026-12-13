# Stage 219 - Live desktop handoff

## Usage

In the dBASE desktop choose `= -> Display Settings -> Start GUI Desktop`.
The last entry follows a separator below 132 x 60 Display. The seven text
mode choices and the stored DisplayMode value are unchanged. The transition
is one-way for this session; boot into dBASE again to return to the text UI.

Use QEMU `-vga std` with the normal Stage 30 native ISO build. The BIOS
queries VBE 0x114 in text boot without activating it. The optional handoff
record carries the validated 800x600x16 RGB565 LFB address. At runtime the
supervisor validates QEMU standard VGA PCI identity/BAR and DISPI ID before
programming the graphics mode. No BIOS interrupt is made in protected mode.
The desktop uses its existing native 800x600 framebuffer, not a scaled text
screen. Other graphics adapters are not supported by this new handoff.

Close the editor and all other dBASE windows first. Active foreground or
background applications (including FTP), active paging and pending format
operations block the transition. A rejected request leaves the text desktop
running and displays a diagnostic. The compositor mappings and WDM host are
prepared before the mode is committed. A rejected VGA register or framebuffer
check restores the text registers. If first-frame publication fails after a
successful commit the existing kernel fatal path is used.

The existing supervisor arena, shared process table, mounted disk service,
registry and driver bindings are retained. The WDM policy is prepared in a
separate process before retiring SHELL32. Text-session clipboard references
are cleared because their storage belongs to the retired process. Legacy
native-bridge registry/viewer initialization is not rerun (avoids a second
registry writer). Modern Ring-3 GUI applications use the retained supervisor.
There is no GUI-to-dBASE return path in this stage.

## Verification

- `python -m unittest -v test_desktop141 test_search140 test_stage219`
  exercises the actual SHELL32 menu, keyboard and mouse selection, separator,
  open-window refusal, diagnostic events, unchanged stored text geometry in
  all seven modes, and the VGA handoff code with simulated registers.
- `python tools/build_shell54.py`: complete PE32 build passed.
- `python tools/build_boot_userland50.py --shell --iso-only --base 0x110000`:
  native i386 supervisor link passed at a test base (existing RWX warning).
- NASM and QEMU were unavailable on the test host. The full bootloader/kernel
  assembly, ISO creation, actual adapter transition and graphical application
  execution after the handoff still require an end-to-end guest test.

Rebuild both the kernel and userland with
`python build.py --stage 30 --native && python build_iso.py --stage 30`.
