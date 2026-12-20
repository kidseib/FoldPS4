#!/usr/bin/env python3
"""Run the same offline probe under a matrix of QEMU x86 feature masks."""
import argparse
import math
import os
from pathlib import Path
import re
import subprocess
import sys

# These are feature approximations, not Jaguar hardware or timing models.
PROFILES = (
    ("jaguar-feature-mask", "max,avx2=off,fma=off,bmi2=off",
     ("yes", "yes", "yes", "yes", "no")),
    ("sse2-fallback", "qemu64", ("yes", "no", "no", "no", "no")),
    ("sse41-no-avx", "max,avx=off,avx2=off,fma=off,f16c=off,bmi2=off",
     ("yes", "yes", "no", "no", "no")),
)

def validate(text, expected):
    match = re.search(
        r"SSE2: (yes|no) \| SSE4\.1: (yes|no)\s+"
        r"AVX CPU: (yes|no) \| AVX OS: (yes|no) \| AVX2: (yes|no)", text)
    if not match or match.groups() != expected:
        raise ValueError(f"CPU feature mismatch: expected {expected}, actual {match.groups() if match else 'missing'}")
    if "Velocity-Verlet local test: PASS" not in text:
        raise ValueError("probe did not pass")
    if "Steps: 2000000 |" not in text:
        raise ValueError("unexpected step count")
    drift = re.search(r"Max relative energy error: (\S+)", text)
    if not drift:
        raise ValueError("energy error not reported")
    value = float(drift.group(1))
    if not math.isfinite(value) or not (0 <= value < 3e-6):
        raise ValueError(f"energy error outside threshold: {value}")
    if "No network, work units, or scientific submissions." not in text:
        raise ValueError("offline status absent")
    return value

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--qemu", default=os.environ.get("QEMU", "qemu-x86_64"))
    parser.add_argument("--binary", default="build/probe-qemu")
    args = parser.parse_args()
    binary = Path(args.binary).resolve(strict=True)
    try:
        version = subprocess.run([args.qemu, "--version"], check=True, text=True,
                                 capture_output=True, timeout=10).stdout.splitlines()[0]
        print(version, flush=True)
        for name, cpu, expected in PROFILES:
            print(f"\n--- {name} ({cpu}) ---", flush=True)
            result = subprocess.run([args.qemu, "-cpu", cpu, str(binary)],
                                    text=True, capture_output=True, timeout=30)
            print(result.stdout, end="", flush=True)
            if result.stderr:
                print(result.stderr, file=sys.stderr, end="")
            if result.returncode:
                raise ValueError(f"{name} exited {result.returncode}")
            drift = validate(result.stdout, expected)
            print(f"PASS {name}: drift={drift:.9g}", flush=True)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1
    print("\nPASS: all 3 CPU feature profiles. Not physical PS4 validation.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
