# FoldPS4 — agent instructions

Read README.md, docs/HANDOFF.md, docs/ROADMAP.md, docs/EMULATION.md, docs/LOCAL_AGENT.md and tests/QA.md before editing.
The authoritative repository is https://github.com/kidseib/FoldPS4. Work on the
latest commit, inspect pending changes, avoid overwriting collaborators' work.

## Mission
Build an unofficial open-source native PS4 homebrew client that genuinely
contributes accepted scientific workloads to Folding@home. End goal: installable
GoldHEN PKG, gamepad UI, CPU folding first, optional validated GPU folding, user
consent and safe pause/finish/checkpoint behavior. No PC needed after install.

## Non-negotiable research integrity
- Alpha 0.1 failed launch; Alpha 0.2 and Alpha 0.3 crashed after Yes on
  physical PS4 (CE-34878-0). The recovered Alpha 0.3 log shows the old consent
  dialog returned false and `main` returned 0 before the numerical test.
  Alpha 0.4 passed both on-screen diagnostics on hardware, then Circle exit
  showed a crash screen and the console powered off (issue #2). Alpha 0.5 is
  the current branch candidate: same controller UI plus flushed startup log,
  report status and system-service exit (PR #3). No hardware test of Alpha 0.5
  yet. OFFLINE diagnostic only; no actual folding. Read docs/ALPHA05.md and
  docs/ALPHA04.md before implementing features.
- Never disable or bypass the upstream core SHA256, certificate, signature or
  work-unit validation. Never spoof a platform or submit test results to live
  scientific workloads. Use upstream-approved signed cores and test assignments.
- Never invent successful on-console tests, accepted WUs, points or benchmarks.
- A diagnostic test passing does not validate molecular dynamics.
- No unattended computation by default. Explicit consent, conservative CPU limits,
  stop/pause, safe shutdown; verify thermal monitoring before prolonged tests.
- Never require users to upgrade firmware merely for this app, collect credentials
  or ship copyrighted proprietary SDK/runtime files. Use OpenOrbis, official
  upstream dependencies and appropriate GPL-compatible licensing.

## Working agreement
- Start with `make test test-tools test-qemu` (Linux x86-64/QEMU 10.x);
  use `make ps4` when SDK is installed. See docs/EMULATION.md for shadPS4.
- Emulator and host tests are not actual console hardware verification.
- Preserve title ID FOLD00001 / content ID IV0000-FOLD00001_00-FOLDPS4ALPHA0001
  unless agreed migration. Increment version for releases.
- Keep source, build scripts, diagnostics, QA and docs in Git. Keep generated
  binaries out of Git; publish verified PKGs as pre-release assets.
- Test changes, report actual command outcomes, list untested scenarios.
- Update docs/HANDOFF.md and docs/ROADMAP.md with changes, blockers, exact
  next actions and commit/build identifiers before ending each run.
- For time-boxed local agents, stop starting work at 100 minutes, checkpoint,
  verify and safely hand off by 110 minutes.
