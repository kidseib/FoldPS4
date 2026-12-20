import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("test_lj",
    Path(__file__).resolve().parents[1] / "tools/test-lj.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

REFERENCE = module.reference_initial_energy()
GOOD = f"""FoldPS4 offline physics kernel check - Lennard-Jones 12-6 (reduced units)
Not a Folding@home core, work unit, or scientific submission.
Dimer equilibrium energy error: 0
Dimer force error: 0
Finite-difference force max rel error: 1e-8
Net force magnitude: 1e-15
Atoms: 13 | Steps: 20000 | dt: 0.00005
Initial energy: {REFERENCE:.12g}
Final energy: {REFERENCE:.12g}
Max relative energy drift: 1e-7
Checkpoint restart max position error: 0
Checkpoint restart energy error: 0
Elapsed: 0.100 s
Result: PASS
No network, work units, or scientific submissions.
"""


class TestLjValidator(unittest.TestCase):
    def test_good(self):
        values = module.validate_physics_report(GOOD)
        self.assertLess(values["Max relative energy drift"], 1e-4)

    def test_reference_is_negative(self):
        self.assertLess(REFERENCE, -40.0)

    def test_tampered_initial_energy(self):
        bad = GOOD.replace(f"Initial energy: {REFERENCE:.12g}",
                           "Initial energy: -44.0")
        with self.assertRaises(ValueError):
            module.validate_physics_report(bad)

    def test_bad_drift(self):
        for drift in ("nan", "inf", "-1e-6", "2e-4"):
            with self.subTest(drift=drift), self.assertRaises(ValueError):
                module.validate_physics_report(
                    GOOD.replace("Max relative energy drift: 1e-7",
                                 f"Max relative energy drift: {drift}"))

    def test_failed_result(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace("Result: PASS", "Result: FAIL"))

    def test_wrong_geometry_line(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace("Steps: 20000", "Steps: 1"))

    def test_missing_disclaimer(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace(
                "Not a Folding@home core, work unit, or scientific submission.", ""))

    def test_missing_offline_marker(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace(
                "No network, work units, or scientific submissions.", ""))

    def test_bad_fd_error(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace(
                "Finite-difference force max rel error: 1e-8",
                "Finite-difference force max rel error: 1e-2"))

    def test_bad_restart_position(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace(
                "Checkpoint restart max position error: 0",
                "Checkpoint restart max position error: 1e-6"))

    def test_bad_restart_energy(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace(
                "Checkpoint restart energy error: 0",
                "Checkpoint restart energy error: 1e-6"))

    def test_missing_restart_field(self):
        with self.assertRaises(ValueError):
            module.validate_physics_report(GOOD.replace(
                "Checkpoint restart energy error: 0\n", ""))


if __name__ == "__main__":
    unittest.main()
