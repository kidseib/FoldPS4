# Build QA
- Host compiler: GCC, x86-64. Host numerical test passed (see host-probe.txt).
- Address/undefined sanitizer run passed with leak detection disabled (host environment runs under ptrace, so LeakSanitizer was unavailable).
- Standalone UBSan run passed.
- Native compiler/linker: Debian clang 19.1.7 / LLD 19.1.7, OpenOrbis v0.5.4 SDK.
- Native compilation, link, SELF conversion, SFO generation, GP4, and PKG build all completed.
- PKG validation: all 28 checks reported OK; extracted executable and right.sprx byte-match build inputs.
- Official Linux portable client v8.1.18 --version and --info completed on x86-64 build host; no folding started.
- No physical PS4 available: package install, dialog rendering, native numerical test, report write, Linux boot, assignment, work-unit completion and GPU support remain untested.
