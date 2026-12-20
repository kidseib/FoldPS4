#!/usr/bin/env python3
"""Run an emulator-only PS4 binary in a fresh Linux shadPS4 profile."""
import argparse
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

def validate_report(text):
    match = re.search(r"Max relative energy error: (\S+)", text)
    if not match:
        raise ValueError("energy drift missing")
    drift = float(match.group(1))
    if not math.isfinite(drift) or not 0 <= drift < 3e-6:
        raise ValueError("invalid energy drift")
    for marker in ("Velocity-Verlet local test: PASS", "Steps: 2000000 |",
                   "No network, work units, or scientific submissions."):
        if marker not in text:
            raise ValueError(f"missing result: {marker}")
    return drift

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("emulator", help="shadPS4 executable or extracted AppRun")
    parser.add_argument("--stage", default="build/shad-smoke/FOLD00001")
    parser.add_argument("--timeout", type=int, default=40)
    parser.add_argument("--output", default="build/shad-smoke-results")
    args = parser.parse_args()
    if not sys.platform.startswith("linux"):
        parser.error("automated profile isolation currently supports Linux only")
    if not 1 <= args.timeout <= 300:
        parser.error("--timeout must be 1–300 seconds")
    emu = Path(args.emulator).resolve(strict=True)
    stage = Path(args.stage).resolve(strict=True)
    for child in ("eboot.bin", "sce_sys/param.sfo"):
        if not (stage/child).is_file():
            parser.error(f"missing staged {child}; run make shad-smoke-stage")
    out = Path(args.output).resolve()
    out.mkdir(parents=True, exist_ok=True)
    run_dir = Path(tempfile.mkdtemp(prefix="run-", dir=out))
    profile = run_dir/"profile"
    profile.mkdir()
    log = run_dir/"emulator.log"
    report = profile/"shadPS4/data/foldps4-emulator-smoke.txt"
    env = os.environ.copy()
    env["XDG_DATA_HOME"] = str(profile)
    command = [str(emu), "--override-root", str(stage), str(stage/"eboot.bin")]
    print(f"Starting isolated emulator; log: {log}", flush=True)
    try:
        with log.open("w") as handle:
            process = subprocess.Popen(command, env=env, stdout=handle,
                                       stderr=subprocess.STDOUT)
            deadline = time.monotonic()+args.timeout
            timed_out = False
            try:
                while process.poll() is None and time.monotonic() < deadline:
                    if report.is_file():
                        try:
                            value = validate_report(report.read_text())
                            # Give guest a chance to finish its close/return.
                            process.wait(timeout=3)
                            break
                        except (ValueError, OSError, subprocess.TimeoutExpired):
                            if time.monotonic() >= deadline:
                                break
                    time.sleep(0.2)
                if process.poll() is None:
                    timed_out = True
            finally:
                if process.poll() is None:
                    process.terminate()
                    try:
                        process.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait()
        if not report.is_file():
            raise ValueError(f"no fresh guest report; emulator exit={process.returncode}, timeout={timed_out}")
        content = report.read_text()
        drift = validate_report(content)
        if not timed_out and process.returncode != 0:
            raise ValueError(f"guest report exists but emulator exited {process.returncode}")
        (run_dir/"report.txt").write_text(content)
        print(content, end="")
        print(f"PASS emulator-only guest report, drift={drift:.9g}; timeout_stop={timed_out}")
        print("Not physical PS4, GoldHEN, graphical dialog or scientific work validation.")
        return 0
    except (OSError, ValueError) as exc:
        print(f"FAIL/UNVERIFIED: {exc}; see {log}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
