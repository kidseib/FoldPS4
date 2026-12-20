# Alpha 0.4 — controller-screen recovery
Source base: 05c4ab37e0ab08fb2a9524f5fcfcd7cc9a4b3ee4.
Owner: real Alpha 0.3 crash CE-34878-0 after requesting diagnostic, no FTP
log even after manually creating /data/FoldPS4. Issue #1 remains open.

## Design
Replace system message dialog UI with original 1920x1080 CPU framebuffer
using direct VideoOut and Pad, per OpenOrbis sample conventions. Render
pixel text from original small glyphs; no system font dependency. No
filesystem reads/writes, network, CPUID, XGETBV, clock calls or floating-point
formatting in the diagnostic execution path. Display a stage before each
bounded test; distinct X presses, Circle exits. Integer and existing
conservative double-precision oscillator tests are separate. This does not
incorporate the emulator-only LJ kernel or claim Folding@home capability.
API and layout changes are an isolation attempt, not a confirmed root cause.
The previous full base SFO version 01.00 and title identity are retained.

## Console directions
Remove only old FoldPS4 app, install new full PKG, launch with GoldHEN active.
Press X at READY; INTEGER PASS should appear. Press X again; DIAGNOSTIC PASS
indicates the 2,000,000-step oscillator completed below 3 ppm relative energy
error. Circle exits. Photograph the last stage if it fails. No FTP needed and
no log expected. If controller initialization fails, close with PS button.
Do not update firmware. No prolonged compute or scientific work.

## Validation
Host full/conservative, UI integer/edge checks, offline LJ, 26 Python unit
tests, 3 QEMU CPU profiles passed. Native build and all 28 PKG integrity
checks passed, four extracted file comparisons match. ELF imports libkernel,
libSceVideoOut, libScePad, libSceUserService, not libSceMsgDialog.
New UI not executed in emulator or physical console here. Prior Alpha 0.3
emulator results do not prove Alpha 0.4. The numerical validator concerns
from the prior review remain a separate follow-up.

Candidate package: FoldPS4-Alpha-0.4-Recovery.pkg
Size: 6619136 bytes
SHA256: 18d76a5680a2af1b0943dfd0afcbfc38a92c1a699d3d20e743cf48e46a36a395
