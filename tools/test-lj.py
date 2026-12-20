#!/usr/bin/env python3
"""Validate the offline Lennard-Jones kernel report against independent math.

The reference values are recomputed in Python from the analytic Lennard-Jones
potential, not copied from the C output. This checks numerical correctness of
the real CPU kernel; it does not validate Folding@home science or work units.
"""
import argparse
import math
from pathlib import Path
import re
import sys

EDGE = 1.13
PHI = 1.618033988749895
ATOMS = 13
STEPS = 20000

FIELDS = (
    "Dimer equilibrium energy error",
    "Dimer force error",
    "Finite-difference force max rel error",
    "Net force magnitude",
    "Initial energy",
    "Final energy",
    "Max relative energy drift",
    "Checkpoint restart max position error",
    "Checkpoint restart energy error",
)


def icosahedron_positions(edge):
    unit = [(0, 1, PHI), (0, -1, PHI), (0, 1, -PHI), (0, -1, -PHI),
            (1, PHI, 0), (-1, PHI, 0), (1, -PHI, 0), (-1, -PHI, 0),
            (PHI, 0, 1), (-PHI, 0, 1), (PHI, 0, -1), (-PHI, 0, -1)]
    s = edge * 0.5
    return [(0.0, 0.0, 0.0)] + [(x * s, y * s, z * s) for x, y, z in unit]


def lj_energy(positions):
    energy = 0.0
    for i in range(len(positions)):
        xi, yi, zi = positions[i]
        for j in range(i + 1, len(positions)):
            xj, yj, zj = positions[j]
            r2 = (xi - xj) ** 2 + (yi - yj) ** 2 + (zi - zj) ** 2
            inv6 = 1.0 / r2 ** 3
            energy += 4.0 * (inv6 * inv6 - inv6)
    return energy


def reference_initial_energy():
    return lj_energy(icosahedron_positions(EDGE))


def parse_fields(text):
    values = {}
    for name in FIELDS:
        match = re.search(re.escape(name) + r": (\S+)", text)
        if not match:
            raise ValueError(f"missing field: {name}")
        try:
            values[name] = float(match.group(1))
        except ValueError:
            raise ValueError(f"non-numeric field: {name}") from None
        if not math.isfinite(values[name]):
            raise ValueError(f"non-finite field: {name}")
    return values


def validate_physics_report(text):
    values = parse_fields(text)
    if "Not a Folding@home core, work unit, or scientific submission." not in text:
        raise ValueError("missing scope disclaimer")
    if "No network, work units, or scientific submissions." not in text:
        raise ValueError("missing offline marker")
    if "Result: PASS" not in text:
        raise ValueError("kernel self-check did not pass")
    if f"Atoms: {ATOMS} | Steps: {STEPS} | dt: 0.00005" not in text:
        raise ValueError("unexpected atoms/steps/dt line")
    if not values["Dimer equilibrium energy error"] < 1e-12:
        raise ValueError("dimer equilibrium energy check failed")
    if not values["Dimer force error"] < 1e-12:
        raise ValueError("dimer force check failed")
    if not values["Finite-difference force max rel error"] < 1e-4:
        raise ValueError("finite-difference force check failed")
    if not values["Net force magnitude"] < 1e-9:
        raise ValueError("net force check failed")
    drift = values["Max relative energy drift"]
    if not 0.0 <= drift < 1e-4:
        raise ValueError("energy drift outside threshold")
    if not values["Checkpoint restart max position error"] < 1e-12:
        raise ValueError("checkpoint/restart position mismatch")
    if not values["Checkpoint restart energy error"] < 1e-12:
        raise ValueError("checkpoint/restart energy mismatch")
    reference = reference_initial_energy()
    if abs(values["Initial energy"] - reference) > 1e-9:
        raise ValueError(f"initial energy {values['Initial energy']} != reference {reference}")
    elapsed = re.search(r"Elapsed: (\S+) s", text)
    if not elapsed:
        raise ValueError("elapsed time missing")
    if not math.isfinite(float(elapsed.group(1))) or float(elapsed.group(1)) < 0:
        raise ValueError("invalid elapsed time")
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", required=True, help="kernel report text file")
    args = parser.parse_args()
    try:
        values = validate_physics_report(Path(args.report).read_text())
    except (OSError, ValueError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1
    print(f"PASS physics kernel check: drift={values['Max relative energy drift']:.9g}, "
          f"initial_energy={values['Initial energy']:.12g}")
    print("Offline numerical kernel validation only; not Folding@home work.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
