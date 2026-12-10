# Stage 147: Alt+Tab task switching

Baseline: ReactOS_WinDE_stage146_source.zip, no original files removed.

## Behavior

- Left Alt+Tab immediately raises the next existing window and gives it keyboard focus.
- Shift+Alt+Tab traverses the same stable sequence backwards.
- The ring is ordered by live shell GUI slot, then accessory kind, then modeless Help.
  DBASEC occupies one shell slot but its open log and FORM objects are visited individually
  (log first, forms in declaration order). Closed windows are skipped. The cycle wraps.
- Zero open windows: no action. One window: focus stays there. No new processes or windows
  are opened; no editor documents are saved or changed by task switching.
- The original window geometry, zoom state, source, scrolling and task state are preserved.
- Modal dialogs, active Search input and mouse captures are protected against switching.
  The Search tool is not a separate task. No Windows-style thumbnail/task chooser overlay
  is drawn; the selected window is raised directly. The graphical BIOS/desktop WM is not
  changed; this feature targets the dBASE text shell.

## Implementation

`input.asm` tracks left Alt separately from extended right Alt/AltGr. The Tab key
has scan 0x0F and its ASCII field is suppressed while left Alt is held. Flag bit 2
marks the chord, bit 3 selects reverse order. Existing release/extended bits 0/1
are unchanged. `hid_keyboard.c` produces the same event for USB boot keyboards;
an initially modified Tab is not auto-repeated. Plain Tab and AltGr remain intact.

`textui.c` consumes the chord before forwarding a normal key to the focused child.
The stable slot order is independent of the compositor's mutable Z order. It raises
only live slots. `TGadgetFocus` in TVISION.DLL activates an already open accessory.

`GUI_TASK_SWITCH` is an additive operation in the existing GUI wire ABI 6. The kernel
restricts it to DBASEC and checks the direction and enter flag. DBASEC selects its
own live form/log and returns `search_result` 1 for selected or 0 at the group edge.
The operation transfers no process pointers. F2 and TWindow zoom remain independent.

## Build

Rebuild all userland images and the kernel, not just SHELL32.EXE, because keyboard
producers and the kernel GUI operation whitelist have changed.

```
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Host tests and limitations: see STAGE147_TEST_RESULTS.txt.
