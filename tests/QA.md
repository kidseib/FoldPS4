# Build QA
- Host compiler: GCC, x86-64. Host numerical test passed (see host-probe.txt).
- Address/undefined sanitizer run passed with leak detection disabled (host environment runs under ptrace, so LeakSanitizer was unavailable).
- Standalone UBSan run passed.
- Native compiler/linker: Debian clang 19.1.7 / LLD 19.1.7, OpenOrbis v0.5.4 SDK.
- Native compilation, link, SELF conversion, SFO generation, GP4, and PKG build all completed.
- PKG validation: all 28 checks reported OK; extracted executable and right.sprx byte-match build inputs.
- Official Linux portable client v8.1.18 --version and --info completed on x86-64 build host; no folding started.
- Owner later reported Alpha 0.1 physical load failure (corrupted-data message).
  Specific error, install stage and remaining console operations are unverified.

## Emulation infrastructure update
- QEMU 10.0.13: all three feature profiles PASS; no AVX2 was reported; maximum energy drift 1.00000002e-06.
- Ten validator unit tests PASS.
- Native baseline x86-64/Jaguar-tuned production and emulator-only stages compile/link/convert. Rebuilt local PKG 28 integrity checks PASS (not a new release).
- shadPS4 v0.21.0: recognized application metadata and initialized HLE; no guest report due to Vulkan presentation failure. Result NOT VERIFIED. Runner returned nonzero as intended.
- First GitHub Actions run completed successfully for commit 368501c3ad1cb3f7f7847fefce93655f82191006: https://github.com/kidseib/FoldPS4/actions/runs/50578487240.


## Alpha 0.2 launch-recovery candidate
- 10 validator unit tests, host test, and all three QEMU CPU profiles passed.
- Native compile/link/SELF/PKG completed. 28 checks passed.
- Extracted eboot, right.sprx and both SDK sample modules byte-match inputs.
- Physical launch and shadPS4 guest execution of this candidate are not verified.
- See alpha-0.2-* logs and docs/LAUNCH_RECOVERY.md for exact hash and instructions.


## Alpha 0.3 runtime-recovery candidate
- Owner verified Alpha 0.2 install, launch, consent prompt; CE-34878-0 after Yes.
- Host full probe, conservative variant, 10 validator tests and three QEMU CPU
  profiles passed; conservative report parsed by the shad report validator.
- Native and both emulator stages build. Native probe object contains neither
  CPUID nor XGETBV and has no clock import. Native report uses integer formatting.
- 28 package checks passed; four extracted files byte-match inputs.
- Alpha 0.3 real console test pending; no emulator guest execution proven.

## Windows desktop shadPS4 and offline LJ kernel update (2026-12-19)
- Tools added: tools/build-ps4-windows.py, tools/test-shadps4-windows.py,
  tools/test-lj.py, src/lj.c/.h, src/shad_physics.c, src/host_lj.c;
  Makefile test-lj + shad-physics-stage; CI runs test-conservative and test-lj.
- Windows build (LLVM 19.1.7 + OpenOrbis v0.5.4 Windows tools): all three
  emulator stages compile; local PKG 6,619,136 bytes SHA256
  f776414361b76b371e798082092eb85ad0bb7f4486a658cf32d25166989d3a50 passes
  pkg_validate 28/28 OK. Not a release; PKG not replaced.
- shadPS4 v0.21.0 on Windows 11 + RTX 3080 (Vulkan 1.4.357):
  smoke stage PASS (Alpha 0.3 conservative report, guest status 0);
  physics stage PASS (LJ 12-6, 20,000 steps, drift 2.42095215e-10,
  FD force rel error 6.31800257e-09, initial energy matches Python reference;
  checkpoint at 10,000 steps + reload + 10,000 steps matches continuous run
  with position and energy error 0);
  dialog stage (Alpha 0.3 source) completed Yes/OK flow, wrote
  alpha-0.3-launch.txt and compatibility.txt, guest status 0. Emulator
  evidence only; not physical PS4 and not a validation of folding science.
- Clock compatibility: non-conservative probe reported Time 0.000 s with
  clock id 1; clock id 4 (ORBIS_CLOCK_MONOTONIC) gave 0.007 s. Console
  confirmation pending; conservative build defers timing.
- Unit tests: 26 PASS on Windows Python after adding checkpoint/restart
  validator cases (23 at the earlier CI run).
- Windows PKG extraction: eboot.bin, right.sprx, libc.prx and libSceFios2.prx
  byte-match build inputs (4/4).
- GitHub Actions run 50581926781 for commit 1f3f7a0 PASS on Debian 13:
  host diagnostic, conservative variant, 26 validator tests, LJ host kernel
  check with checkpoint/restart, QEMU feature matrix (3 profiles). Earlier
  run 50581176957 for a263128 also PASS; e490a28 failed GCC -Werror LJ host
  build and was fixed in ab0efce. Local QEMU not available on the Windows
  host (no WSL/Docker/qemu-x86_64).
- Raw Alpha 0.3 shadPS4 dialog log and compatibility report:
  tests/alpha-0.3-shadps4-launch.txt (emulator only, not physical PS4).
- Details: tests/shadps4-windows.txt, tests/windows-build.txt,
  tests/ci-a263128.txt, tests/ci-1f3f7a0.txt. Physical PS4 Alpha 0.3 retest
  remains pending.


## Alpha 0.4
- Owner reports Alpha 0.3 physical CE-34878-0 after consent; no FTP log, even
  when /data/FoldPS4 was manually created. Cause unconfirmed.
- 26 unit tests, full/conservative host probe, native UI helper test, offline
  LJ host kernel and all 3 QEMU profiles passed.
- VideoOut/Pad/UserService native ELF/SELF/PKG built, all 28 static checks
  passed, four extracted files byte-match. No message-dialog imports.
- New controller UI not guest/hardware tested. No report files expected.

## Alpha 0.5 branch candidate (PR #3, 2026-12-23)
- Real hardware facts: recovered Alpha 0.3 log (#1) shows
  `get result returned: 1`, `button ID: 0`, `consent dialog: 0`; the old
  dialog returned false and main returned 0 before the numeric test. Earlier
  "no log" was wrong. Alpha 0.4 passed both on-screen tests on the real PS4,
  then Circle exit crashed and powered off the console (#2).
- Changes: keep the Alpha 0.4 controller UI and tests; add a flushed per-line
  startup log with fallback paths and primary-error record, version and startup
  markers, report save status on screen, no system message dialog, and
  safe_exit via SYSTEM_SERVICE + LoadExec("exit") with no manual VideoOut or
  direct-memory teardown and no return from main.
- Host/CI: GitHub Actions run 51284787808 (push) and run 51284794347 (PR) PASS
  for commit d89d68e, including new make test-log, host full/conservative, UI
  test, 26 unit tests, LJ host check and 3 QEMU profiles. Earlier run
  51284154746 for 67de212 failed only on a GCC -Werror=format-truncation
  warning in src/ps4log.c; fixed in d89d68e. Details: tests/ci-d89d68e.txt.
- Local Windows build: PKG 6,619,136 bytes, SHA256
  3f7ccaae8bbfae20644fd22e560b637f1baf5b4fe6bcce7b79426c98f7c1745f;
  pkg_validate 28/28 OK (tests/alpha-0.5-pkg-validation.txt); extracted eboot
  matches build/fold.self; SDK module comparisons match.
- Emulator: shadPS4 v0.21.0 smoke PASS and physics PASS; UI reaches READY and
  writes /data/FoldPS4/alpha-0.5-launch.txt with version and markers
  (tests/alpha-0.5-emulator.txt). Keyboard automation did not move past READY;
  X stages, report save hint and Circle/safe_exit were NOT driven in emulator.
- Not verified: physical PS4 Alpha 0.5. CI does not build a PKG (no OpenOrbis
  SDK/LLVM in workflow). Local PKG not published. Issues #1/#2 remain open.
