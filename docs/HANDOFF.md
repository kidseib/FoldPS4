# Agent handoff — 2026-12-19 / Alpha 0.3 runtime-recovery candidate

## Alpha 0.5 safe-exit candidate — 2026-12-23 (PR #3)

Branch `alpha-0.5-safe-exit` from owner main `88366e1`; PR
https://github.com/kidseib/FoldPS4/pull/3. Commits `668e855`, `67de212`,
`d89d68e` plus this docs commit. `main` was not changed and no official PKG was
published.

### Hardware facts (issues #1 and #2, 2026-12-20)
- #1: owner recovered real Alpha 0.2/0.3 logs (freshness and which run is not
  independently confirmed). The Alpha 0.3 log ends:
  `dialog finished: 3`, `get result returned: 1`, `button ID: 0`,
  `dialog terminate: 0`, `consent dialog: 0`. At `05c4ab3` the old dialog
  returned false and `main` returned 0 before any probe/save. Best-evidence
  cause of that recorded crash: early process exit/finalization after leaving
  main, not the numeric loop. Which interaction produced the log is
  unconfirmed. The earlier "no log" report was wrong.
- #2: Alpha 0.4 passed both on-screen hardware tests; Circle exit showed the
  crash/report screen and the console powered off. Manual teardown and return
  from main are suspects, not proven. Do not ask the owner to reproduce the
  Alpha 0.4 crash.

### Alpha 0.5 changes (Alpha 0.4 UI kept)
- Startup log is the first action in main; one open/append/write/close per line
  with O_SYNC retry; version, `main entered` and a marker before each risky
  call. Primary: `/data/FoldPS4/alpha-0.5-launch.txt`. Fallbacks:
  `/data/FoldPS4-alpha-0.5-launch.txt`, `/data/FOLD00001/alpha-0.5-launch.txt`,
  `/temp0/FoldPS4/alpha-0.5-launch.txt`, `/temp0/FoldPS4-alpha-0.5-launch.txt`.
  Primary error and fallback path are recorded in the log.
- Report save with fallbacks and on-screen `REPORT SAVED   CIRCLE EXIT` or
  `REPORT NOT SAVED   PHOTOGRAPH`; log records path or error. No message dialog
  exists, so no report dialog can block startup.
- `safe_exit`: no manual pad/user/VideoOut/direct-memory teardown and no return
  from main; loads internal SYSTEM_SERVICE, calls
  `sceSystemServiceLoadExec("exit", NULL)`, logs the result and sleeps forever
  if it returns. Used for init failures, controller error timeout and Circle.
- Same title ID FOLD00001, content ID IV0000-FOLD00001_00-FOLDPS4ALPHA0001,
  SFO VERSION 01.00.

### Validation
- GitHub Actions Offline CPU tests PASS for `d89d68e`: run 51284787808 (push)
  and run 51284794347 (PR); all steps including new `make test-log`, 26 unit
  tests, LJ host check, 3-profile QEMU. Details: tests/ci-d89d68e.txt. Earlier
  run for `67de212` failed only on a GCC format-truncation warning in
  `src/ps4log.c`; fixed in `d89d68e`.
- Windows local PKG: 6,619,136 bytes, SHA256
  `3f7ccaae8bbfae20644fd22e560b637f1baf5b4fe6bcce7b79426c98f7c1745f`
  (`build/fold.self` `c7210ad3...`). `pkg_validate` 28/28 OK
  (tests/alpha-0.5-pkg-validation.txt); extracted eboot matches build/fold.self;
  libc.prx/libSceFios2.prx/right.sprx match SDK samples; imports SceSysmodule
  and SceSystemService, no MsgDialog. Candidate at
  `F:\AI\FoldPS4\IV0000-FOLD00001_00-FOLDPS4ALPHA0001.pkg`; NOT published.
- shadPS4 v0.21.0: smoke PASS, physics PASS; UI READY boot in an isolated
  profile writes the startup log with version and markers
  (tests/alpha-0.5-emulator.txt). X stages, report save hint and Circle/safe_exit
  were NOT driven in the emulator.
- CI does not build a PKG (no OpenOrbis SDK/LLVM in workflow). No local GCC/make
  on Windows; `make test-log` ran only in Debian CI.
- NOT tested: physical PS4 Alpha 0.5. Issues #1 and #2 remain open.

### Next actions
1. Owner tests the Alpha 0.5 branch candidate once: install over old FoldPS4,
   press X, X, photograph the result, press Circle once. Do not repeat a crash.
2. Owner sends `/data/FoldPS4/alpha-0.5-launch.txt`, `compatibility.txt` and a
   photo. If the primary path failed, the log records the fallback path.
3. Review PR #3; record the real result in HANDOFF/QA; merge only after review
   and the hardware result; one official PKG from integrated main.

## Local Windows session — shadPS4 desktop + offline LJ kernel (2026-12-19/20)

Working copy: F:\AI\FoldPS4 on Windows 11, Ryzen 5 7600, RTX 3080 10 GB,
32 GB RAM. Commits this session: 23a95d0, a263128, cc05bfb, e490a28, ab0efce,
1f3f7a0 (rebased onto the owners' 5d36a28/00f63a9; their work was kept).
Latest verified code commit 1f3f7a0: GitHub Actions run 50581926781 passed
all steps (Debian 13, 26 unit tests, LJ host check with checkpoint/restart,
3-profile QEMU matrix). Earlier CI details in tests/ci-a263128.txt and
tests/ci-1f3f7a0.txt. Upstream request draft: docs/UPSTREAM_REQUEST.md
(not sent by the agent).

### Quick start for the next agent
- Repo: F:\AI\FoldPS4, branch main. Read this file, AGENTS.md, README.md,
  docs/ROADMAP.md, docs/EMULATION.md, docs/RUNTIME_RECOVERY.md, tests/QA.md.
- Windows build: set OO_PS4_TOOLCHAIN=F:\AI\openorbis\OpenOrbis\PS4Toolchain
  and LLVM_BIN=F:\AI\llvm19\bin, then `python tools/build-ps4-windows.py --pkg`.
- shadPS4 runs: `python tools/test-shadps4-windows.py --emulator
  F:\AI\shadPS4\shadPS4.exe` (smoke) and add `--kind physics` for the LJ
  kernel check. Both use fresh isolated profiles.
- Unit tests (any OS): `python -m unittest discover -s tests -p 'test_*.py'`
  (26 tests). QEMU matrix runs in GitHub Actions (no local QEMU on this PC).
- Evidence: tests/alpha-0.3-shadps4-launch.txt (raw emulator dialog log and
  compatibility.txt), tests/shadps4-windows.txt (smoke/physics/dialog and
  findings), tests/windows-build.txt, tests/ci-1f3f7a0.txt.
- Upstream request ready to send: docs/UPSTREAM_REQUEST.md (not sent).

### Setup completed (outside Git)
- shadPS4 v0.21.0 official win64 SDL release at F:\AI\shadPS4\shadPS4.exe.
- LLVM 19.1.7 win64 and OpenOrbis v0.5.4 archive `toolchain-llvm-18.tar.gz`
  (SHA256 3c7cd5bb...4526) extracted under F:\AI\llvm19 and F:\AI\openorbis.
  PkgTool.Core.dll runs via dotnet 6 with DOTNET_ROLL_FORWARD=Major.
- New tools/sources: tools/build-ps4-windows.py (--pkg builds full local PKG),
  tools/test-shadps4-windows.py (isolated portable profiles; kinds smoke,
  physics), tools/test-lj.py, src/lj.c/.h, src/shad_physics.c, src/host_lj.c,
  tests/test_lj_validator.py, tests/test_windows_tools.py; Makefile targets
  test-lj and shad-physics-stage; CI runs test-conservative and test-lj.
  Unit tests: 26 pass on Windows Python.

### Verified this session (raw details in tests/shadps4-windows.txt,
### tests/windows-build.txt, tests/ci-a263128.txt, tests/ci-1f3f7a0.txt)
- shadPS4 0.21.0 on the real GPU (RTX 3080, driver 621.47.0.0, Vulkan
  1.4.357) ran all three emulator stages:
  - smoke (Alpha 0.3 conservative): PASS, guest status 0.
  - physics: PASS, LJ 12-6 13-atom cluster, 20,000 steps, drift
    2.42095215e-10, FD force rel error 6.31800257e-09, initial energy
    -44.2538930408 matches independent Python reference -44.25389304076215;
    checkpoint at 10,000 steps reloaded from text and continued 10,000 steps
    matches the continuous run with position and energy error 0; re-run after
    the runner log-selection fix also PASS.
  - dialog (build/shad/FOLD00001): owner clicked Yes and OK; launch log shows
    the full dialog/probe/save sequence ending `exiting: 0`; compatibility.txt
    written. The console CE-34878-0 did not reproduce in shadPS4; that is
    emulator evidence only and does not clear Alpha 0.3 on hardware.
- Clock compatibility: OpenOrbis musl clock id 1 is Linux CLOCK_MONOTONIC but
  shadPS4 treats 1 as virtual CPU time and 4 as ORBIS_CLOCK_MONOTONIC. Before
  fix Time was 0.000 s; with id 4 for FOLD_PS4 builds Time was 0.007 s.
  Current PS4 builds define FOLD_CONSERVATIVE (timing/flags deferred). Clock id
  4 is untested on real console.
- Windows local PKG: 6,619,136 bytes, SHA256 f7764143...9d3a50, pkg_validate
  28/28 OK, extracted eboot/right.sprx/libc.prx/libSceFios2.prx all match
  inputs. Local build only, not a release, not published; differs from the
  Debian-built Alpha 0.3 candidate hash because toolchains/paths differ.
- Tests: 26 Python unit tests pass on Windows; GitHub Actions run 50581926781
  (commit 1f3f7a0) passed host test, conservative test, 26 unit tests, LJ host
  check with checkpoint/restart and the 3-profile QEMU matrix on Debian 13.
  Local QEMU was not possible (no WSL/Docker/qemu-x86_64 on this PC).
- shadPS4 quirks: first launch in a fresh portable profile stalls after
  `Run:` and the second launch works (runner does a warm-up attempt); after
  guest exit(0) shadPS4 exits with process code 0x80000003 and prints
  `Exiting with status code 0`.

### Still blocked / needs owner or console
- Owner must test the Alpha 0.3 candidate on the GoldHEN 14.02 PS4 and
  retrieve /data/FoldPS4/alpha-0.3-launch.txt and compatibility.txt via FTP.
  No physical console result was produced in this session. The candidate file
  is present at E:\Downloads\FoldPS4-Alpha-0.3-Runtime-Recovery.pkg (not
  modified by the agent); a local Windows-built PKG with the same source also
  exists at F:\AI\FoldPS4\IV0000-FOLD00001_00-FOLDPS4ALPHA0001.pkg.
- Real folding remains gated on upstream: send docs/UPSTREAM_REQUEST.md
  (test assignment environment, signed Orbis CPU core distribution, core ABI
  and reference validation). No live work units were fetched or submitted.
- Graphical dialog text quality in shadPS4 was not assessed (missing system
  font warning); the flow itself completed.

### Next actions
1. Read the owner's Alpha 0.3 launch log and compatibility.txt. On a crash,
   isolate the last startup_log marker (docs/RUNTIME_RECOVERY.md). On success,
   restore CPUID/AVX-OS check, timing (clock id 4) and float formatting one at
   a time with console evidence.
   Raw shadPS4 Alpha 0.3 dialog evidence (emulator only):
   tests/alpha-0.3-shadps4-launch.txt.
2. Have the owner send docs/UPSTREAM_REQUEST.md; keep all network/protocol work
   offline until upstream guidance and signed cores exist.
3. Extend offline numerical validation (e.g. LJ kernel checkpoint/restart or
   deterministic seed cases) without presenting it as Folding@home science.
4. Add the LJ check to the installable PKG only after an Alpha 0.3 hardware
   pass; keep title ID FOLD00001 and content ID IV0000-FOLD00001_00-FOLDPS4ALPHA0001.

## Testing infrastructure update — 2026-12-19

See docs/EMULATION.md for the setup and tests. QEMU 10.0.13 passed three offline
feature profiles; 10 validator tests passed. Both PS4 emulator stages build.
shadPS4 v0.21.0 reaches HLE/Vulkan but cannot present in this cloud host; no native
guest report yet. Rebuilt local PKG passes 28 checks; release remains Alpha 0.1.
Next: run shad-smoke-stage with real desktop Vulkan and get the owner report.
Do not substitute emulation for the physical test. First GitHub Actions run passed for commit
368501c3ad1cb3f7f7847fefce93655f82191006 (https://github.com/kidseib/FoldPS4/actions/runs/50578487240). Offline network mocks are deferred until
real transport code exists.

## Local PC continuation

Read [LOCAL_AGENT.md](LOCAL_AGENT.md) for the Windows/WSL/shadPS4-specific
workflow and priorities. The owner reported Alpha 0.1 failed to load with a corrupted-data message.
Alpha 0.2 installed/launched and showed consent but Yes crashed CE-34878-0.
See RUNTIME_RECOVERY.md for the next test and evidence.

## Latest hardware status
- Alpha 0.1: physical load FAIL, owner reported corrupted data. The owner confirmed installation succeeded; failed on launch.
- Alpha 0.2: install PASS, launch PASS, consent dialog visible PASS; after
  pressing Yes, application crash CE-34878-0. No numerical/report verification.
- Alpha 0.3: conservative native numeric test, logs dialog lifecycle and
  diagnostic stages. CPUID/XGETBV, float formatting and clock calls deferred
  in native variant; host full probe remains available. Physical retest pending.
- No real folding or network is implemented; prioritize launch before backend.
- Original release remains intact; Alpha 0.2 is a separately delivered candidate.

## What exists today (original Alpha 0.1)
A real native PS4 executable and a 6,619,136-byte installable diagnostic FPKG
were built. It runs a short local numerical smoke test and CPU feature probe.
It has NO scientific client, network access, work-unit requests, uploads, points,
or GPU computation. It is not affiliated with Folding@home. Do not present it
as a working Folding@home port yet.

Target first tester: PS4 GoldHEN 14.02. Exact PS4 model/southbridge not yet
confirmed. Owner can install PKGs and retrieve files over FTP, using WinSCP.

Package: FoldPS4-Alpha-0.1-Diagnostic.pkg
SHA256: 8758bfdc8fe6bca524964fc2dfc4e9e0fc0a65ddb25a89092a94e80b0651f245
Title ID FOLD00001, content ID IV0000-FOLD00001_00-FOLDPS4ALPHA0001,
APP_VER 00.01. The user already received the package in ChatGPT Library.
Full QA: ../tests/QA.md; original logs under ../tests/.

## Code map
- src/ps4.c: system dialog, explicit Yes consent, bounded diagnostic and
  atomic best-effort report save /data/FoldPS4/compatibility.txt.
- src/probe.c/.h: CPUID flags (SSE2, SSE4.1, AVX, OSXSAVE/XGETBV state,
  AVX2), 2M-step double-precision velocity-Verlet harmonic oscillator,
  energy drift threshold 3e-6. This is not an actual protein or FAH science.
- src/host.c: Linux host diagnostic entrypoint, exit status.
- Makefile: host tests, native ELF, SELF, SFO, GP4 and PKG.
- sce_sys/icon0.png: original project icon.
- tools/linux-fah.sh: optional Linux preflight + opt-in official binary
  launcher, distinct from native PS4 software. No Linux installation.
- tests/: host logs, sanitizers, Linux preflight, SFO and package integrity.

## Reproduction
On x86-64 Linux: `make test`. Install OpenOrbis v0.5.4 release
(https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4),
LLVM clang/lld (19.1.7 used), then set OO_PS4_TOOLCHAIN and run:
```sh
make ps4 PS4_CC=clang-19 PS4_LD=ld.lld-19
```
Debian 13 older PkgTool runtime needed DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
and isolated libssl1.1 only for packaging. Never downgrade/replace system TLS.
Missing SDK files must be obtained from the official release, not cloned
source alone. SDK includes right.sprx supplied by its sample.
Validate using SDK bin/linux/PkgTool.Core pkg_validate, extract with debug
passcode of 32 zeroes and compare eboot.bin. See README for full steps.
Use a fresh directory for host tests; do not run downloaded binaries on PS4
native OS without compatibility validation.

## Evidence and open gates
- Host test PASS, max relative energy drift about 1e-6. ASan/UBSan pass
  (LeakSanitizer unavailable under ptrace); standalone UBSan pass.
- Native compile/link/SELF conversion/PKG build PASS. All 28 integrity
  checks passed; extracted eboot.bin and right.sprx matched input.
- Official Linux client 8.1.18 --version and --info PASS on development
  host only; no work units acquired. Use latest official version when testing.
- Alpha 0.1 physical load FAIL (owner report; exact stage/code pending).
  Alpha 0.2 install, launch and consent dialog PASS, crash on Yes. Alpha 0.3
  runtime, report, real Linux boot, core execution,
  accepted work and thermal performance remain NOT VERIFIED.
- User wants native PKG, not just a remote Web Control client or Linux-only
  workaround. Linux is only a feasibility baseline.

## Upstream findings
Folding@home modern donor client (GPL-3.0-or-later) is open source.
Source inspected at commit 7c4363ae7981ece320047e26200fc244442a91bf.
https://github.com/FoldingAtHome/fah-client-bastet
https://github.com/FoldingAtHome/fah-web-client-bastet
https://github.com/cauldrondevelopmentllc/cbang
https://foldingathome.org/about/open-source
https://foldingathome.org/download/
https://github.com/gromacs/gromacs
https://github.com/openmm/openmm

Key paths in fah-client-bastet:
- src/fah/client/OS.cpp: Windows/macOS/Linux implementations, no Orbis.
- src/fah/client/Core.cpp: verifies package SHA-256, certificate/key usage
  and signature before extracting and running signed computation core.
- src/fah/client/CoreProcess.cpp: executes separate core using CBang
  Subprocess, controls stop and restart.
- src/fah/client/Unit.cpp: assignment, requests, verified WU lifecycle.
- src/fah/client/App.cpp: TLS trust/identity, server, config.
- src/resources/group.json/global.json: defaults and machine resources.
- README lists cbang + SCons and dependency stack.

Upstream core source availability and signing/distribution of Orbis cores
are unresolved. Porting GROMACS/OpenMM alone won't automatically allow
legitimate assignments. Coordinate with official developers before any native
experimental work is sent to their servers. If approved core availability is
blocked, document it honestly and advance offline platform compatibility.

## Next agent tasks, in order
1. Retest Alpha 0.3; request Alpha 0.2 and 0.3 startup logs from owner.
   Record actual result in docs/HANDOFF.md.
   If report unavailable, reproduce host build and improve robust error
   handling, native logs, bounded dialog timeout, and build automation.
2. Test official portable client under already-working x86-64 PS4 Linux:
   confirm CPU flags, actual client version, limited CPU resources, GPU disabled,
   thermal monitoring; verify a real official WU only on supported platform.
3. Write upstream port feasibility matrix for CBang, POSIX APIs, threads,
   timers, filesystem, TLS, subprocess/SELF, signed core build/distribution.
   Verify against OpenOrbis headers and real hardware. Do not conflate platforms.
4. Introduce a real Orbis platform target and deterministic offline integration
   tests; prove dependencies and signed test-core execution using official
   upstream guidance. See ROADMAP gates. No live experimental submissions.
5. Maintain clean portable builds and pass-off documents each iteration.


## Latest priority: Alpha 0.4 hardware recovery
Alpha 0.3 (latest agent rebuild) failed with CE-34878-0 on physical PS4 when
running the test; the log folder was absent and remained empty when manually
created. See docs/ALPHA04.md. Alpha 0.4 uses VideoOut and Pad instead of system
dialogs and performs no filesystem writes. Native verification is pending;
do not infer root cause or mark issue #1 fixed yet. Prior emulator passes are
historical Alpha 0.3 evidence only.

Update 2026-12-23: superseded by the Alpha 0.5 section at the top. The owner
recovered the Alpha 0.3 log (#1) and Alpha 0.4 passed both hardware tests but
Circle exit crashed (#2). The Alpha 0.5 branch adds startup logging, report
status and safe exit; real PS4 test pending.
