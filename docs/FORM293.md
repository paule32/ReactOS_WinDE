# Project 293 - Large GUI forms

Base: `ReactOS_DE_Stage254_Project292_Source.zip` (Stage 254, Project 292).

## Limits

| Limit | 292 | 293 |
| --- | ---: | ---: |
| GUI form components (visual and nonvisual) | 16 in designer/wire | 8192 per FORM |
| Runtime objects (GUI, all types per VM) | 64 | 32768 |
| Runtime member entries (GUI, all objects per VM) | 192 | 65536 |
| Methods and procedures (GUI per VM) | 96 | 16384 |
| Defined classes per VM | 64 | 64 |
| GUI runtime control entries per MDI message | 16 | 16 |

Limits are in `src/userland/dbasec/formlimits293.h`. Allocation is subject to available guest memory. A named form component should be stored in `THIS.<name>`; the limits for LOCAL and global variables are not changed. The DOS32 (text) compiler and runtime retain their previous resource limits.

## Implementation

- The designer reserves an expandable component array per open WFM document. Before parsing, it counts assignment characters as an upper bound on the number of constructors. This keeps pointers stable during WITH parsing. The array is freed on closing the designer/document.
- The GUI VM grows objects and members geometrically on demand. IDs remain numeric; references are resolved again if a member initializer can execute other code. The FORM owner tracks its children and rejects creation beyond the 8192 limit. Methods use non-moving banks of 128 records, preserving active call references when DO loads further modules. All storage is freed on VM disposal.
- The bytecode format and record layout are unchanged. WIN32 method limits are validated independently of DOS32 and methods are encoded/decoded in the same order as before. Previously compiled WFO/PRO files remain readable.
- `RUN_PAGE293` requests more control records after the initial reply. Total count and next object-index cursor fit in the already-reserved path/position union. A reply is checked against its form, generation, count and cursor. Only values cross Ring 3, not pointers. The packet ABI (`sizeof(run240)==2244`) and draw-list offsets are unchanged. The kernel handles the bounded continuation chain, including the remote RDP path. The client accumulates records in a heap array and skips repainting intermediate replies. Logs follow the final page. The current implementation sends a full snapshot again after each interpreter event, not per-control deltas.
- The Object Inspector continues to display a scrollable window of the complete tree. Completely offscreen controls are skipped during painting. The existing MDI draw-list (1792 commands, 8192 text bytes) and hit-list (512 entries) still limit the number of detailed controls that can be simultaneously displayed/interactive in one viewport, especially heavily overlapping or extremely dense layouts. The 8192 limit is a form/model limit, not a simultaneous painting guarantee. Existing two live runtime slots per Project Manager are unchanged.
- Project 292's nonvisual components and graphical previews are preserved; their missing specialized runtime functions are not introduced by this change.

## Test

`python -m unittest tests.test_project293 -v` generates a WFM with 8192 pushbuttons in a grid, 8192 named members and 8192 distinct OnClick routines. Tests exercise actual designer parsing, last-tree-item selection, reopening, the 8192 creation limit, bytecode roundtrip, event dispatch for the final object, model disposal, rejection of a 8193rd runtime component, real VM paging and client reassembly including rejection of malformed and stale pages. Host tests use Linux GCC. There is no native QEMU test or timing claim. The IA-32 compilation check used Clang for the three GUI applications and the parser, including GMP; the supervisor translation unit was compiled with a generated dummy catalog for 16 RDP accounts, not a linked or booted ISO. The local and remote forwarding paths share the new request but the real RDP session was not executed.

Build as usual with `python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16`. Replace the entire matched Project 293 build, not only individual EXEs.
