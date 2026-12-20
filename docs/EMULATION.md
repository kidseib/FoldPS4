# FoldPS4 development testing without a console

This infrastructure tests the offline diagnostic, not Folding@home work,
GoldHEN, actual thermals, GPU compute, or a successful real PS4 installation.
The existing v0.1.0-alpha release remains unchanged.

## 1. Automated host and CPU feature tests

On Debian 13 x86-64 (or a suitable WSL2/Linux distribution):
```sh
sudo apt-get install build-essential python3 qemu-user
make test test-tools
make test-qemu
```
Use QEMU 10.x (tested 10.0.13); older builds may lack required CPU flags.
If installed elsewhere set `QEMU=/path/to/qemu-x86_64` on make.
The host and static QEMU probe builds deliberately use baseline x86-64
instructions with Jaguar scheduling (`-march=x86-64 -mtune=btver2`).
Using `-march=native` might emit AVX2 from newer desktop processors.
Any optional AVX computation must first check CPUID and OS-saved register state.

The QEMU user-mode matrix includes:
- max,avx2=off,fma=off,bmi2=off: approximates a Jaguar feature restriction.
- qemu64: SSE2 fallback without AVX/SSE4.1.
- max,avx=off,avx2=off,fma=off,f16c=off,bmi2=off: SSE4.1 without AVX.

Three actual emulated runs matched expected instruction flags and passed the
2M-step numerical check with drift 1.00000002e-06. Ten validator unit tests
passed. The feature mask is not an exact CPU, chipset, clock or memory model.
The guest binary here is Linux, not an Orbis executable. Do not use QEMU timings
to estimate console throughput. Evidence: tests/qemu-matrix.txt.

## 2. shadPS4 (graphical smoke test)

Get official shadPS4: https://github.com/shadps4-emu/shadPS4/releases
(version 0.21.0 inspected and attempted). It executes x86 CPU instructions
on the host and implements console APIs; it does not emulate GoldHEN 14.02 or
the exact Jaguar hardware. It is distinct from the QEMU feature restrictions.

Install the OpenOrbis SDK and LLVM as in README, then on Linux:
```sh
make shad-stage shad-smoke-stage
```
The full UI stage uses the converted, unencrypted OELF (not the SELF or PKG)
and project's own SFO/icon. Copy the stage to a PC with a functional Vulkan
driver and desktop display. In a PowerShell terminal (adjust paths):
```powershell
$stage = (Resolve-Path ".\build\shad\FOLD00001").Path
& "C:\path\to\shadps4.exe" --override-root $stage "$stage\eboot.bin"
```
On Linux:
```sh
stage="$(realpath build/shad/FOLD00001)"
/path/to/shadps4 --override-root "$stage" "$stage/eboot.bin"
```
Choose Yes in the dialog if it appears. Inspect the emulator logs and emulated
/data/FoldPS4/compatibility.txt. Report failures honestly; no dialog or a loader
recognizing app metadata is not a successful test. No copyrighted games,
firmware or system fonts are provided. If APIs or fonts are missing, only use
your own legally obtained console files where appropriate.

## 3. Native no-dialog smoke runner (Linux)

```sh
make shad-smoke-stage
python3 tools/test-shadps4.py /path/to/shadps4 --timeout 40
```
For a Linux AppImage that cannot use FUSE, extract with its supported
`--appimage-extract` option and point the runner at the resulting AppRun.
This uses a new XDG profile for each run, launches an emulator-only Orbis
guest ELF and requires a NEW report from /data/foldps4-emulator-smoke.txt,
with valid numerical fields. It stores raw emulator logs in
build/shad-smoke-results/run-*/ and never touches the production PKG.
It returns nonzero if the emulator fails, times out without a report, or the
guest reported invalid results. Hardware-specific graphics/dialog tests are separate.
The runner itself was exercised; the positive guest execution is still pending.
Windows users can manually launch the build/shad-smoke/FOLD00001 stage using
the same PowerShell example above, replacing the stage path and inspecting
the emulator's data directory for foldps4-emulator-smoke.txt.

**Observed blocker:** shadPS4 0.21.0 recognized FOLD00001 and initialized HLE,
but the cloud environment cannot provide Vulkan presentation. Mesa lavapipe
advanced initialization to CreateSurface; SDL dummy cannot present, and Xvfb
could not establish listening sockets. No guest report was generated. The
runner correctly returned failure. See tests/shadps4-attempt.txt.
Try on a desktop with real Vulkan display support rather than treating this
as a proven application defect.

## 4. Continuous integration

The GitHub Actions workflow offline-tests.yml is designed to run host,
validator and QEMU tests on Debian 13 on push/PR/manual dispatch. Inspect
Actions for current run results. The initial run for commit 368501c passed:
https://github.com/kidseib/FoldPS4/actions/runs/50578487240.
Native builds require OpenOrbis and are independently reproducible. A rebuilt
local diagnostic package passed all 28 PkgTool integrity checks again; the
existing published release is unchanged.

## 5. Future network integration
There is no native client protocol implementation yet. Once actual transport
code exists, build isolated loopback mock assignment, download, and upload
fixtures for malformed requests, retries, TLS and signature rejection, and
checkpoint/restart. Use a separate synthetic protocol fixture identity with
no live server URLs or real donor work. Do not weaken production verification.
A mock server test does not prove actual FAH acceptance. Signed, upstream-approved
test core and scientific validation remain gates.


## Alpha 0.3
Native emulator stages use the conservative numeric-only variant by default;
CPU flags and timing are deliberately deferred. Host full CPU probe and QEMU
matrix remain unchanged in intent. Run `make test-conservative` to test the
native recovery numerical/report path on Linux. Guest execution is still unverified.
