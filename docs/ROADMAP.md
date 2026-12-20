# Milestones and acceptance criteria

| Milestone | Deliverables | Acceptance criteria |
|---|---|---|
| Alpha 0.3 — runtime recovery | Isolate consent transition and conservative numeric test | Built, host/PKG checks PASS, hardware retest pending |
| Alpha 0.2 — launch recovery | Correct sample packaging and add startup breadcrumbs | Install/launch/dialog PASS; crash CE-34878-0 on Yes |
| Alpha 0.1 — diagnostic | Native offline CPU and numeric probe | Host PASS, PKG built and validated; physical load FAIL (corrupted data) |
| Emulator infrastructure | QEMU feature checks, separate shadPS4 staging, automated runner | QEMU PASS (3 profiles), validator PASS (10 tests), initial GitHub Actions PASS, native stages compile; shadPS4 runtime blocked by cloud presentation; desktop test needed |
| Alpha 0.2 — hardware validation | Native report, reliable dialog and error handling, platform capability matrix | Owner confirms install, launch, test, report, close on real PS4; record model/firmware |
| Alpha 0.3 — Linux baseline | Official CPU-only client on supported PS4 Linux | Genuine official work unit completion/upload confirmed by official client; temperature and deadline viability measured |
| Alpha 0.4 — native backend feasibility | CBang/OS abstraction and required libraries, thread/timer/filesystem/TLS/process tests | Real Orbis target works without OS spoofing; signed distribution plan agreed with upstream |
| Alpha 0.5 — scientific engine validation | Authorized CPU core, reproducible reference cases, failure recovery/checkpoint tests | Upstream-approved test mode and reference tolerances pass; no fake results or live experiment submissions |
| Alpha 0.6 — native client | Work assignment and signed core lifecycle, persistence, stop/finish | Genuine approved work unit accepted by server, stable behavior across reboot and connectivity loss |
| Alpha 0.7 — graphical interface | Gamepad controls, live genuine progress, account/team, log and status, original design | UI shows actual verified backend data, controls work locally, no unsupported claims |
| Alpha 0.8 — optional GPU | Investigate PS4 GCN compute capabilities and validated supported core | Numerical parity and stability; abandon GPU route if unsupported; do not promise it |
| Beta 1 | Signed/verified package assets, install/update guide, QA matrix, community documentation | Tested on hardware variants; opt-in resource management, clear independent project attribution |

Safety: maintain upstream cryptographic validation, use official assignment
protocol, never spoof hardware or upload unvalidated science, respect donor
choice and stop controls. No background folding by default. Console temperature
monitoring and validated workload limits are prerequisites to prolonged use.

Non-goals: rewriting original Sony PS3 app, pretending a visualization is a
scientific engine, using the console for mining, or distributing third-party
proprietary components.
