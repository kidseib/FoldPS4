# Alpha 0.3 runtime recovery (2026-12-19)

Owner on PS4 GoldHEN 14.02 reports Alpha 0.1 installed but failed at launch.
Alpha 0.2 installed, launched and displayed the consent dialog. After choosing
Yes it crashed with blue screen CE-34878-0 (generic application crash).
No numerical result or startup log provided yet. Crash location not confirmed.

## Recovery build
- Preserve Alpha 0.2 package structure, title/content identity, SDK modules and SFO.
- Log before/after dialog completion, get-result, termination, consent return,
  numeric stages, report formatting/saving, result dialog and exit.
- Read message result while status is FINISHED, before termination; avoid
  extra close on already completed dialog. Result buffer has extra aligned
  zeroed padding as a defensive measure; not evidence of a confirmed ABI bug.
- Keep numeric loop identical. Native compile defines FOLD_CONSERVATIVE:
  skip CPUID/XGETBV and clock_gettime, report feature/timing values as deferred;
  avoid floating-point varargs by rendering rounded decimal energy drift
  with integer arguments. The Linux host full feature probe remains unchanged.
- Add make test-conservative and validate the decimal report. No actual folding.

Candidate: FoldPS4-Alpha-0.3-Runtime-Recovery.pkg
Size: 6619136 bytes
SHA256: 42a1fc58edc8385a68eb7aec26c763ba51b0c9feec2239c0870b1223b6b00a7c
Tests: host/full, conservative variant, report validator, 10 unit tests,
3 QEMU profiles, native package and two emulator stage builds, all 28
PKG checks, 4 file byte comparisons. No physical or guest launch proof yet.

## Owner test
1. If possible, retrieve /data/FoldPS4/alpha-0.2-launch.txt and
   compatibility.txt via GoldHEN FTP. Keep these existing files.
2. Delete only old FoldPS4 app tile, confirm GoldHEN active, install new full PKG.
3. Launch, press Yes. Photograph result or record exact error and stage.
4. Retrieve /data/FoldPS4/alpha-0.3-launch.txt and compatibility.txt via FTP.
   No log does not prove failure before main because file writing may fail.
   The alpha 0.3 report should explicitly say CPU flags and timing are deferred.
5. If crash happens, isolate last log marker. If result dialog is the problem,
   use report alone first. If get-result/terminate fails, reduce to known-good
   SDK dialog sample. If probe fails, isolate baseline math and callback/logging.
   If passes, restore CPUID, OS AVX verification, timing, and display formatting
   separately, with hardware evidence at each step. Don't update firmware/reset.

Official CE error description: https://www.playstation.com/en-us/support/error-codes/ps4/ce-34878-0/
