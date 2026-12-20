# Agent handoff — 2026-12-19 / Alpha 0.3 runtime-recovery candidate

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
