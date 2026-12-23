# Local-agent continuation brief — Windows + PS4

Repository: https://github.com/kidseib/FoldPS4
Current public release: https://github.com/kidseib/FoldPS4/releases/tag/v0.1.0-alpha
Last verified code commit before this documentation update:
`368501c3ad1cb3f7f7847fefce93655f82191006`.

## Goal and constraints

Develop **a native installable PS4 Folding@home client** that eventually runs
legitimate, accepted scientific CPU work units, not a PC remote-control client,
fake simulator, or Linux-only final product. Linux is a feasibility baseline.
No experimental work may be sent to live Folding@home servers. Never bypass
signatures, TLS, platform validation or integrity checks. Scientific core
distribution and reference validation require upstream cooperation.
Do not collect donor secrets, require a PS4 firmware update, copy proprietary
PS4 system files into Git, or install unknown software. Ask before installing
dependencies, modifying local system settings, or starting sustained compute.

## Known test environment

The owner reported Windows 11, Ryzen 5 7600, RTX 3080, 32 GB RAM, and a
GoldHEN PS4 on firmware 14.02. Verify the actual PC and console model before
assuming these are still current. The PC's modern CPU has features the Jaguar
does not; the shadPS4 guest inherits the host CPU. The actual PS4 is the final
authority for compatibility, thermal behavior and performance.

## Preparation

1. Open the user's existing local project checkout if one exists. Otherwise
   clone from GitHub into a user-approved local workspace. Check `git status`,
   fetch/inspect origin/main, and do not overwrite another agent's uncommitted
   work. Use a branch if necessary.
2. Read AGENTS.md, README.md, docs/HANDOFF.md, docs/ROADMAP.md,
   docs/EMULATION.md, and tests/QA.md. Keep the original alpha package available.
3. Reproduce `make test test-tools test-qemu` in x86-64 Linux or WSL2 with
   QEMU 10.x. The first GitHub Actions run passed:
   https://github.com/kidseib/FoldPS4/actions/runs/50578487240
   Do not reimplement completed tests or assume CI is always green.
4. Check whether OpenOrbis v0.5.4 and LLVM are installed. Follow the repo's
   build instructions. Use official downloads only. Keep WSL/desktop files
   in a normal editable development workspace. No proprietary SDK is needed.
   If the older PkgTool requires OpenSSL 1.1, isolate that packaging dependency;
   never replace system OpenSSL or change global security settings.

## Priority A: execute the native guest using shadPS4

This is the first useful local-PC task. Cloud testing stopped during Vulkan
presentation initialization despite working software Vulkan; it never ran the
native application. The owner's desktop GPU/display should be tested, not assumed
to work.

- Obtain official shadPS4 core (v0.21.0 was investigated) and compatible
  launcher if needed from https://github.com/shadps4-emu/shadPS4/releases.
  Verify the supported CLI using `--help`. Use the actual core executable,
  not an installer or frontend accidentally.
- In WSL/Linux run `make shad-smoke-stage shad-stage` with OO_PS4_TOOLCHAIN
  and valid LLVM. Follow docs/EMULATION.md. Copy both staged folders to a
  Windows-accessible local location; do not put test binaries in source Git.
- Start with the **no-dialog smoke** stage. The executable is converted
  OpenOrbis OELF (not a packaged SELF). Use the correct absolute root:
  ```powershell
  $stage = (Resolve-Path ".\build\shad-smoke\FOLD00001").Path
  & "C:\actual\path\to\shadps4.exe" --override-root $stage "$stage\eboot.bin"
  ```
  Adapt the example to actual paths. Before launching, ensure that no stale
  report could be mistaken for a new one. Prefer a fresh isolated emulator
  profile where supported; otherwise archive the prior test report, don't
  delete other user data. Do not change existing emulator settings globally.
- Look for a fresh `/data/foldps4-emulator-smoke.txt` in the emulator data
  mapping. Confirm the report contains the offline marker, PASS, 2,000,000
  steps and finite relative energy error below 3e-6. Log paths, emulator
  version, exit status, actual GPU/driver, and observed errors. A loader
  accepting metadata alone is NOT a successful guest execution.
- Next launch the actual dialog stage from `build/shad/FOLD00001`, choose
  Yes, and verify report output at `/data/FoldPS4/compatibility.txt`.
  Record dialog, completion and normal exit. Missing emulator HLE/system font
  support must not automatically be treated as an actual console defect.
- If a Windows automated harness is added, use fresh reports, timeout, logs,
  explicit PASS assertions, nonzero failure statuses and separate profiles.
  The existing automated shadPS4 runner is Linux-only. No actual PS4 tests
  are proven by shadPS4. Do not fabricate screenshots or pass claims.

## Priority B: owner's console feedback

Owner reported Alpha 0.1 failed to load with corrupted data on GoldHEN 14.02.
Alpha 0.2 launch passed, consent dialog displayed, then CE-34878-0 on Yes.
Prioritize Alpha 0.3 retest and [RUNTIME_RECOVERY.md](RUNTIME_RECOVERY.md)
before feature work.
If the owner supplies a screenshot or `/data/FoldPS4/compatibility.txt`,
record the exact results in docs/HANDOFF.md and tests/QA.md. Ask for model,
firmware, launch/dialog/return status as needed. If unavailable, continue
offline compatibility work; don't mark console test as passed or block on it.

## Priority C: native backend feasibility

Inspect real upstream sources at the references in docs/HANDOFF.md. Identify
dependencies and implementation gaps in CBang/OS adaptation, TLS, timers,
threads, file I/O, process/SELF execution, and signed computation core
distribution. Prioritize bounded offline platform probes and buildable code;
do not create a pretend client or promise a viable core until it is proven.
Add deterministic tests as components are implemented. Design separate local
mock fixtures ONLY for real transport code, isolated from official servers.
A genuine Folding@home WU requires supported platform/approved signed core,
valid results, and upstream acceptance. The native CPU goal is the priority;
GPU acceleration and controller-friendly UI come afterward.

## Exit rules and handoff

Time-box local runs to 110 minutes total. At 100 minutes stop starting new
work. Preserve a buildable state, rerun relevant tests, save logs with secrets
and unnecessary machine-specific paths removed, and update HANDOFF.md,
ROADMAP.md and QA.md with actual results and exact next tasks. Commit coherent
changes (avoid overwriting collaborators); push if authorized/available and
record commit SHA and CI result. For a new tested build, increment version,
keep FOLD00001, verify PKG, and publish only an accurately labeled pre-release
if publishing is requested. Never overwrite Alpha 0.1 silently. Do not claim
production-ready folding until genuine approved research output is verified.

## Quick agent prompt

Continue https://github.com/kidseib/FoldPS4. Read AGENTS.md and all of
docs/LOCAL_AGENT.md, HANDOFF.md, ROADMAP.md, EMULATION.md and tests/QA.md.
Start by investigating the Alpha 0.1 launch failure and testing the Alpha 0.2
recovery history and Alpha 0.3 candidate, then the native smoke/GUI stages with shadPS4 on this
Windows PC. Verify real reports, not just a successful load. Then advance
native backend feasibility with real offline platform probes and tests.
Preserve research integrity, work in bounded milestones, and leave updated
handoff and QA documentation, exact commit and reproducible commands. Stop
starting new work at 100 minutes and finish cleanly by 110 minutes.


## Alpha 0.5 continuation
Read docs/ALPHA05.md, PR #3, issues #1 and #2. The owner later recovered the
Alpha 0.3 log: the old dialog returned false and main returned 0 before the
numeric test. Alpha 0.4 passed both on-screen tests on the real PS4, then
Circle exit showed a crash screen and the console powered off (issue #2).
Branch `alpha-0.5-safe-exit` keeps the Alpha 0.4 controller UI and adds a
flushed startup log with fallbacks, report save status and a system-service
exit path. Next: the owner tests the Alpha 0.5 branch candidate once and sends
`/data/FoldPS4/alpha-0.5-launch.txt`, `compatibility.txt` and a photo. Do not
publish an official PKG until the hardware result and PR review are complete.

## Alpha 0.4 continuation
Read docs/ALPHA04.md and issue #1. Alpha 0.3 again failed on the real console,
with no entry in the manually created log folder. The next test is the
controller-screen Alpha 0.4 candidate. Maintain offline-only scope until
physical numerical and exit behavior is proven.
