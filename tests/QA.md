# Build QA
- Host compiler: GCC, x86-64. Host numerical test passed (see host-probe.txt).
- Address/undefined sanitizer run passed with leak detection disabled (host environment runs under ptrace, so LeakSanitizer was unavailable).
- Standalone UBSan run passed.
- Native compiler/linker: Debian clang 19.1.7 / LLD 19.1.7, OpenOrbis v0.5.4 SDK.
- Native compilation, link, SELF conversion, SFO generation, GP4, and PKG build all completed.
- PKG validation: all 28 checks reported OK; extracted executable and right.sprx byte-match build inputs.
- Official Linux portable client v8.1.18 --version and --info completed on x86-64 build host; no folding started.
- No physical PS4 available: package install, dialog rendering, native numerical test, report write, Linux boot, assignment, work-unit completion and GPU support remain untested.

## Emulation infrastructure update
- QEMU 10.0.13: all three feature profiles PASS; no AVX2 was reported; maximum energy drift 1.00000002e-06.
- Ten validator unit tests PASS.
- Native baseline x86-64/Jaguar-tuned production and emulator-only stages compile/link/convert. Rebuilt local PKG 28 integrity checks PASS (not a new release).
- shadPS4 v0.21.0: recognized application metadata and initialized HLE; no guest report due to Vulkan presentation failure. Result NOT VERIFIED. Runner returned nonzero as intended.
- First GitHub Actions run completed successfully for commit 368501c3ad1cb3f7f7847fefce93655f82191006: https://github.com/kidseib/FoldPS4/actions/runs/50578487240.
