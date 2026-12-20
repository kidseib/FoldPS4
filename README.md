# FoldPS4 — Alpha 0.3 runtime-recovery candidate (offline compatibility diagnostic)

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
shadPS4 v0.21.0 on a desktop RTX 3080 ran the smoke, physics and dialog stages
successfully; that is emulator evidence only, not physical PS4 success.

## Hardware status

Alpha 0.1 failed to load on the owner's GoldHEN 14.02 PS4, which reported
corrupted data. The owner confirmed Alpha 0.1 installed successfully but failed at launch.
Alpha 0.2 installed, launched and rendered the Yes/No consent dialog; pressing
Yes caused CE-34878-0. Alpha 0.3 is the unverified runtime-recovery candidate.
See [runtime investigation](docs/RUNTIME_RECOVERY.md) and
[hardware launch investigation](docs/LAUNCH_RECOVERY.md).

## Try the native build

1. Enable your existing GoldHEN on the PS4 (target test: firmware 14.02).
   Do not upgrade firmware just for this test.
2. Remove only the failed FoldPS4 app tile before reinstalling the full base app.
   Copy the new FoldPS4 Diagnostic PKG to an exFAT USB drive and install via
   Package Installer.
3. Start FoldPS4 Diagnostic and choose Yes to run the short offline test.
4. Photograph the resulting dialog, or use FTP to copy
   `/data/FoldPS4/compatibility.txt` and send back its contents. If it crashes, retrieve
   `/data/FoldPS4/alpha-0.3-launch.txt` if available.
5. Close the app normally. It does not start a background service.

The normal Linux host test reports CPU feature flags; Alpha 0.3 native
recovery deliberately defers CPUID, XGETBV and timing. It performs a bounded 2,000,000-step double-precision
velocity-Verlet integration of a simple harmonic oscillator. It measures relative
energy drift. This is a **numerical smoke test**, not protein folding, not a
Folding@home workload, and not grounds for scientific validation.

No networking, donor information, changes to system settings, firmware patching,
or continuous compute load. The only persistent writes are the report above and the Alpha 0.3 startup log.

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
