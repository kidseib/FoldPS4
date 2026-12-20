import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("test_qemu",
    Path(__file__).resolve().parents[1] / "tools/test-qemu.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

EXPECTED = ("yes", "yes", "yes", "yes", "no")
GOOD = """SSE2: yes | SSE4.1: yes
AVX CPU: yes | AVX OS: yes | AVX2: no
Velocity-Verlet local test: PASS
Steps: 2000000 | Time: 0.100 s
Max relative energy error: 1e-6
No network, work units, or scientific submissions."""
class TestValidator(unittest.TestCase):
    def test_valid(self):
        self.assertEqual(module.validate(GOOD, EXPECTED), 1e-6)
    def test_feature_mismatch(self):
        with self.assertRaises(ValueError):
            module.validate(GOOD.replace("AVX2: no", "AVX2: yes"), EXPECTED)
    def test_numeric_failure(self):
        for value in ("nan", "inf", "-1", "4e-6", "nonsense"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                module.validate(GOOD.replace("1e-6", value), EXPECTED)
    def test_missing_pass(self):
        with self.assertRaises(ValueError):
            module.validate(GOOD.replace("test: PASS", "test: FAIL"), EXPECTED)
    def test_step_count(self):
        with self.assertRaises(ValueError):
            module.validate(GOOD.replace("2000000", "1"), EXPECTED)
    def test_missing_offline_marker(self):
        with self.assertRaises(ValueError):
            module.validate(GOOD.replace("No network, work units, or scientific submissions.", ""), EXPECTED)

if __name__ == "__main__":
    unittest.main()
