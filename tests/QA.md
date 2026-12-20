# Build QA
- Host compiler: GCC, x86-64. Host numerical test passed (see host-probe.txt).
- Address/undefined sanitizer run passed with leak detection disabled (host environment runs under ptrace, so LeakSanitizer was unavailable).
- Standalone UBSan run passed.
- Native compiler/linker: Debian clang 19.1.7 / LLD 19.1.7, OpenOrbis v0.5.4 SDK.
- Native compilation, link, SELF conversion, SFO generation, GP4, and PKG build all completed.
- PKG validation: all 28 checks reported OK; extracted executable and right.sprx byte-match build inputs.
- Official Linux portable client v8.1.18 --version and --info completed on x86-64 build host; no folding started.
- Owner later reported Alpha 0.1 physical load failure (corrupted-data message).
  Specific error, install stage and remaining console operations are unverified.

## Emulation infrastructure update
- QEMU 10.0.13: all three feature profiles PASS; no AVX2 was reported; maximum energy drift 1.00000002e-06.
- Ten validator unit tests PASS.
- Native baseline x86-64/Jaguar-tuned production and emulator-only stages compile/link/convert. Rebuilt local PKG 28 integrity checks PASS (not a new release).
- shadPS4 v0.21.0: recognized application metadata and initialized HLE; no guest report due to Vulkan presentation failure. Result NOT VERIFIED. Runner returned nonzero as intended.
- First GitHub Actions run completed successfully for commit 368501c3ad1cb3f7f7847fefce93655f82191006: https://github.com/kidseib/FoldPS4/actions/runs/50578487240.


## Alpha 0.2 launch-recovery candidate
- 10 validator unit tests, host test, and all three QEMU CPU profiles passed.
- Native compile/link/SELF/PKG completed. 28 checks passed.
- Extracted eboot, right.sprx and both SDK sample modules byte-match inputs.
- Physical launch and shadPS4 guest execution of this candidate are not verified.
- See alpha-0.2-* logs and docs/LAUNCH_RECOVERY.md for exact hash and instructions.


## Alpha 0.3 runtime-recovery candidate
- Owner verified Alpha 0.2 install, launch, consent prompt; CE-34878-0 after Yes.
- Host full probe, conservative variant, 10 validator tests and three QEMU CPU
  profiles passed; conservative report parsed by the shad report validator.
- Native and both emulator stages build. Native probe object contains neither
  CPUID nor XGETBV and has no clock import. Native report uses integer formatting.
- 28 package checks passed; four extracted files byte-match inputs.
- Alpha 0.3 real console test pending; no emulator guest execution proven.
