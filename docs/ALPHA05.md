# Alpha 0.5 — startup log, report status and safe exit (branch candidate)

Source base: `88366e1566636caba6c760e32dec72d1e6596b23` (owner Alpha 0.4).
Work branch: `alpha-0.5-safe-exit`, PR #3.
Status: branch candidate, local Windows PKG built and validated, emulator
smoke/physics PASS and UI boot to READY. The X stages, report save hint and
Circle/safe exit were NOT driven in the emulator and NOT tested on physical
PS4. Not published; not an official release. Issues #1 and #2 stay open.

## What the recovered logs show

- Issue #1 comment (2026-12-20): the owner recovered real Alpha 0.2 and
  Alpha 0.3 launch logs (freshness and which interaction produced them are
  not independently confirmed). The Alpha 0.3 log ended:
  `dialog finished: 3`, `get result returned: 1`, `button ID: 0`,
  `dialog terminate: 0`, `consent dialog: 0`.
  At commit `05c4ab3`, `dialog()` treated a positive return as completion and
  compared the button ID to YES. With button ID 0 it returned false, `main`
  logged `consent dialog: 0` and returned 0 before the numerical probe or
  report write.
- Best-evidence cause of that recorded crash: leaving `main` / early process
  finalization on GoldHEN, not the numeric loop. Which user interaction
  produced that log is not confirmed.
- The earlier "no log" report was wrong: the Alpha 0.3 log was on the console.
- Issue #2: Alpha 0.4 passed both on-screen hardware tests, then Circle on the
  results screen showed the application crash/report screen and the console
  powered off. Suspects: manual teardown (pad close, user service terminate,
  VideoOut buffer unregister/close, direct-memory unmap/release) and/or return
  from `main`. Not proven. Do not ask the owner to reproduce that crash.

## Changes in Alpha 0.5

Keep the Alpha 0.4 VideoOut + Pad UI and both tests unchanged: READY -> X
(integer test) -> X (double precision, 2,000,000 steps) -> result -> Circle.
No system message dialog exists now, so there is no report dialog to skip or
block startup. The Alpha 0.3 dialog path is removed, not patched.

- Startup log (`src/ps4log.c`): first action in `main`. Each line is one
  open(O_APPEND), write and close, with an O_SYNC retry without the flag if the
  filesystem rejects it. It logs `main entered`, `version`, `log path`, and a
  marker before each risky call. A failed log write never crashes.
- Log path order:
  1. `/data/FoldPS4/alpha-0.5-launch.txt` (primary)
  2. `/data/FoldPS4-alpha-0.5-launch.txt`
  3. `/data/FOLD00001/alpha-0.5-launch.txt`
  4. `/temp0/FoldPS4/alpha-0.5-launch.txt`
  5. `/temp0/FoldPS4-alpha-0.5-launch.txt`

  If the primary fails, the log records the primary error and the path in use.
  On GoldHEN FTP, look in `/data/FoldPS4/` (some FTP clients show `/data` as
  `/user/data`).
- Report save: `compatibility.txt` tries the log directory, `/data/FoldPS4`,
  `/data`, `/temp0/FoldPS4`, `/temp0`, using a temp file + rename with a direct
  write fallback. The result screen shows `REPORT SAVED   CIRCLE EXIT` or
  `REPORT NOT SAVED   PHOTOGRAPH`; the actual path or error goes in the log.
- Safe exit: no manual VideoOut/direct-memory/pad/user teardown and no return
  from `main`. `safe_exit` logs `exit begin`, loads
  `ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE`, calls
  `sceSystemServiceLoadExec("exit", NULL)`, logs the result and sleeps forever
  if it returns. Used for init failures, controller error timeout and Circle.
- Same title ID `FOLD00001`, content ID
  `IV0000-FOLD00001_00-FOLDPS4ALPHA0001`, SFO VERSION `01.00`, same SDK
  modules and `right.sprx`. No system firmware changes.

## Console test

1. Keep GoldHEN active; do not update firmware.
2. Remove only the old FoldPS4 app and install the Alpha 0.5 tester PKG below.
3. On READY press X for the integer test, then X again for the double-precision
   test.
4. Photograph the final DIAGNOSTIC PASS/FAIL screen and the report hint.
5. Press Circle once. Note if the app returns to the PS4 menu safely, freezes,
   or crashes. Test once; do not repeat a crash.
6. Copy these files to your PC and send them with the photo:
   - `/data/FoldPS4/alpha-0.5-launch.txt`
   - `/data/FoldPS4/compatibility.txt`

   If the primary path failed, the log records its actual fallback path. Check
   `/data/FoldPS4-alpha-0.5-launch.txt`,
   `/data/FOLD00001/alpha-0.5-launch.txt`,
   `/temp0/FoldPS4/alpha-0.5-launch.txt` or
   `/temp0/FoldPS4-alpha-0.5-launch.txt`.
   If the app shows CONTROLLER ERROR, close it normally with the PS button.

## Validation (2026-12-23)

- GitHub Actions Offline CPU tests PASS for commit `d89d68e`: push run
  [51284787808](https://github.com/kidseib/FoldPS4/actions/runs/51284787808)
  and PR run
  [51284794347](https://github.com/kidseib/FoldPS4/actions/runs/51284794347).
  All steps passed, including the new `make test-log`, 26 validator tests, LJ
  host kernel check and the 3-profile QEMU matrix. Details:
  `tests/ci-d89d68e.txt`. The earlier run for `67de212` failed only on a GCC
  `-Werror=format-truncation` warning in `src/ps4log.c`; fixed in `d89d68e`.
- Local Windows build (LLVM 19.1.7, OpenOrbis v0.5.4):
  PKG 6,619,136 bytes, SHA256
  `3f7ccaae8bbfae20644fd22e560b637f1baf5b4fe6bcce7b79426c98f7c1745f`.
  `pkg_validate` 28 OK, 0 FAIL (`tests/alpha-0.5-pkg-validation.txt`).
  Extracted `eboot.bin` matches `build/fold.self`; `libc.prx`,
  `libSceFios2.prx` and `right.sprx` match the SDK samples. ELF imports
  `sceSysmoduleLoadModuleInternal` and `sceSystemServiceLoadExec`; no MsgDialog
  import. Details: `tests/alpha-0.5-windows-build.txt`.
- shadPS4 v0.21.0 on Windows: smoke PASS, physics PASS. The controller UI
  reaches READY and writes `/data/FoldPS4/alpha-0.5-launch.txt` with the version
  line and startup markers. Details: `tests/alpha-0.5-emulator.txt`.
- NOT verified: X stages, report save hint and Circle/safe exit were not driven
  in the emulator (keyboard automation did not move past READY). No physical
  PS4 test of Alpha 0.5.
- CI does not build a PKG: the workflow has Debian host tests only and no
  OpenOrbis SDK/LLVM installation. The tester PKG is the local Windows branch
  build, not an official release.
- No folding, network, work units or scientific claims.

## Candidate package (local branch build, not published)

File: `F:\AI\FoldPS4\IV0000-FOLD00001_00-FOLDPS4ALPHA0001.pkg`
Size: 6619136 bytes
SHA256: `3f7ccaae8bbfae20644fd22e560b637f1baf5b4fe6bcce7b79426c98f7c1745f`
