import importlib.util
from pathlib import Path
import unittest
spec = importlib.util.spec_from_file_location("test_shad",
    Path(__file__).resolve().parents[1] / "tools/test-shadps4.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
GOOD = """Velocity-Verlet local test: PASS
Steps: 2000000 | Time: 0.100 s
Max relative energy error: 1e-6
No network, work units, or scientific submissions."""
class TestShadReport(unittest.TestCase):
    def test_good(self):
        self.assertEqual(module.validate_report(GOOD), 1e-6)
    def test_bad_drift(self):
        for drift in ["nan", "inf", "9e-6", "-0.2"]:
            with self.subTest(drift=drift), self.assertRaises(ValueError):
                module.validate_report(GOOD.replace("1e-6", drift))
    def test_no_pass(self):
        with self.assertRaises(ValueError):
            module.validate_report(GOOD.replace("PASS", "FAIL"))
    def test_no_offline_status(self):
        with self.assertRaises(ValueError):
            module.validate_report(GOOD.split("No network")[0])
if __name__ == "__main__":
    unittest.main()
