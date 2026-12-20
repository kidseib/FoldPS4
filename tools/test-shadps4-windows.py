#!/usr/bin/env python3
"""Run an emulator-only FoldPS4 stage in an isolated Windows shadPS4 profile.

Kinds:
  smoke    build/shad-smoke/FOLD00001  -> /data/foldps4-emulator-smoke.txt
  physics  build/shad-physics/FOLD00001 -> /data/foldps4-emulator-physics.txt

Portable mode is used: shadPS4.exe is hardlinked (or copied) into a fresh
run directory that contains a "user" folder, so the emulator writes its
config, logs and the emulated /data report inside that directory only. The
default %APPDATA%/shadPS4 profile is read once to seed config.json but is
never modified.

Pass criteria: a new report file appears in the isolated profile, it passes
the shared report validator, the emulator log shows the guest pass marker and
the guest exit status 0. shadPS4 0.21.0 was observed to return process exit
code 0x80000003 (STATUS_BREAKPOINT, from its "exit: Unreachable code!" path)
after the guest exits 0, so the process code is recorded, not used as the
only pass signal. shadPS4 0.21.0 also stalled on the first launch inside a
new portable profile (after its "Run:" line, before mounting /app0); a second
launch in the same profile worked. The runner therefore does a short warm-up
launch that may be stopped, then one full attempt. This is emulator evidence,
not physical PS4 evidence.
"""
import argparse
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

KINDS = {
    "smoke": {
        "stage": "build/shad-smoke/FOLD00001",
        "report": "data/foldps4-emulator-smoke.txt",
        "marker": "FOLDPS4_EMULATOR_SMOKE_PASS",
        "validator": "test-shadps4.py",
        "function": "validate_report",
    },
    "physics": {
        "stage": "build/shad-physics/FOLD00001",
        "report": "data/foldps4-emulator-physics.txt",
        "marker": "FOLDPS4_PHYSICS_CHECK_PASS",
        "validator": "test-lj.py",
        "function": "validate_physics_report",
    },
}


def load_validator(filename, function):
    path = Path(__file__).resolve().with_name(filename)
    spec = importlib.util.spec_from_file_location("foldps4_validator", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return getattr(module, function)


def validate_guest_log(text, marker):
    if marker not in text:
        raise ValueError("guest pass marker missing from emulator log")
    if "Exiting with status code 0" not in text:
        raise ValueError("guest exit status 0 missing from emulator log")
    return True


def validate_smoke_log(text):
    return validate_guest_log(text, "FOLDPS4_EMULATOR_SMOKE_PASS")


def prepare_profile(run_dir, emulator, timeout=20):
    profile = run_dir / "shadPS4"
    profile.mkdir(parents=True, exist_ok=True)
    user = profile / "user"
    user.mkdir(exist_ok=True)
    local_exe = profile / emulator.name
    try:
        os.link(emulator, local_exe)
    except OSError:
        shutil.copyfile(emulator, local_exe)
    config = Path(os.environ.get("APPDATA", "")) / "shadPS4" / "config.json"
    if config.is_file():
        shutil.copyfile(config, user / "config.json")
    else:
        # First launch initializes the portable profile; stop once config exists.
        subprocess.run([str(local_exe), "--help"], cwd=profile,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                       timeout=timeout, check=False)
    if not (user / "config.json").is_file():
        raise ValueError("emulator did not initialize an isolated config.json")
    return profile, local_exe, user


def launch_attempt(profile, exe, stage, report, log, timeout, report_validator):
    command = [str(exe), "--override-root", str(stage), str(stage / "eboot.bin")]
    with log.open("w", encoding="utf-8", errors="replace") as handle:
        process = subprocess.Popen(command, cwd=profile, stdout=handle,
                                   stderr=subprocess.STDOUT)
        deadline = time.monotonic() + timeout
        while process.poll() is None and time.monotonic() < deadline:
            if report.is_file():
                try:
                    report_validator(report.read_text())
                    process.wait(timeout=5)
                    break
                except (ValueError, OSError, subprocess.TimeoutExpired):
                    pass
            time.sleep(0.2)
        timed_out = process.poll() is None
        if timed_out:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
    return process.returncode, timed_out


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--emulator", default=os.environ.get("SHADPS4", "shadPS4.exe"))
    parser.add_argument("--kind", choices=sorted(KINDS), default="smoke")
    parser.add_argument("--stage", default="")
    parser.add_argument("--timeout", type=int, default=60)
    parser.add_argument("--warmup-timeout", type=int, default=12)
    parser.add_argument("--output", default="build/shad-smoke-results")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("this runner targets Windows; use tools/test-shadps4.py on Linux")
    if not 5 <= args.timeout <= 300:
        parser.error("--timeout must be 5-300 seconds")
    if not 1 <= args.warmup_timeout <= 120:
        parser.error("--warmup-timeout must be 1-120 seconds")
    kind = KINDS[args.kind]
    emulator = Path(args.emulator).resolve(strict=True)
    stage = Path(args.stage or kind["stage"]).resolve(strict=True)
    for child in ("eboot.bin", "sce_sys/param.sfo"):
        if not (stage / child).is_file():
            parser.error(f"missing staged {child}; run tools/build-ps4-windows.py")
    report_validator = load_validator(kind["validator"], kind["function"])
    out = Path(args.output).resolve()
    out.mkdir(parents=True, exist_ok=True)
    base = time.strftime("run-%Y%m%d-%H%M%S")
    run_dir = out / base
    suffix = 1
    while run_dir.exists():
        suffix += 1
        run_dir = out / f"{base}-{suffix}"
    run_dir.mkdir(parents=True)
    try:
        profile, exe, user = prepare_profile(run_dir, emulator)
        report = user / kind["report"]
        warmup_log = run_dir / "warmup.log"
        log = run_dir / "emulator.log"
        print(f"Running isolated shadPS4 ({args.kind}); log: {log}", flush=True)
        if not report.is_file():
            # A first portable launch can stall before mounting /app0.
            returncode, timed_out = launch_attempt(profile, exe, stage, report,
                                                   warmup_log, args.warmup_timeout,
                                                   report_validator)
            if not report.is_file():
                print(f"Warm-up launch did not finish (exit={returncode}, "
                      f"timeout={timed_out}); retrying in the same profile", flush=True)
        if not report.is_file():
            returncode, timed_out = launch_attempt(profile, exe, stage, report,
                                                   log, args.timeout, report_validator)
        else:
            timed_out = False
            log_text = log.read_text(encoding="utf-8", errors="replace")
            returncode = 0 if "Exiting with status code 0" in log_text else -1
        log_text = log.read_text(encoding="utf-8", errors="replace")
        if not report.is_file():
            raise ValueError(f"no fresh guest report; emulator exit={returncode}, "
                             f"timeout={timed_out}")
        content = report.read_text()
        report_validator(content)
        validate_guest_log(log_text, kind["marker"])
        (run_dir / "report.txt").write_text(content)
        print(content, end="")
        print(f"PASS emulator-only {args.kind} report, emulator_exit={returncode}, "
              f"timeout_stop={timed_out}")
        print("Not physical PS4, GoldHEN, dialog or scientific work validation.")
        return 0
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        print(f"FAIL/UNVERIFIED: {exc}; see {run_dir}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
