# Alpha 0.2 launch recovery — 2026-12-19

## Report
Owner on GoldHEN / PS4 14.02 reported Alpha 0.1 "failed to load said
corrupted data redownload it". Record as FAIL on physical load, not a
confirmed installation or signing failure. Exact CE code, console model,
GoldHEN state and transfer hash are unknown. Do not claim a proven cause.

## Candidate changes
- SFO APP_VER and VERSION now 01.00 for a full base game app, independently
  from project Alpha 0.2. Same title and content ID.
- Include libc.prx and libSceFios2.prx from the official OpenOrbis v0.5.4
  dialogs sample, matching its GP4 inputs; do not fetch random system modules.
- Close finished message dialog before retrieving result, matching SDK sample.
- Add best-effort stage logging to /data/FoldPS4/alpha-0.2-launch.txt.
- Keep numerical workload unchanged and offline. No actual folding or network.

These are reference-sample alignment changes, NOT a confirmed root cause.
Host and QEMU tests passed; native build and 28 package integrity checks
passed; extracted executable, right.sprx and both modules match build inputs.
No hardware or shadPS4 guest test yet for this candidate.

Candidate: FoldPS4-Alpha-0.2-Launch-Recovery.pkg
Size: 6619136 bytes
SHA256: ac2cc07ee6be0b45bb552587c10a085e3f9810312c3c40ace2dfb38586851697
Title ID: FOLD00001; Content ID: IV0000-FOLD00001_00-FOLDPS4ALPHA0001
Original Alpha 0.1 release is unchanged. The 0.2 candidate is separately delivered.

## Console test
1. Confirm GoldHEN is active and another known-working homebrew app launches.
   Do not update firmware or rebuild the database to test this package.
2. Confirm candidate PC SHA256 with PowerShell:
   Get-FileHash .\FoldPS4-Alpha-0.2-Launch-Recovery.pkg -Algorithm SHA256
3. Delete only the old FoldPS4 app tile, then install new full app from USB.
   Preserve /data/FoldPS4 if it exists.
4. Start app. Note installation success, precise failure stage and CE error.
   If prompted, choose Yes and photograph test report.
5. Retrieve /data/FoldPS4/alpha-0.2-launch.txt and compatibility.txt via FTP
   if present. Startup log includes a main-entered marker and return codes.
   No log does NOT prove a pre-main failure (the write may also have failed).

## If launch still fails
Compare actual installed metadata, executable SELF authentication and OELF
segments with a known-working OpenOrbis homebrew built for this firmware.
Use a separate minimal reference-sample launch probe with its own title ID if
needed to isolate packaging vs runtime. Capture shadPS4 guest logs on local
Vulkan-capable desktop, but don't equate emulator success with real console
success. Do not broaden privileges, change firmware or bypass scientific core
integrity checks. Stop feature work until launch is demonstrated.


## Subsequent physical result
Owner confirmed Alpha 0.1 installation succeeded, then failure at launch.
Alpha 0.2 installation, launch and consent dialog succeeded. Pressing Yes
caused CE-34878-0. See RUNTIME_RECOVERY.md for the next diagnostic.
