# FoldPS4 — Alpha 0.5 branch candidate (offline controller diagnostic with startup log and safe exit)

Unofficial independent research project. Not affiliated with or endorsed by Folding@home.
**This PKG does not fold proteins or send data.** It is the first executable
milestone for investigating a native PlayStation 4 Folding@home port.

## Continue development

**New coding agent?** Read [AGENTS.md](AGENTS.md), [Local agent brief](docs/LOCAL_AGENT.md), [Agent handoff](docs/HANDOFF.md),
[Roadmap](docs/ROADMAP.md), and [QA results](tests/QA.md).

Clone: `git clone https://github.com/kidseib/FoldPS4.git`

## Test without a PS4

See [emulation and automated testing](docs/EMULATION.md). Run `make test-qemu`
for offline CPU feature checks and `make shad-smoke-stage` to build a
separate emulator-only test. On Windows with LLVM 19 and OpenOrbis v0.5.4, use
`python tools/build-ps4-windows.py --pkg` and
`python tools/test-shadps4-windows.py --emulator <shadPS4.exe>` (add
`--kind physics` for the offline Lennard-Jones kernel check).
shadPS4 v0.21.0 on a desktop RTX 3080 ran the Alpha 0.5 smoke and physics
stages and reached the controller READY screen with a startup log; X/Circle
stages were not driven in the emulator. That is emulator evidence only, not
physical PS4 success.

## Hardware status

Alpha 0.1 installed but failed to launch. Alpha 0.2 and Alpha 0.3 launched
on GoldHEN 14.02 but crashed after the diagnostic was requested (CE-34878-0).
The owner later recovered the Alpha 0.3 log: the old consent dialog returned
false and `main` returned 0 before the numerical test. Earlier "no log" was
incorrect. Alpha 0.4 passed both on-screen diagnostics on the real PS4, then
Circle exit showed a crash screen and the console powered off
([issue #2](https://github.com/kidseib/FoldPS4/issues/2)).
Alpha 0.5 keeps the Alpha 0.4 VideoOut + Pad UI and adds a disk-flushed
startup log, report save status and a system-service exit path. It is on
branch `alpha-0.5-safe-exit` in [PR #3](https://github.com/kidseib/FoldPS4/pull/3)
and has NOT been tested on physical hardware. Not an official release.
See [Alpha 0.5 notes](docs/ALPHA05.md), [Alpha 0.4 notes](docs/ALPHA04.md) and
[issue #1](https://github.com/kidseib/FoldPS4/issues/1).

## Try the native build

1. Enable your existing GoldHEN; do not upgrade firmware.
2. Remove only the previous FoldPS4 app and install the Alpha 0.5 branch
   tester PKG (hash and path in [docs/ALPHA05.md](docs/ALPHA05.md)). It is not
   an official release.
3. On the READY screen press X to run a short integer test.
4. At INTEGER PASS press X again for the bounded double-precision oscillator.
5. Photograph DIAGNOSTIC PASS/FAIL and the report hint. Press Circle once and
   note if the app returns to the menu safely, freezes, or crashes. Test once;
   do not repeat a crash.
6. Copy `/data/FoldPS4/alpha-0.5-launch.txt` and
   `/data/FoldPS4/compatibility.txt` to your PC and send them with the photo.
   If the primary path failed, the log records the fallback path; check
   `/data/FoldPS4-alpha-0.5-launch.txt`, `/data/FOLD00001/alpha-0.5-launch.txt`,
   `/temp0/FoldPS4/alpha-0.5-launch.txt` or `/temp0/FoldPS4-alpha-0.5-launch.txt`.
   If the app shows CONTROLLER ERROR, close it normally with the PS button.

The host full CPU probe and emulator-only Lennard-Jones test remain separate.
The native recovery test doesn't use CPUID, XGETBV, floating-point formatting
or clock calls. The oscillator is not actual folding or scientific validation.

## Actual folding experiment under PS4 Linux

This requires separately installed, functioning x86-64 Linux on the console;
this archive DOES NOT install Linux. Verify your exact PS4 model, southbridge,
firmware and Linux loader compatibility first. Booting native PS4 OS and running
the PKG is a separate experiment.

1. In Linux, obtain the current official x86-64 tarball from
   https://foldingathome.org/download/ and extract it.
2. In a terminal in this source folder, run:
   `bash tools/linux-fah.sh preflight /absolute/path/to/fah-client`
3. To start the official client (separate state directory, local Web Control):
   `bash tools/linux-fah.sh run /absolute/path/to/fah-client`
4. Open https://app.foldingathome.org/ **in the PS4 Linux browser**, use
   Machine Settings to check 2 CPU threads and disable all GPUs before starting.
   Ensure the client is paused until these settings are applied. Saved settings
   may override CLI defaults. Start only while you can monitor heat, stability,
   and the deadline; pause if problems occur.
5. A completed/uploaded official work unit must be confirmed by the client logs
   and server/account status. No work unit was fetched during development.

Linux preflight tested using official v8.1.18 tarball on a development Linux host
only; the download page may offer a newer preferred stable release. No actual
PS4 Linux run was available. GPU compute support and deadline viability have
not been established.

## Rebuild source

Host: `make test` on x86-64 Linux.
Native: install OpenOrbis v0.5.4 and LLVM clang/lld (build used LLVM 19), set
`OO_PS4_TOOLCHAIN` to the SDK root, then run `make ps4`.
Optional `PS4_CC` and `PS4_LD` override compiler and linker.
PkgTool.Core's older runtime required DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
and a local OpenSSL 1.1 compatibility library on the Debian 13 build machine.
Do not replace your system OpenSSL or install obsolete libraries globally.
Only package build tools need that environment.

## Native port plan and upstream dependency

- Official client: https://github.com/FoldingAtHome/fah-client-bastet
  (inspected commit 7c4363ae7981ece320047e26200fc244442a91bf).
- Official client architecture: `src/fah/client/OS.cpp` selects its Linux,
  macOS or Windows OS implementation. `Core.cpp` verifies download SHA-256,
  certificate, key usage and signature. `CoreProcess.cpp` runs the verified
  executable through CBang Subprocess. Client and scientific engine are separate.
- Port CBang (https://github.com/cauldrondevelopmentllc/cbang) platform adapters,
  filesystem and process management, TLS, timers and threading. Implement a
  real PS4 platform target; don't claim to be Linux.
- Ask upstream for a supported test assignment environment, core ABI/build
  guidance, and a signed CPU-core distribution for Orbis. Do not spoof the OS,
  weaken signatures, substitute a local simulator, or use the live servers to
  validate experimental numerical output.
- Validate approved scientific engine results against upstream reference cases,
  including restart, precision, error handling, performance and deadlines.
- Only then opt into approved CPU work units, build the full controller UI,
  and pursue GPU compute support. No autonomous compute on someone else's console.

This original diagnostic source is released GPL-3.0-or-later.
The OpenOrbis dialog ABI initialization is adapted from the OpenOrbis sample
(GPL-3.0); source and license are available at
https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain.
The SDK and official Folding@home binary are not redistributed in the source ZIP.
