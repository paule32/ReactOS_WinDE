# Stage 160 Fix 1: boot image provenance and verified ISO publication

## Observed report
Stage 160 ISO not rebuilt; GUI still shows old Start menu, MS-DOS Prompt,
and no new Window 2 controls. No host build error output or guest boot log
was supplied for this report, so the exact local failure is not established.
The Stage 160 archive already contains the renamed DOS Prompt, Registry
Editor menu entry and Window 2 draw/click paths. The original ISO packager
accepted a pre-existing floppy image without verifying its source revision;
network/module hashes could also reject a stale image after a partial build.

## Build and launch
Close the existing QEMU instance. Extract into a clean source directory (retain
local licensed fonts/icons and required ROM; preserve the data HDD separately).
For the normal Stage 30 target:

```
python build_iso.py --stage 30 --rebuild --output dist/reactos-de-stage160-fix1.iso
```

This invokes the matching boot build (native is automatic for Stage 30), checks
source provenance and embedded kernel identity, stages the ISO, reports El
Torito information, and extracts the boot image, build ID and GUI application
directory for byte comparison. The previous ISO is only replaced after the
checks succeed. For Windows, stop QEMU before replacing an ISO in use.

The traditional two-command build remains supported:

```
python build.py --stage 30 --native && python build_iso.py --stage 30
```

The old default ISO filename stays unchanged for scripts and CI. The explicit
new filename avoids mistakenly opening an old ISO in a local start script.
Use that exact filename in the QEMU CD-ROM option; retain the existing HDD and
network options. The build does not erase the guest HDD.

Success messages: `BOOT IMAGE VERIFIED`, then `ISO VERIFIED`, each with the
release and SHA-256. The ISO root contains `BUILD.ID`. The kernel sends
`REACTOS DE STAGE 160 FIX 1` to the debug port 0xe9 immediately after the IDT
selftest. A missing marker in a fresh guest log means this revision has not
been demonstrated to be running. Do not treat an existing ISO as a successful
new build after a nonzero exit status.

## Implementation
* Boot image stamp `reactos-de-stage30.build.json` is invalidated before a
  build; committed only after image generation and fixture extraction.
* SHA-256 of source inputs (including local resources) and the exact boot
  image are recorded and rechecked at ISO packaging; input changes during the
  build are rejected. This is provenance checking, not a cryptographic signature.
* Early missing-tool diagnosis; source-root working directory for NASM.
* `build_iso.py --rebuild` drives the complete build; failed compiler or ISO
  tools leave the previous ISO unchanged. Candidate staging is on the same
  filesystem as the output so final replacement is atomic.
* The stage number used by the legacy boot layout stays 30; the release
  identity is separately Stage 160 Fix 1. No guest program logic changed.
* Host test fixture title updated to DOS Prompt; actual graphical label and
  Window 2 control integration are checked. The dBASE console remains unchanged.

## Verification and limitations
28 focused host tests passed (provenance and simulated xorriso failure paths,
real x86 packed-surface control raster, Start menu/cache/early-boot regression,
PE catalog and launch checks, separate editors, settings/help). All 12 GUI
PE files and three checked text-mode files were available for subsystem/catalog
checks from a PE build attempt. The full boot build and xorriso/QEMU are not
verified: NASM and xorriso are not installed; apt metadata could not be fetched
because DNS resolution is unavailable in this environment. ISO command tests
mock xorriso; they do not produce a real bootable ISO. The exact local build
error remains to be established from the user's build output if it persists.
