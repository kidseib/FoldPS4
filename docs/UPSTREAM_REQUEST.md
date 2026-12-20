# Upstream request draft — Folding@home

Status: draft for the project owner to send. Nothing in this file was posted or
emailed by a coding agent. No live Folding@home server was contacted.

Project: FoldPS4, an unofficial open-source native PS4 homebrew client
(GPL-3.0-or-later), https://github.com/kidseib/FoldPS4
Current state: offline compatibility diagnostic only. It does not fold, does
not use the network and does not claim any Folding@home affiliation.

## What exists and is verified

- Native PS4 PKG for a bounded offline harmonic-oscillator diagnostic and CPU
  probe (Alpha 0.1 release unchanged; Alpha 0.2 installed and launched on a
  GoldHEN 14.02 console, showed the consent dialog, then crashed CE-34878-0
  after Yes; Alpha 0.3 runtime-recovery candidate is pending a console retest).
- Emulator evidence only: shadPS4 0.21.0 on Windows with an RTX 3080 executed
  the smoke, dialog and a Lennard-Jones 12-6 velocity-Verlet kernel stage
  (including a checkpoint/restart equivalence check);
  QEMU feature-mask profiles and 23 unit tests pass in Debian 13 CI.
- Upstream sources inspected at fah-client-bastet commit
  7c4363ae7981ece320047e26200fc244442a91bf (OS.cpp, Core.cpp, Unit.cpp,
  Cores.cpp, tests/TESTING.md).

Observed upstream facts that define our gates:

- `src/fah/client/OS.cpp` selects only Windows, macOS or Linux; there is no
  Orbis platform target.
- `Core::downloadResponse` verifies the core package SHA-256, then calls
  `app.check(cert, "", sig, hash, usage)` with `core` / `core<type>` key usage
  before decompressing, making the core executable and running it separately.
- `Unit::writeRequest` sends `os.type`, `os.version`, `os.memory`, a CPU block
  (vendor, signature, family, model, stepping, CPUID feature words, CPU count),
  GPU resources and `project.beta` to the assignment server; an assignment
  supplies core URL, work-server URL, min/max CPUs, timeout and deadline.
- `tests/TESTING.md` lists replaceable isolation points: `assignment-servers`
  and `api-server` options, core URLs from the assignment response, and
  `cores/...` execution.

## Questions for the Folding@home developers

1. Platform support: what `os.type` / client-version values, if any, are
   acceptable for an experimental native PS4 (Orbis) CPU client? We will not
   spoof Linux, Windows or macOS or bypass integrity checks. Is there a
   documented process to register a new platform, or should this work stay
   offline until such a platform is approved?
2. Test assignments: is there an approved test/sandbox assignment environment
   (test project, beta project key, or staging servers) for a new client
   implementation that would not send experimental data to production research
   projects?
3. CPU core distribution: are there signed CPU cores (or a planned signed
   distribution) for Orbis / FreeBSD-12-ELF userland produced with OpenOrbis?
   If not, what core ABI, build guidance and signing process would you require
   before a core could be distributed for PS4?
4. Core contract: for CPU cores, which command-line arguments, working files,
   stdout/exit-code conventions, checkpoint/restart behavior and reference
   test cases/tolerances should a host implement to validate results before
   requesting work?
5. Reference validation: which deterministic reference inputs and expected
   outputs/tolerances are approved for verifying a CPU core port without using
   live work units?

## Our commitments

- Keep upstream SHA-256, certificate/key-usage and signature verification
  intact; never spoof platform, hardware or results.
- Never submit unvalidated data, never send experimental output to live
  research projects, and never use the production assignment servers for
  testing.
- Label all offline numerical kernels (for example our Lennard-Jones 12-6
  velocity-Verlet check) as numerical validation only, not as Folding@home
  science or an approved core.
- Ask for and respect explicit donor consent, conservative CPU limits, safe
  pause/stop and thermal checks before any prolonged compute on a console.
- Keep PS4 title ID FOLD00001 and content ID
  IV0000-FOLD00001_00-FOLDPS4ALPHA0001 until an agreed migration.

## Feasibility matrix (summary)

| Area | Upstream dependency | FoldPS4 status |
|---|---|---|
| Platform target in CBang/OS | Linux/Windows/macOS only | Not started; needs approved OS identity |
| TLS and assignment protocol | OpenSSL/CBang + server protocol | Not implemented; offline mocks only after real transport code exists |
| Filesystem, threads, timers | CBang + POSIX-like Orbis libs | Offline probes only (clock id finding in tests/shadps4-windows.txt) |
| Core verification and process launch | SHA-256 + certificate/signature + signed executable | Not started; requires signed Orbis core guidance |
| CPU numerical kernel | Approved scientific core | Offline LJ 12-6 kernel check PASS on host CI and shadPS4; not an approved core |
| Hardware baseline | Real console stability | Alpha 0.2 launch OK, CE-34878-0 after Yes; Alpha 0.3 retest pending |
